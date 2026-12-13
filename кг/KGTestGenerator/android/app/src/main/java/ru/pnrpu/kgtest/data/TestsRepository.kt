package ru.pnrpu.kgtest.data

import kotlinx.serialization.json.Json
import java.io.File

class TestsRepository(private val file: File) {

    private val json = Json {
        ignoreUnknownKeys = true
        prettyPrint = true
        encodeDefaults = true
        explicitNulls = false
    }

    fun load(): TestsData {
        if (!file.exists()) return TestsData()
        return runCatching {
            json.decodeFromString(TestsData.serializer(), file.readText(Charsets.UTF_8))
        }.getOrDefault(TestsData())
    }

    fun save(data: TestsData) {
        file.parentFile?.mkdirs()
        file.writeText(json.encodeToString(TestsData.serializer(), data), Charsets.UTF_8)
    }
}
