package com.example.kgtest

import android.content.ContentValues
import android.content.Context
import android.content.Intent
import android.graphics.BitmapFactory
import android.net.Uri
import android.os.Build
import android.os.Bundle
import android.os.Environment
import android.provider.MediaStore
import androidx.activity.ComponentActivity
import androidx.activity.compose.BackHandler
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.compose.setContent
import androidx.activity.result.PickVisualMediaRequest
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Scaffold
import androidx.compose.material3.SnackbarHost
import androidx.compose.material3.SnackbarHostState
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateListOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.core.content.FileProvider
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import java.io.File
import kotlin.random.Random

private val RANDOM_RANGE = Regex("""\${'$'}r\(\s*(-?\d+)\s*;\s*(-?\d+)\s*\)""")

private fun substituteRandom(text: String, random: Random = Random): String =
    RANDOM_RANGE.replace(text) { m ->
        val a = m.groupValues[1].toIntOrNull() ?: 0
        val b = m.groupValues[2].toIntOrNull() ?: 0
        val lo = minOf(a, b)
        val hi = maxOf(a, b)
        (lo + random.nextInt(hi - lo + 1)).toString()
    }

private val INVALID_CHARS = Regex("[\\\\/:*?\"<>|\\r\\n\\t]+")

private fun safeName(text: String, fallback: String = "тест", limit: Int = 60): String {
    val cleaned = INVALID_CHARS.replace(text.trim(), "_").trim(' ', '.')
    return cleaned.take(limit).ifBlank { fallback }
}

private fun extensionFor(context: Context, uri: Uri): String = when (context.contentResolver.getType(uri)) {
    "image/png" -> "png"
    "image/jpeg", "image/jpg" -> "jpg"
    "image/webp" -> "webp"
    "image/gif" -> "gif"
    "image/bmp" -> "bmp"
    else -> "png"
}

private fun copyPictures(context: Context, variant: VariantData, uris: List<Uri>): Int {
    val dir = File(context.filesDir, "pictures").apply { mkdirs() }
    var added = 0
    for (uri in uris) {
        try {
            val out = File(dir, "${Store.newId()}.${extensionFor(context, uri)}")
            val stream = context.contentResolver.openInputStream(uri) ?: continue
            stream.use { input ->
                out.outputStream().use { output -> input.copyTo(output) }
            }
            if (out.length() > 0) {
                variant.pictures.add(out.absolutePath)
                added++
            } else {
                out.delete()
            }
        } catch (_: Exception) {
        }
    }
    return added
}

private fun publishToGallery(context: Context, file: File): Uri? {
    if (!file.exists()) return null
    val resolver = context.contentResolver
    val values = ContentValues().apply {
        put(MediaStore.Images.Media.DISPLAY_NAME, file.name)
        put(MediaStore.Images.Media.MIME_TYPE, "image/png")
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
            put(MediaStore.Images.Media.RELATIVE_PATH, Environment.DIRECTORY_PICTURES + "/KGTest")
            put(MediaStore.Images.Media.IS_PENDING, 1)
        }
    }
    var uri: Uri? = null
    try {
        uri = resolver.insert(MediaStore.Images.Media.EXTERNAL_CONTENT_URI, values) ?: return null
        resolver.openOutputStream(uri)?.use { out ->
            file.inputStream().use { it.copyTo(out) }
        } ?: run {
            resolver.delete(uri, null, null)
            return null
        }
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
            val done = ContentValues().apply { put(MediaStore.Images.Media.IS_PENDING, 0) }
            resolver.update(uri, done, null, null)
        }
        return uri
    } catch (_: Exception) {
        try {
            if (uri != null) resolver.delete(uri, null, null)
        } catch (_: Exception) {
        }
        return null
    }
}

private fun shareFile(context: Context, path: String) {
    val file = File(path)
    if (!file.exists()) return
    try {
        val uri = FileProvider.getUriForFile(context, "${context.packageName}.fileprovider", file)
        val intent = Intent(Intent.ACTION_SEND).apply {
            type = "image/*"
            putExtra(Intent.EXTRA_STREAM, uri)
            addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
        }
        context.startActivity(Intent.createChooser(intent, "Поделиться"))
    } catch (_: Exception) {
    }
}

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContent { MaterialTheme { App() } }
    }
}

