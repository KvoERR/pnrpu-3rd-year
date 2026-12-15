package com.example.kgtest

import android.content.Context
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
                        questions = vo.optString("questions"),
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
}