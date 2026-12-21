package com.example.kgtest

import android.content.Context
import android.util.Base64
import org.json.JSONArray
import org.json.JSONObject
import java.io.File
import java.util.UUID

class VariantData(
    val id: String,
    var questions: String = "",
    val pictures: MutableList<String> = mutableListOf(),
    var image: String? = null,
)

class TestData(
    val id: String,
    var title: String,
    val variants: MutableList<VariantData> = mutableListOf(),
)

object Store {
    private const val FILE_NAME = "tests.json"

    fun newId(): String = UUID.randomUUID().toString().replace("-", "")

    private fun dataFile(context: Context): File = File(context.filesDir, FILE_NAME)

    fun normalizeQuestionsText(text: String): String {
        val trimmed = text.trim()
        if (trimmed.startsWith("[") && trimmed.endsWith("]")) {
            try {
                val arr = JSONArray(trimmed)
                val lines = mutableListOf<String>()
                for (i in 0 until arr.length()) lines.add(arr.optString(i))
                return lines.joinToString("\n")
            } catch (_: Exception) {
            }
        }
        return text
    }

    private fun readQuestions(obj: JSONObject): String {
        return when (val value = obj.opt("questions")) {
            is JSONArray -> {
                val lines = mutableListOf<String>()
                for (i in 0 until value.length()) lines.add(value.optString(i))
                lines.joinToString("\n")
            }
            is String -> normalizeQuestionsText(value)
            else -> ""
        }
    }

    private fun questionsToJson(text: String): JSONArray {
        val arr = JSONArray()
        text.split("\n").forEach { arr.put(it) }
        return arr
    }

    fun load(context: Context): List<TestData> {
        val file = dataFile(context)
        if (file.exists()) {
            try {
                val root = JSONObject(file.readText(Charsets.UTF_8))
                val arr = root.optJSONArray("tests")
                if (arr != null) return parseTests(arr)
            } catch (_: Exception) {
            }
        }
        return listOf(TestData(newId(), "Тест 1").apply { variants.add(VariantData(newId())) })
    }

    private fun parseTests(arr: JSONArray): List<TestData> {
        val result = mutableListOf<TestData>()
        for (i in 0 until arr.length()) {
            val obj = arr.optJSONObject(i) ?: continue
            val test = TestData(
                id = obj.optString("id").ifBlank { newId() },
                title = obj.optString("title"),
            )
            val vars = obj.optJSONArray("variants")
            if (vars != null) {
                for (j in 0 until vars.length()) {
                    val vo = vars.optJSONObject(j) ?: continue
                    val v = VariantData(
                        id = vo.optString("id").ifBlank { newId() },
                        questions = readQuestions(vo),
                        image = vo.optString("image").takeIf { it.isNotBlank() && it != "null" },
                    )
                    val pics = vo.optJSONArray("pictures")
                    if (pics != null) {
                        for (k in 0 until pics.length()) {
                            val p = pics.optString(k)
                            if (p.isNotBlank()) v.pictures.add(p)
                        }
                    }
                    test.variants.add(v)
                }
            }
            if (test.variants.isEmpty()) test.variants.add(VariantData(newId()))
            result.add(test)
        }
        if (result.isEmpty()) result.add(TestData(newId(), "Тест 1").apply { variants.add(VariantData(newId())) })
        return result
    }

    fun save(context: Context, tests: List<TestData>) {
        val arr = JSONArray()
        for (t in tests) {
            val to = JSONObject()
            to.put("id", t.id)
            to.put("title", t.title)
            val varr = JSONArray()
            for (v in t.variants) {
                val vo = JSONObject()
                vo.put("id", v.id)
                vo.put("questions", v.questions)
                v.image?.let { vo.put("image", it) }
                val parr = JSONArray()
                v.pictures.forEach { parr.put(it) }
                vo.put("pictures", parr)
                varr.put(vo)
            }
            to.put("variants", varr)
            arr.put(to)
        }
        val root = JSONObject()
        root.put("tests", arr)
        try {
            dataFile(context).writeText(root.toString(2), Charsets.UTF_8)
        } catch (_: Exception) {
        }
    }

    fun exportJson(context: Context, tests: List<TestData>): String {
        val root = JSONObject()
        val arr = JSONArray()
        for (t in tests) {
            val to = JSONObject()
            to.put("id", t.id)
            to.put("title", t.title)
            val varr = JSONArray()
            for (v in t.variants) {
                val vo = JSONObject()
                vo.put("id", v.id)
                vo.put("questions", questionsToJson(v.questions))
                val parr = JSONArray()
                for (p in v.pictures) {
                    val f = File(p)
                    if (f.exists()) {
                        val bytes = f.readBytes()
                        val mime = when (f.extension.lowercase()) {
                            "jpg", "jpeg" -> "jpeg"
                            "webp" -> "webp"
                            "gif" -> "gif"
                            "bmp" -> "bmp"
                            else -> "png"
                        }
                        parr.put("data:image/$mime;base64," + Base64.encodeToString(bytes, Base64.NO_WRAP))
                    }
                }
                vo.put("pictures", parr)
                varr.put(vo)
            }
            to.put("variants", varr)
            arr.put(to)
        }
        root.put("tests", arr)
        return root.toString(2)
    }

    private fun extensionFromMime(mime: String): String = when (mime.lowercase()) {
        "image/jpeg", "image/jpg" -> "jpg"
        "image/webp" -> "webp"
        "image/gif" -> "gif"
        "image/bmp" -> "bmp"
        else -> "png"
    }

    fun importJson(context: Context, content: String): List<TestData> {
        val root = JSONObject(content)
        val arr = root.optJSONArray("tests") ?: return emptyList()
        val picDir = File(context.filesDir, "pictures").apply { mkdirs() }
        val result = mutableListOf<TestData>()
        for (i in 0 until arr.length()) {
            val obj = arr.optJSONObject(i) ?: continue
            val test = TestData(newId(), obj.optString("title"))
            val vars = obj.optJSONArray("variants") ?: continue
            for (j in 0 until vars.length()) {
                val vo = vars.optJSONObject(j) ?: continue
                val v = VariantData(newId(), questions = readQuestions(vo))
                val pics = vo.optJSONArray("pictures")
                if (pics != null) {
                    for (k in 0 until pics.length()) {
                        val s = pics.optString(k).trim()
                        if (s.isEmpty()) continue
                        if (s.startsWith("data:image/")) {
                            val comma = s.indexOf(',')
                            if (comma < 0) continue
                            val header = s.substring(5, comma)
                            val mime = header.substringBefore(';')
                            try {
                                val bytes = Base64.decode(s.substring(comma + 1), Base64.DEFAULT)
                                val f = File(picDir, "${newId()}.${extensionFromMime(mime)}")
                                f.writeBytes(bytes)
                                v.pictures.add(f.absolutePath)
                            } catch (_: Exception) {
                            }
                        } else if (File(s).exists()) {
                            v.pictures.add(s)
                        }
                    }
                }
                test.variants.add(v)
            }
            if (test.variants.isNotEmpty()) result.add(test)
        }
        return result
    }
}