@Composable
fun App() {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    val tests = remember { mutableStateListOf<TestData>().apply { addAll(Store.load(context)) } }
    var selectedId by remember { mutableStateOf<String?>(null) }
    var refresh by remember { mutableStateOf(0) }
    val snackbarHost = remember { SnackbarHostState() }

    fun persist() {
        Store.save(context, tests)
    }

    fun touch() {
        refresh++
    }

    fun onMutated() {
        persist()
        touch()
    }

    fun snack(message: String) {
        scope.launch { snackbarHost.showSnackbar(message) }
    }

    val exportLauncher = rememberLauncherForActivityResult(ActivityResultContracts.CreateDocument("application/json")) { uri ->
        if (uri != null) {
            try {
                val json = Store.exportJson(context, tests.toList())
                context.contentResolver.openOutputStream(uri)?.use { it.write(json.toByteArray(Charsets.UTF_8)) }
                snack("Тесты экспортированы")
            } catch (_: Exception) {
                snack("Не удалось сохранить файл")
            }
        }
    }

    val importLauncher = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
        if (uri != null) {
            try {
                val text = context.contentResolver.openInputStream(uri)
                    ?.use { it.readBytes().toString(Charsets.UTF_8) } ?: ""
                val imported = Store.importJson(context, text)
                if (imported.isEmpty()) {
                    snack("В файле не найдено тестов")
                } else {
                    tests.addAll(imported)
                    persist()
                    snack("Импортировано тестов: ${imported.size}")
                }
            } catch (_: Exception) {
                snack("Не удалось импортировать: файл повреждён")
            }
        }
    }

    BackHandler(enabled = selectedId != null) { selectedId = null }

    Scaffold(snackbarHost = { SnackbarHost(snackbarHost) }) { padding ->
        Box(
            Modifier
                .padding(padding)
                .fillMaxSize()
                .background(Color(0xFFFAFAFA))
        ) {
            val current = selectedId
            if (current == null) {
                TestListScreen(
                    tests = tests,
                    onSelect = { selectedId = it },
                    onAdd = {
                        val t = TestData(Store.newId(), "Тест ${tests.size + 1}")
                        t.variants.add(VariantData(Store.newId()))
                        tests.add(t)
                        persist()
                        selectedId = t.id
                    },
                    onDelete = { test ->
                        tests.remove(test)
                        persist()
                        if (selectedId == test.id) selectedId = null
                    },
                    onExport = { exportLauncher.launch("tests.json") },
                    onImport = { importLauncher.launch(arrayOf("application/json", "text/plain", "*/*")) },
                )
            } else {
                val test = tests.firstOrNull { it.id == current }
                if (test == null) {
                    selectedId = null
                } else {
                    TestEditorScreen(
                        test = test,
                        refresh = refresh,
                        onBack = { selectedId = null },
                        onMutated = { onMutated() },
                        onSnack = { snack(it) },
                    )
                }
            }
        }
    }
}

