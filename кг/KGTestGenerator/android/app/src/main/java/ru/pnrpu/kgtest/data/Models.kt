package ru.pnrpu.kgtest.data

import kotlinx.serialization.Serializable

@Serializable
data class Variant(
    val id: String,
    val questions: String = "",
    val picture: String? = null,
    val image: String? = null
)

@Serializable
data class Test(
    val id: String,
    val title: String = "",
    val variants: List<Variant> = emptyList()
)

@Serializable
data class TestsData(
    val tests: List<Test> = emptyList()
)
