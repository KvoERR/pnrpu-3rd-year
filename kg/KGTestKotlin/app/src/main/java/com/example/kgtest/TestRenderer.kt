package com.example.kgtest

import android.content.res.AssetManager
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.RectF
import android.graphics.Typeface
import java.io.File
import java.io.FileOutputStream
import kotlin.math.max
import kotlin.math.min
import kotlin.math.roundToInt

object TestRenderer {
    private val pxPerMm = 300.0 / 25.4
    private val tapeHeight = (57 * pxPerMm).roundToInt()
    private val columnWidth = (60 * pxPerMm).roundToInt()
    private val columnGap = (6 * pxPerMm).roundToInt()

    private const val TAPE_MARGIN = 16
    private const val SIDE_MARGIN = 18
    private const val QUESTION_FONT = 44f
    private const val QUESTION_STEP = 54
    private const val TITLE_FONT = 50f
    private const val TITLE_STEP = 62
    private const val CAPTION_GAP = 6
    private const val CAPTION_STEP = 46

    private val paints = HashMap<Pair<Float, Boolean>, Paint>()

    private fun paint(size: Float, bold: Boolean): Paint = paints.getOrPut(size to bold) {
        Paint(Paint.ANTI_ALIAS_FLAG).apply {
            typeface = Typeface.create(Typeface.SANS_SERIF, if (bold) Typeface.BOLD else Typeface.NORMAL)
            textSize = size
        }
    }

    private fun measure(text: String, p: Paint) = p.measureText(text).toDouble()

    private fun wrap(text: String, p: Paint, maxWidth: Int): List<String> = buildList {
        for (para in text.split('\n')) {
            var line = ""
            for (word in para.split(' ')) {
                val trial = "$line $word".trim()
                if (measure(trial, p) <= maxWidth) line = trial
                else {
                    if (line.isNotEmpty()) add(line)
                    line = word
                }
            }
            if (line.isNotEmpty()) add(line)
        }
    }.ifEmpty { listOf("") }

    private fun loadPicture(assets: AssetManager, path: String, maxWidth: Int, maxHeight: Int): Bitmap? {
        val src = runCatching {
            if (File(path).exists()) BitmapFactory.decodeFile(path)
            else assets.open(path).use { BitmapFactory.decodeStream(it) }
        }.getOrNull() ?: return null
        if (src.width <= 0 || src.height <= 0) return null
        val scale = min(maxWidth.toDouble() / src.width, maxHeight.toDouble() / src.height)
        val w = max(1, (src.width * scale).roundToInt())
        val h = max(1, (src.height * scale).roundToInt())
        val out = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888)
        val c = Canvas(out)
        c.drawColor(Color.WHITE)
        c.drawBitmap(src, null, RectF(0f, 0f, w.toFloat(), h.toFloat()), Paint(Paint.FILTER_BITMAP_FLAG))
        return out
    }

    fun renderTestPng(
        assets: AssetManager,
        output: File,
        title: String,
        questions: List<String>,
        pictures: List<String> = emptyList(),
        picture: String? = null,
    ): File {
        val bottom = tapeHeight - TAPE_MARGIN
        val textWidth = columnWidth - 2 * SIDE_MARGIN
        val fTitle = paint(TITLE_FONT, true)
        val fQuestion = paint(QUESTION_FONT, false)
        val fCaption = paint(QUESTION_FONT - 8, true)

        val ops = mutableListOf<(Canvas) -> Unit>()
        var x = SIDE_MARGIN.toDouble()
        var y = TAPE_MARGIN
        var lastColumnX = x

        fun newColumn() {
            x += columnWidth + columnGap
            y = TAPE_MARGIN
        }

        fun addText(s: String, p: Paint, centered: Boolean, step: Int) {
            if (y + step > bottom) newColumn()
            val tx = (if (centered) x + (columnWidth - measure(s, p)) / 2 else x).toFloat()
            val baseline = (y - p.fontMetrics.ascent).toFloat()
            ops.add { c -> c.drawText(s, tx, baseline, p) }
            lastColumnX = x
            y += step
        }

        wrap(title, fTitle, textWidth).forEach { addText(it, fTitle, true, TITLE_STEP) }
        y += 20
        for (q in questions) {
            wrap(q, fQuestion, textWidth).forEach { addText(it, fQuestion, false, QUESTION_STEP) }
            y += 10
        }

        val captionAdvance = CAPTION_STEP + 8
        val maxPicHeight = bottom - TAPE_MARGIN - CAPTION_GAP - captionAdvance
        val paths = buildList {
            if (!picture.isNullOrEmpty()) add(picture)
            pictures.forEach { if (it.isNotEmpty()) add(it) }
        }
        var figureNo = 0
        for (path in paths) {
            val pic = loadPicture(assets, path, textWidth, maxPicHeight) ?: continue
            if (y + pic.height + CAPTION_GAP + captionAdvance > bottom && y > TAPE_MARGIN) newColumn()
            figureNo++
            val px = (x + (columnWidth - pic.width) / 2.0).roundToInt()
            val py = y
            ops.add { c -> c.drawBitmap(pic, px.toFloat(), py.toFloat(), null) }
            y += pic.height + CAPTION_GAP
            addText("Рисунок $figureNo", fCaption, true, captionAdvance)
        }

        val width = (lastColumnX + columnWidth + SIDE_MARGIN).roundToInt()
        val img = Bitmap.createBitmap(tapeHeight, width, Bitmap.Config.ARGB_8888)
        val canvas = Canvas(img)
        canvas.drawColor(Color.WHITE)
        canvas.save()
        canvas.translate(tapeHeight.toFloat(), 0f)
        canvas.rotate(90f)
        ops.forEach { it(canvas) }
        canvas.restore()

        output.absoluteFile.parentFile?.mkdirs()
        FileOutputStream(output).use { img.compress(Bitmap.CompressFormat.PNG, 100, it) }
        return output
    }
}