@Composable
private fun TestListScreen(
    tests: List<TestData>,
    onSelect: (String) -> Unit,
    onAdd: () -> Unit,
    onDelete: (TestData) -> Unit,
    onExport: () -> Unit,
    onImport: () -> Unit,
) {
    var confirmDelete by remember { mutableStateOf<TestData?>(null) }

    Column(Modifier.fillMaxSize()) {
        Row(
            Modifier.fillMaxWidth().padding(horizontal = 16.dp, vertical = 8.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            Text("Тесты", fontSize = 22.sp, fontWeight = FontWeight.Bold, modifier = Modifier.weight(1f))
            TextButton(onClick = onExport) { Text("Экспорт") }
            TextButton(onClick = onImport) { Text("Импорт") }
            Button(onClick = onAdd) { Text("+ Тест") }
        }
        HorizontalDivider()
        if (tests.isEmpty()) {
            Box(Modifier.fillMaxSize(), contentAlignment = Alignment.Center) {
                Text("Пока нет тестов", color = Color(0xFF9E9E9E))
            }
        } else {
            LazyColumn(
                Modifier.fillMaxSize(),
                contentPadding = PaddingValues(12.dp),
                verticalArrangement = Arrangement.spacedBy(8.dp),
            ) {
                items(tests, key = { it.id }) { test ->
                    Card(modifier = Modifier.fillMaxWidth().clickable { onSelect(test.id) }) {
                        Row(
                            Modifier.fillMaxWidth().padding(14.dp),
                            verticalAlignment = Alignment.CenterVertically,
                        ) {
                            Column(Modifier.weight(1f)) {
                                Text(
                                    test.title.ifBlank { "Без названия" },
                                    fontWeight = FontWeight.Medium,
                                    maxLines = 1,
                                    overflow = TextOverflow.Ellipsis,
                                )
                                Text("Вариантов: ${test.variants.size}", fontSize = 12.sp, color = Color(0xFF757575))
                            }
                            TextButton(onClick = { confirmDelete = test }) { Text("Удалить") }
                        }
                    }
                }
            }
        }
    }

    confirmDelete?.let { test ->
        AlertDialog(
            onDismissRequest = { confirmDelete = null },
            title = { Text("Удалить тест?") },
            text = {
                Text(
                    "«${test.title.ifBlank { "Без названия" }}» и все его варианты будут удалены из списка. " +
                        "Сохранённые картинки в папке output останутся на диске."
                )
            },
            confirmButton = {
                TextButton(onClick = {
                    onDelete(test)
                    confirmDelete = null
                }) { Text("Удалить") }
            },
            dismissButton = {
                TextButton(onClick = { confirmDelete = null }) { Text("Отмена") }
            },
        )
    }
}

@Composable
private fun TestEditorScreen(
    test: TestData,
    refresh: Int,
    onBack: () -> Unit,
    onMutated: () -> Unit,
    onSnack: (String) -> Unit,
) {
    @Suppress("UNUSED_VARIABLE") val r = refresh
    val context = LocalContext.current
    val scope = rememberCoroutineScope()

    var pendingVariantId by remember { mutableStateOf<String?>(null) }
    val picker = rememberLauncherForActivityResult(ActivityResultContracts.PickMultipleVisualMedia()) { uris ->
        val vid = pendingVariantId
        pendingVariantId = null
        val v = test.variants.firstOrNull { it.id == vid }
        if (uris.isEmpty() || v == null) return@rememberLauncherForActivityResult
        val added = copyPictures(context, v, uris)
        if (added > 0) {
            onMutated()
        } else {
            onSnack("Не удалось прочитать выбранный файл.")
        }
    }

    fun renderVariant(v: VariantData, index: Int) {
        val questions = Store.normalizeQuestionsText(v.questions).lines()
            .map { it.trim() }
            .filter { it.isNotEmpty() }
            .map { substituteRandom(it) }
        if (questions.isEmpty()) {
            onSnack("Добавьте хотя бы один вопрос — иначе картинка получится пустой.")
            return
        }
        scope.launch {
            val result = withContext(Dispatchers.Default) {
                try {
                    val dir = File(context.filesDir, "output").apply { mkdirs() }
                    val out = File(dir, "${safeName(test.title)}_вариант${index + 1}.png")
                    TestRenderer.renderTestPng(
                        assets = context.assets,
                        output = out,
                        title = test.title.ifBlank { "Тест" },
                        questions = questions,
                        pictures = v.pictures.toList(),
                    )
                    publishToGallery(context, out)
                    out.absolutePath
                } catch (_: Exception) {
                    null
                }
            }
            if (result != null) {
                v.image = result
                onMutated()
                onSnack("Готово: ${File(result).name}")
            } else {
                onSnack("Не удалось построить картинку")
            }
        }
    }

    Column(
        Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(16.dp),
        verticalArrangement = Arrangement.spacedBy(14.dp),
    ) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            TextButton(onClick = onBack) { Text("Назад") }
            Text("Редактор теста", fontWeight = FontWeight.Bold, fontSize = 18.sp)
        }
        OutlinedTextField(
            value = test.title,
            onValueChange = {
                test.title = it
                onMutated()
            },
            label = { Text("Название теста") },
            modifier = Modifier.fillMaxWidth(),
            singleLine = true,
        )
        Row(verticalAlignment = Alignment.CenterVertically) {
            Text("Варианты", fontWeight = FontWeight.Bold, fontSize = 18.sp, modifier = Modifier.weight(1f))
            Button(onClick = {
                test.variants.add(VariantData(Store.newId()))
                onMutated()
            }) { Text("Добавить вариант") }
        }
        if (test.variants.isEmpty()) {
            Text("В этом тесте нет вариантов — добавьте первый.", fontSize = 13.sp, color = Color(0xFF757575))
        }
        test.variants.forEachIndexed { index, variant ->
            VariantCard(
                variant = variant,
                index = index,
                refresh = refresh,
                onAttach = {
                    pendingVariantId = variant.id
                    picker.launch(PickVisualMediaRequest(ActivityResultContracts.PickVisualMedia.ImageOnly))
                },
                onRender = { renderVariant(variant, index) },
                onDelete = {
                    test.variants.remove(variant)
                    onMutated()
                },
                onMutated = onMutated,
                onShare = { variant.image?.let { shareFile(context, it) } },
            )
        }
    }
}

