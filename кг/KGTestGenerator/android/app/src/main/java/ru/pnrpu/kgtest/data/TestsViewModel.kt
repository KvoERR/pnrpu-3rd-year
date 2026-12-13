package ru.pnrpu.kgtest.data

import android.app.Application
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.graphics.Typeface
import android.net.Uri
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.core.content.res.ResourcesCompat
import androidx.lifecycle.AndroidViewModel
import ru.pnrpu.kgtest.R
import ru.pnrpu.kgtest.render.TapeRenderer
import java.io.File
import java.io.FileOutputStream
import java.util.UUID

class TestsViewModel(application: Application) : AndroidViewModel(application) {

    private val repository = TestsRepository(File(application.filesDir, "tests.json"))
    private val picturesDir = File(application.filesDir, "pictures").apply { mkdirs() }
    private val outputDir = File(application.filesDir, "output").apply { mkdirs() }

    private val regularTypeface: Typeface =
        ResourcesCompat.getFont(application, R.font.dejavu_sans) ?: Typeface.DEFAULT
    private val boldTypeface: Typeface =
        ResourcesCompat.getFont(application, R.font.dejavu_sans_bold) ?: Typeface.DEFAULT_BOLD

    var data by mutableStateOf(repository.load())
        private set

    var selectedTestId by mutableStateOf<String?>(null)
        private set

    /** Меняется при каждой генерации, чтобы Compose перечитал файл картинки. */
    var imageVersion by mutableStateOf(0)
        private set

    val selectedTest: Test?
        get() = data.tests.firstOrNull { it.id == selectedTestId }

    init {
        if (data.tests.isEmpty()) {
            data = TestsData(
                listOf(
                    Test(
                        id = newId(),
                        title = "Тест 1",
                        variants = listOf(Variant(id = newId()))
                    )
                )
            )
            repository.save(data)
        }
    }

    fun selectTest(id: String?) {
        selectedTestId = id
    }

    fun addTest() {
        val test = Test(
            id = newId(),
            title = "Тест ${data.tests.size + 1}",
            variants = listOf(Variant(id = newId()))
        )
        data = data.copy(tests = data.tests + test)
        persist()
        selectedTestId = test.id
    }

    fun deleteTest(id: String) {
        data = data.copy(tests = data.tests.filterNot { it.id == id })
        if (selectedTestId == id) selectedTestId = null
        persist()
    }

    fun renameTest(id: String, title: String) = mutateTest(id) { it.copy(title = title) }

    fun addVariant(testId: String) = mutateTest(testId) {
        it.copy(variants = it.variants + Variant(id = newId()))
    }

    fun deleteVariant(testId: String, variantId: String) = mutateTest(testId) {
        it.copy(variants = it.variants.filterNot { variant -> variant.id == variantId })
    }

    fun setQuestions(testId: String, variantId: String, text: String) =
        mutateVariant(testId, variantId) { it.copy(questions = text) }

    /** Копирует выбранную из галереи картинку в хранилище приложения. */
    fun attachPicture(testId: String, variantId: String, uri: Uri): Boolean {
        val resolver = getApplication<Application>().contentResolver
        val destination = File(picturesDir, "${newId()}.jpg")
        val copied = runCatching {
            resolver.openInputStream(uri)?.use { input ->
                destination.outputStream().use { output -> input.copyTo(output) }
            } != null
        }.getOrDefault(false)

        if (!copied) {
            destination.delete()
            return false
        }
        mutateVariant(testId, variantId) { it.copy(picture = destination.absolutePath) }
        return true
    }

    /**
     * Рисует вариант и сохраняет PNG. Возвращает текст ошибки или null при успехе.
     */
    fun renderVariant(testId: String, variantId: String): String? {
        val test = data.tests.firstOrNull { it.id == testId } ?: return "Тест не найден"
        val index = test.variants.indexOfFirst { it.id == variantId }
        if (index < 0) return "Вариант не найден"
        val variant = test.variants[index]

        val questions = variant.questions
            .split("\n")
            .map { it.trim() }
            .filter { it.isNotEmpty() }
        if (questions.isEmpty()) return "Добавьте хотя бы один вопрос"

        val picture = variant.picture?.let { path ->
            runCatching { BitmapFactory.decodeFile(path) }.getOrNull()
        }

        val bitmap = TapeRenderer.render(
            title = test.title.ifBlank { "Тест" },
            questions = questions,
            picture = picture,
            regular = regularTypeface,
            bold = boldTypeface
        )

        val file = File(outputDir, "${safeName(test.title)}_вариант${index + 1}.png")
        val saved = runCatching {
            FileOutputStream(file).use { output ->
                bitmap.compress(Bitmap.CompressFormat.PNG, 100, output)
            }
        }.getOrDefault(false)
        bitmap.recycle()
        if (!saved) return "Не удалось сохранить файл"

        mutateVariant(testId, variantId) { it.copy(image = file.absolutePath) }
        imageVersion++
        return null
    }

    private fun mutateTest(testId: String, block: (Test) -> Test) {
        data = data.copy(tests = data.tests.map { if (it.id == testId) block(it) else it })
        persist()
    }

    private fun mutateVariant(testId: String, variantId: String, block: (Variant) -> Variant) =
        mutateTest(testId) { test ->
            test.copy(variants = test.variants.map { if (it.id == variantId) block(it) else it })
        }

    private fun persist() {
        repository.save(data)
    }

    private fun safeName(title: String): String {
        val cleaned = title.trim().replace(Regex("[\\\\/:*?\"<>|\\r\\n\\t]+"), "_")
        return cleaned.take(60).trim(' ', '.').ifBlank { "тест" }
    }

    private fun newId(): String = UUID.randomUUID().toString().replace("-", "")
}
