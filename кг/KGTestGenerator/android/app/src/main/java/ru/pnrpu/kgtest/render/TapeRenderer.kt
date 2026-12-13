package ru.pnrpu.kgtest.render

import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Matrix
import android.graphics.Paint
import android.graphics.Typeface
import kotlin.math.min
import kotlin.math.roundToInt

/**
 * Рендер варианта в ленту для печати: высота 57 мм при 300 dpi,
 * ширина растёт по содержимому (текст идёт колонками вправо),
 * готовый файл поворачивается на 90 градусов по часовой стрелке.
 *
 * Константы совпадают с test_renderer.py.
 */
object TapeRenderer {

    private const val PX_PER_MM = 300f / 25.4f

    /** 57 мм при 300 dpi. */
    val TAPE_HEIGHT = (57 * PX_PER_MM).toInt()

    private val COLUMN_WIDTH = (60 * PX_PER_MM).toInt()
    private val COLUMN_GAP = (6 * PX_PER_MM).toInt()

    private const val TAPE_MARGIN = 16
    private const val SIDE_MARGIN = 18

    private const val QUESTION_FONT = 44f
    private const val QUESTION_STEP = 54f
    private const val TITLE_FONT = 50f
    private const val TITLE_STEP = 62f

    private const val KIND_TITLE = 0
    private const val KIND_TEXT = 1
    private const val KIND_PICTURE = 2

    private data class Op(
        val kind: Int,
        val x: Float,
        val y: Float,
        val text: String = "",
        val bitmap: Bitmap? = null
    )

    fun render(
        title: String,
        questions: List<String>,
        picture: Bitmap?,
        regular: Typeface,
        bold: Typeface
    ): Bitmap {
        val titlePaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
            color = Color.BLACK
            textSize = TITLE_FONT
            typeface = bold
        }
        val textPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
            color = Color.BLACK
            textSize = QUESTION_FONT
            typeface = regular
        }

        val textWidth = COLUMN_WIDTH - 2 * SIDE_MARGIN
        val bottom = (TAPE_HEIGHT - TAPE_MARGIN).toFloat()

        val titleLines = wrap(title, titlePaint, textWidth.toFloat())
        val blocks = questions.map { wrap(it, textPaint, textWidth.toFloat()) }

        var pictureBitmap: Bitmap? = picture?.let { fit(it, textWidth, Int.MAX_VALUE) }

        val ops = mutableListOf<Op>()
        var x = SIDE_MARGIN
        var y = TAPE_MARGIN.toFloat()
        var lastColumnX = x

        fun newColumn() {
            x += COLUMN_WIDTH + COLUMN_GAP
            y = TAPE_MARGIN.toFloat()
        }

        for (line in titleLines) {
            if (y + TITLE_STEP > bottom) newColumn()
            val lineWidth = titlePaint.measureText(line)
            ops += Op(KIND_TITLE, x + (COLUMN_WIDTH - lineWidth) / 2f, y, line)
            lastColumnX = x
            y += TITLE_STEP
        }
        y += 20f

        for (block in blocks) {
            for (line in block) {
                if (y + QUESTION_STEP > bottom) newColumn()
                ops += Op(KIND_TEXT, x.toFloat(), y, line)
                lastColumnX = x
                y += QUESTION_STEP
            }
            y += 10f
        }

        val currentPicture = pictureBitmap
        if (currentPicture != null && picture != null) {
            val pic: Bitmap
            if (currentPicture.height > bottom - y) {
                if (y > TAPE_MARGIN) newColumn()
                pic = fit(picture, textWidth, (bottom - TAPE_MARGIN).toInt()) ?: currentPicture
                y = TAPE_MARGIN.toFloat()
            } else {
                pic = currentPicture
            }
            val picY = if (y == TAPE_MARGIN.toFloat()) {
                TAPE_MARGIN + (bottom - TAPE_MARGIN - pic.height) / 2f
            } else {
                y
            }
            ops += Op(
                KIND_PICTURE,
                x + (COLUMN_WIDTH - pic.width) / 2f,
                picY,
                bitmap = pic
            )
            lastColumnX = x
        }

        val width = lastColumnX + COLUMN_WIDTH + SIDE_MARGIN
        val source = Bitmap.createBitmap(width, TAPE_HEIGHT, Bitmap.Config.ARGB_8888)
        val canvas = Canvas(source)
        canvas.drawColor(Color.WHITE)

        for (op in ops) {
            when (op.kind) {
                KIND_TITLE -> canvas.drawText(
                    op.text,
                    op.x,
                    op.y - titlePaint.fontMetrics.ascent,
                    titlePaint
                )

                KIND_TEXT -> canvas.drawText(
                    op.text,
                    op.x,
                    op.y - textPaint.fontMetrics.ascent,
                    textPaint
                )

                else -> op.bitmap?.let { canvas.drawBitmap(it, op.x, op.y, null) }
            }
        }

        val matrix = Matrix().apply { postRotate(90f) }
        val rotated = Bitmap.createBitmap(source, 0, 0, source.width, source.height, matrix, true)
        source.recycle()
        return rotated
    }

    /** Разбивает текст на строки по ширине, по возможности не разрывая слова. */
    private fun wrap(text: String, paint: Paint, maxWidth: Float): List<String> {
        val result = mutableListOf<String>()
        for (paragraph in text.split("\n")) {
            var rest = paragraph.trim()
            if (rest.isEmpty()) {
                result += ""
                continue
            }
            while (rest.isNotEmpty()) {
                var count = paint.breakText(rest, true, maxWidth, null)
                if (count <= 0) count = 1
                if (count < rest.length) {
                    val space = rest.lastIndexOf(' ', count)
                    if (space > 0) count = space
                }
                val line = rest.substring(0, count).trim()
                if (line.isNotEmpty()) result += line
                rest = rest.substring(count).trimStart()
            }
        }
        return result.ifEmpty { listOf("") }
    }

    /** Масштабирует картинку под ширину/высоту и кладёт на белый фон. */
    private fun fit(source: Bitmap, maxWidth: Int, maxHeight: Int): Bitmap? {
        if (source.width <= 0 || source.height <= 0) return null
        val scale = min(
            1f,
            min(
                maxWidth.toFloat() / source.width,
                if (maxHeight == Int.MAX_VALUE) Float.MAX_VALUE
                else maxHeight.toFloat() / source.height
            )
        )
        val width = (source.width * scale).roundToInt().coerceAtLeast(1)
        val height = (source.height * scale).roundToInt().coerceAtLeast(1)

        val scaled = if (width != source.width || height != source.height) {
            Bitmap.createScaledBitmap(source, width, height, true)
        } else {
            source
        }

        val output = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888)
        val canvas = Canvas(output)
        canvas.drawColor(Color.WHITE)
        canvas.drawBitmap(scaled, 0f, 0f, null)
        if (scaled !== source) scaled.recycle()
        return output
    }
}