@Composable
private fun VariantCard(
    variant: VariantData,
    index: Int,
    refresh: Int,
    onAttach: () -> Unit,
    onRender: () -> Unit,
    onDelete: () -> Unit,
    onMutated: () -> Unit,
    onShare: () -> Unit,
) {
    @Suppress("UNUSED_VARIABLE") val r = refresh
    Card(modifier = Modifier.fillMaxWidth()) {
        Column(
            Modifier.fillMaxWidth().padding(14.dp),
            verticalArrangement = Arrangement.spacedBy(10.dp),
        ) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Text(
                    "Вариант ${index + 1}",
                    fontWeight = FontWeight.Bold,
                    fontSize = 15.sp,
                    modifier = Modifier.weight(1f),
                )
                TextButton(onClick = onAttach) { Text("Картинка") }
                Button(onClick = onRender) { Text("На печать") }
                TextButton(onClick = onDelete) { Text("Удалить") }
            }
            if (variant.pictures.isNotEmpty()) {
                Column(
                    Modifier
                        .fillMaxWidth()
                        .background(Color(0xFFF5F5F5), RoundedCornerShape(8.dp))
                        .padding(8.dp),
                    verticalArrangement = Arrangement.spacedBy(6.dp),
                ) {
                    variant.pictures.forEachIndexed { i, path ->
                        Row(
                            verticalAlignment = Alignment.CenterVertically,
                            horizontalArrangement = Arrangement.spacedBy(10.dp),
                        ) {
                            val bmp = remember(path) {
                                if (File(path).exists()) BitmapFactory.decodeFile(path) else null
                            }
                            if (bmp != null) {
                                Image(
                                    bitmap = bmp.asImageBitmap(),
                                    contentDescription = null,
                                    modifier = Modifier.size(72.dp, 48.dp).clip(RoundedCornerShape(4.dp)),
                                    contentScale = ContentScale.Crop,
                                )
                            }
                            Column(Modifier.weight(1f)) {
                                Text("Рисунок ${i + 1}", fontSize = 12.sp, fontWeight = FontWeight.Bold)
                                Text(
                                    File(path).name,
                                    fontSize = 11.sp,
                                    color = Color(0xFF757575),
                                    maxLines = 1,
                                    overflow = TextOverflow.Ellipsis,
                                )
                            }
                            TextButton(onClick = {
                                if (i in variant.pictures.indices) variant.pictures.removeAt(i)
                                onMutated()
                            }) { Text("Убрать") }
                        }
                    }
                }
            }
            OutlinedTextField(
                value = variant.questions,
                onValueChange = {
                    variant.questions = it
                    onMutated()
                },
                modifier = Modifier.fillMaxWidth(),
                minLines = 5,
                maxLines = 12,
                placeholder = { Text("Каждый вопрос — с новой строки") },
            )
            variant.image?.takeIf { File(it).exists() }?.let { path ->
                PreviewBlock(path = path, onShare = onShare)
            }
        }
    }
}

@Composable
private fun PreviewBlock(path: String, onShare: () -> Unit) {
    val stamp = File(path).lastModified()
    val bmp = remember(path, stamp) {
        if (File(path).exists()) BitmapFactory.decodeFile(path) else null
    }
    if (bmp == null) {
        Text("Файл не найден — постройте картинку заново.", fontSize = 12.sp, color = MaterialTheme.colorScheme.error)
        return
    }
    Column(verticalArrangement = Arrangement.spacedBy(4.dp)) {
        Box(
            Modifier
                .fillMaxWidth()
                .border(1.dp, Color(0xFFE0E0E0), RoundedCornerShape(8.dp))
                .padding(4.dp)
                .background(Color.White, RoundedCornerShape(6.dp))
        ) {
            Image(
                bitmap = bmp.asImageBitmap(),
                contentDescription = null,
                modifier = Modifier.fillMaxWidth(),
                contentScale = ContentScale.FillWidth,
            )
        }
        Row(verticalAlignment = Alignment.CenterVertically) {
            Text(
                File(path).name,
                fontSize = 11.sp,
                color = Color(0xFF757575),
                modifier = Modifier.weight(1f),
                maxLines = 1,
                overflow = TextOverflow.Ellipsis,
            )
            TextButton(onClick = onShare) { Text("Поделиться") }
        }
    }
}