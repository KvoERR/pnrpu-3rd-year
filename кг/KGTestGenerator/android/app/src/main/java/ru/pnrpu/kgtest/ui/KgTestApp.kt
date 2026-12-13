package ru.pnrpu.kgtest.ui

import android.content.Context
import android.content.Intent
import android.graphics.BitmapFactory
import android.net.Uri
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.PickVisualMediaRequest
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.Image
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.lazy.itemsIndexed
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.FloatingActionButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.material3.TopAppBar
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.core.content.FileProvider
import androidx.lifecycle.viewmodel.compose.viewModel
import ru.pnrpu.kgtest.data.Test
import ru.pnrpu.kgtest.data.TestsViewModel
import ru.pnrpu.kgtest.data.Variant
import java.io.File

@Composable
fun KgTestApp(vm: TestsViewModel = viewModel()) {
    val test = vm.selectedTest
    if (test == null) {
        TestsListScreen(vm)
    } else {
        TestDetailScreen(vm, test)
    }
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
private fun TestsListScreen(vm: TestsViewModel) {
    var pendingDelete by remember { mutableStateOf<Test?>(null) }

    Scaffold(
        topBar = { TopAppBar(title = { Text("Тесты") }) },
        floatingActionButton = {
            FloatingActionButton(onClick = { vm.addTest() }) {
                Text("+", style = MaterialTheme.typography.headlineMedium)
            }
        }
    ) { padding ->
        if (vm.data.tests.isEmpty()) {
            Column(
                modifier = Modifier.fillMaxSize().padding(padding).padding(24.dp),
                verticalArrangement = Arrangement.Center,
                horizontalAlignment = Alignment.CenterHorizontally
            ) {
                Text("Пока нет тестов", style = MaterialTheme.typography.titleMedium)
                Text(
                    "Нажмите «+», чтобы создать первый тест",
                    style = MaterialTheme.typography.bodyMedium
                )
            }
        } else {
            LazyColumn(
                modifier = Modifier.fillMaxSize().padding(padding),
                contentPadding = PaddingValues(12.dp),
                verticalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                items(vm.data.tests, key = { it.id }) { item ->
                    Card(
                        modifier = Modifier
                            .fillMaxWidth()
                            .clickable { vm.selectTest(item.id) }
                    ) {
                        Row(
                            modifier = Modifier.padding(horizontal = 16.dp, vertical = 12.dp),
                            verticalAlignment = Alignment.CenterVertically
                        ) {
                            Column(modifier = Modifier.weight(1f)) {
                                Text(
                                    text = item.title.ifBlank { "Без названия" },
                                    style = MaterialTheme.typography.titleMedium,
                                    maxLines = 1,
                                    overflow = TextOverflow.Ellipsis
                                )
                                Text(
                                    text = "Вариантов: ${item.variants.size}",
                                    style = MaterialTheme.typography.bodySmall
                                )
                            }
                            TextButton(onClick = { pendingDelete = item }) { Text("Удалить") }
                        }
                    }
                }
            }
        }
    }

    val target = pendingDelete
    if (target != null) {
        AlertDialog(
            onDismissRequest = { pendingDelete = null },
            title = { Text("Удалить тест?") },
            text = {
                Text("«${target.title.ifBlank { "Без названия" }}» и все его варианты будут удалены.")
            },
            confirmButton = {
                TextButton(onClick = {
                    vm.deleteTest(target.id)
                    pendingDelete = null
                }) { Text("Удалить") }
            },
            dismissButton = {
                TextButton(onClick = { pendingDelete = null }) { Text("Отмена") }
            }
        )
    }
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
private fun TestDetailScreen(vm: TestsViewModel, test: Test) {
    var title by rememberSaveable(test.id) { mutableStateOf(test.title) }

    Scaffold(
        topBar = {
            TopAppBar(
                title = { Text("Варианты") },
                navigationIcon = {
                    TextButton(onClick = { vm.selectTest(null) }) { Text("Назад") }
                },
                actions = {
                    TextButton(onClick = { vm.addVariant(test.id) }) { Text("Вариант +") }
                }
            )
        }
    ) { padding ->
        LazyColumn(
            modifier = Modifier.fillMaxSize().padding(padding),
            contentPadding = PaddingValues(12.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            item {
                OutlinedTextField(
                    value = title,
                    onValueChange = {
                        title = it
                        vm.renameTest(test.id, it)
                    },
                    label = { Text("Название теста") },
                    singleLine = true,
                    modifier = Modifier.fillMaxWidth()
                )
            }

            itemsIndexed(test.variants, key = { _, variant -> variant.id }) { index, variant ->
                VariantCard(vm, test.id, variant, index)
            }

            item {
                OutlinedButton(
                    onClick = { vm.addVariant(test.id) },
                    modifier = Modifier.fillMaxWidth()
                ) {
                    Text("Добавить вариант")
                }
            }
        }
    }
}

@Composable
private fun VariantCard(vm: TestsViewModel, testId: String, variant: Variant, index: Int) {
    val context = LocalContext.current
    var questions by rememberSaveable(variant.id) { mutableStateOf(variant.questions) }
    var error by remember { mutableStateOf<String?>(null) }

    val pickPicture = rememberLauncherForActivityResult(
        contract = ActivityResultContracts.PickVisualMedia()
    ) { uri: Uri? ->
        if (uri != null && !vm.attachPicture(testId, variant.id, uri)) {
            error = "Не удалось прочитать выбранную картинку"
        }
    }

    Card(modifier = Modifier.fillMaxWidth()) {
        Column(
            modifier = Modifier.padding(12.dp),
            verticalArrangement = Arrangement.spacedBy(8.dp)
        ) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Text(
                    text = "Вариант ${index + 1}",
                    style = MaterialTheme.typography.titleMedium,
                    modifier = Modifier.weight(1f)
                )
                TextButton(onClick = { vm.deleteVariant(testId, variant.id) }) { Text("Удалить") }
            }

            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                OutlinedButton(onClick = {
                    pickPicture.launch(
                        PickVisualMediaRequest(ActivityResultContracts.PickVisualMedia.ImageOnly)
                    )
                }) {
                    Text("Картинка")
                }
                Button(onClick = { error = vm.renderVariant(testId, variant.id) }) {
                    Text("В картинку")
                }
            }

            variant.picture?.let { path ->
                val picture = remember(path) {
                    BitmapFactory.decodeFile(path)?.asImageBitmap()
                }
                if (picture != null) {
                    Image(
                        bitmap = picture,
                        contentDescription = "Картинка к варианту",
                        modifier = Modifier.fillMaxWidth().heightIn(max = 200.dp),
                        contentScale = ContentScale.Fit
                    )
                }
            }

            OutlinedTextField(
                value = questions,
                onValueChange = {
                    questions = it
                    vm.setQuestions(testId, variant.id, it)
                },
                label = { Text("Вопросы (каждый с новой строки)") },
                minLines = 5,
                modifier = Modifier.fillMaxWidth()
            )

            variant.image?.let { path ->
                val version = vm.imageVersion
                val preview = remember(path, version) {
                    BitmapFactory.decodeFile(path)?.asImageBitmap()
                }
                if (preview != null) {
                    Image(
                        bitmap = preview,
                        contentDescription = "Готовый вариант",
                        modifier = Modifier.fillMaxWidth().heightIn(max = 320.dp),
                        contentScale = ContentScale.Fit
                    )
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        Text(
                            text = File(path).name,
                            style = MaterialTheme.typography.bodySmall,
                            modifier = Modifier.weight(1f),
                            maxLines = 1,
                            overflow = TextOverflow.Ellipsis
                        )
                        TextButton(onClick = { shareImage(context, path) }) {
                            Text("Поделиться")
                        }
                    }
                }
            }

            error?.let {
                Text(text = it, color = MaterialTheme.colorScheme.error)
            }
        }
    }
}

private fun shareImage(context: Context, path: String) {
    runCatching {
        val uri = FileProvider.getUriForFile(
            context,
            "${context.packageName}.provider",
            File(path)
        )
        val intent = Intent(Intent.ACTION_SEND).apply {
            type = "image/png"
            putExtra(Intent.EXTRA_STREAM, uri)
            addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
        }
        context.startActivity(Intent.createChooser(intent, "Поделиться"))
    }
}
