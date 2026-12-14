import AsyncStorage from '@react-native-async-storage/async-storage';
import * as ImagePicker from 'expo-image-picker';
import { useCallback, useEffect, useRef, useState } from 'react';
import {
  ActivityIndicator, Alert, FlatList, Image, Pressable, SafeAreaView,
  ScrollView, StatusBar, StyleSheet, Text, TextInput, View,
} from 'react-native';
// Для SDK 54 и новее API переехало в /legacy; на старых SDK импортируйте просто 'expo-file-system'
import * as FileSystem from 'expo-file-system/legacy';
import * as Sharing from 'expo-sharing';
import { WebView } from 'react-native-webview';
import { RENDERER_HTML } from '../renderer';

type Variant = { id: string; questions: string; pictures: string[]; image: string | null };
type Test = { id: string; title: string; variants: Variant[] };
type Data = { tests: Test[] };

const STORAGE_KEY = 'tests_data_v1';

const uuid = () => Math.random().toString(36).slice(2) + Date.now().toString(36);

function safeName(text: string, fallback = 'тест', limit = 60) {
  const cleaned = (text || '')
    .trim()
    .replace(/[\\/:*?"<>|\r\n\t]+/g, '_')
    .replace(/^[ .]+|[ .]+$/g, '');
  return cleaned.slice(0, limit) || fallback;
}

const newVariant = (questions = ''): Variant =>
  ({ id: uuid(), questions, pictures: [], image: null });
const newTest = (title: string): Test => ({ id: uuid(), title, variants: [newVariant()] });

function migrate(raw: any): Data | null {
  if (!raw || !Array.isArray(raw.tests)) return null;
  const tests: Test[] = raw.tests.map((t: any) => ({
    id: t.id || uuid(),
    title: typeof t.title === 'string' ? t.title : '',
    variants: Array.isArray(t.variants)
      ? t.variants.map((v: any) => ({
          id: v.id || uuid(),
          questions: typeof v.questions === 'string' ? v.questions : '',
          // старые пути к файлам с десктопа не переносим — только base64
          pictures: Array.isArray(v.pictures)
            ? v.pictures.filter((p: any) => typeof p === 'string' && p.startsWith('data:'))
            : [],
          image: typeof v.image === 'string' && v.image.startsWith('data:') ? v.image : null,
        }))
      : [],
  }));
  return { tests: tests.length ? tests : [newTest('Тест 1')] };
}

export default function App() {
  const [data, setData] = useState<Data | null>(null);
  const [selectedId, setSelectedId] = useState<string | null>(null);
  const [busy, setBusy] = useState(false);
  const [toast, setToast] = useState<{ text: string; error?: boolean } | null>(null);

  const webRef = useRef<any>(null); // исправлено
  const pending = useRef(new Map<string, { resolve: (v: string) => void; reject: (e: Error) => void }>());
  const toastTimer = useRef<ReturnType<typeof setTimeout> | null>(null);
  const saveTimer = useRef<ReturnType<typeof setTimeout> | null>(null);
  const dataRef = useRef<Data | null>(null);
  dataRef.current = data;

  // --- загрузка и сохранение ---
  useEffect(() => {
    AsyncStorage.getItem(STORAGE_KEY)
      .then((raw) => {
        if (raw) {
          const parsed = migrate(JSON.parse(raw));
          if (parsed) { setData(parsed); return; }
        }
      })
      .catch(() => {})
      .finally(() => {
        if (!dataRef.current) setData({ tests: [newTest('Тест 1')] });
      });
  }, []);

  const persistNow = useCallback((next: Data) => {
    AsyncStorage.setItem(STORAGE_KEY, JSON.stringify(next)).catch(() => {});
  }, []);

  const commit = useCallback((mutate: (d: Data) => Data) => {
    setData((prev) => {
      if (!prev) return prev;
      const next = mutate(prev);
      if (saveTimer.current) clearTimeout(saveTimer.current);
      saveTimer.current = setTimeout(() => persistNow(next), 400);
      return next;
    });
  }, [persistNow]);

  const showToast = useCallback((text: string, error = false) => {
    setToast({ text, error });
    if (toastTimer.current) clearTimeout(toastTimer.current);
    toastTimer.current = setTimeout(() => setToast(null), 3000);
  }, []);

  // --- мост к рендеру в WebView ---
  const onWebViewMessage = (e: any) => {
    try {
      const msg = JSON.parse(e.nativeEvent.data);
      const entry = pending.current.get(msg.id);
      if (!entry) return;
      pending.current.delete(msg.id);
      if (msg.type === 'rendered') entry.resolve(msg.data);
      else entry.reject(new Error(msg.message || 'Ошибка рендера'));
    } catch {}
  };

  const renderTape = useCallback((payload: { title: string; questions: string[]; pictures: string[] }) => {
    return new Promise<string>((resolve, reject) => {
      const id = uuid();
      pending.current.set(id, { resolve, reject });
      webRef.current?.postMessage(JSON.stringify({ id, ...payload }));
      setTimeout(() => {
        if (pending.current.has(id)) {
          pending.current.delete(id);
          reject(new Error('Рендер не ответил за 30 секунд'));
        }
      }, 30000);
    });
  }, []);

  // --- действия ---
  const updateTest = (testId: string, patch: Partial<Test>) =>
    commit((d) => ({
      tests: d.tests.map((t) => (t.id !== testId ? t : { ...t, ...patch })),
    }));

  const updateVariant = (testId: string, variantId: string, patch: Partial<Variant>) =>
    commit((d) => ({
      tests: d.tests.map((t) =>
        t.id !== testId ? t : {
          ...t,
          variants: t.variants.map((v) => (v.id !== variantId ? v : { ...v, ...patch })),
        }),
    }));

  const addTest = () => {
    const test = newTest('Тест ' + ((dataRef.current?.tests.length || 0) + 1));
    commit((d) => ({ tests: [...d.tests, test] }));
    setSelectedId(test.id);
  };

  const askDeleteTest = (test: Test) => {
    Alert.alert(
      'Удалить тест?',
      '«' + (test.title || 'Без названия') + '» и все его варианты будут удалены.',
      [
        { text: 'Отмена', style: 'cancel' },
        {
          text: 'Удалить', style: 'destructive',
          onPress: () => commit((d) => {
            const tests = d.tests.filter((t) => t.id !== test.id);
            if (selectedId === test.id) setSelectedId(tests[0]?.id || null);
            return { tests };
          }),
        },
      ],
    );
  };

  const addVariant = (testId: string) =>
    commit((d) => ({
      tests: d.tests.map((t) =>
        t.id !== testId ? t : { ...t, variants: [...t.variants, newVariant()] }),
    }));

  const removeVariant = (testId: string, variantId: string) =>
    commit((d) => ({
      tests: d.tests.map((t) =>
        t.id !== testId ? t : { ...t, variants: t.variants.filter((v) => v.id !== variantId) }),
    }));

  const removePicture = (testId: string, variantId: string, idx: number) =>
    commit((d) => ({
      tests: d.tests.map((t) =>
        t.id !== testId ? t : {
          ...t,
          variants: t.variants.map((v) =>
            v.id !== variantId
              ? v
              : { ...v, pictures: v.pictures.filter((_, i) => i !== idx) }),
        }),
    }));

  const attachPictures = async (testId: string, variantId: string) => {
    try {
      const res = await ImagePicker.launchImageLibraryAsync({
        mediaTypes: ['images'],
        allowsMultipleSelection: true,
        quality: 0.8,
        base64: true,
      });
      if (res.canceled || !res.assets?.length) return;
      const added = res.assets
        .filter((a) => a.base64)
        .map((a) => `data:${a.mimeType || 'image/png'};base64,${a.base64}`);
      if (!added.length) { showToast('Не удалось прочитать выбранные файлы.', true); return; }
      commit((d) => ({
        tests: d.tests.map((t) =>
          t.id !== testId ? t : {
            ...t,
            variants: t.variants.map((v) =>
              v.id !== variantId ? v : { ...v, pictures: [...v.pictures, ...added] }),
          }),
      }));
    } catch (e: any) {
      Alert.alert('Ошибка', String(e?.message || e));
    }
  };

  const saveAndShare = async (dataUrl: string, name: string) => {
    const base64 = dataUrl.replace(/^data:image\/png;base64,/, '');
    const fileUri = FileSystem.cacheDirectory + name;
    await FileSystem.writeAsStringAsync(fileUri, base64, {
      encoding: FileSystem.EncodingType.Base64,
    });
    if (await Sharing.isAvailableAsync()) {
      await Sharing.shareAsync(fileUri, { mimeType: 'image/png', dialogTitle: 'Готовая картинка' });
    }
  };

  const makeImage = async (test: Test, variant: Variant, index: number) => {
    const questions = variant.questions.split('\n').map((s) => s.trim()).filter(Boolean);
    if (!questions.length) {
      showToast('Добавьте хотя бы один вопрос — иначе картинка получится пустой.', true);
      return;
    }
    try {
      setBusy(true);
      const dataUrl = await renderTape({
        title: test.title || 'Тест',
        questions,
        pictures: variant.pictures || [],
      });
      updateVariant(test.id, variant.id, { image: dataUrl });
      showToast('Готово: ' + safeName(test.title) + '_вариант' + (index + 1) + '.png');
      await saveAndShare(dataUrl, safeName(test.title) + '_вариант' + (index + 1) + '.png');
    } catch (e: any) {
      Alert.alert('Ошибка рендера', String(e?.message || e));
    } finally {
      setBusy(false);
    }
  };

  // --- пока данные не загружены ---
  if (!data) {
    return (
      <SafeAreaView style={styles.center}>
        <ActivityIndicator size="large" />
      </SafeAreaView>
    );
  }

  const selectedTest = data.tests.find((t) => t.id === selectedId) || null;

  return (
    <SafeAreaView style={styles.root}>
      <StatusBar barStyle="dark-content" />
      <WebView
        ref={webRef}
        source={{ html: RENDERER_HTML }}
        originWhitelist={['*']}
        onMessage={onWebViewMessage}
        pointerEvents="none"
        containerStyle={{ position: 'absolute', width: 1, height: 1, opacity: 0.01 }}
        style={{ width: 1, height: 1, opacity: 0.01 }}
      />

      {!selectedTest ? (
        /* ---------- список тестов ---------- */
        <View style={styles.listWrap}>
          <View style={styles.listHeader}>
            <Text style={styles.h1}>Тесты</Text>
            <Pressable style={styles.fabSmall} onPress={addTest}>
              <Text style={styles.fabSmallText}>+</Text>
            </Pressable>
          </View>
          <FlatList
            data={data.tests}
            keyExtractor={(t) => t.id}
            contentContainerStyle={{ padding: 12, gap: 6 }}
            ListEmptyComponent={
              <Text style={styles.muted}>Пока нет тестов</Text>
            }
            renderItem={({ item }) => (
              <Pressable style={styles.tile} onPress={() => setSelectedId(item.id)}>
                <View style={{ flex: 1 }}>
                  <Text style={styles.tileTitle} numberOfLines={1}>
                    {item.title || 'Без названия'}
                  </Text>
                  <Text style={styles.tileSub}>Вариантов: {item.variants.length}</Text>
                </View>
                <Pressable hitSlop={10} onPress={() => askDeleteTest(item)}>
                  <Text style={styles.tileDelete}>✕</Text>
                </Pressable>
              </Pressable>
            )}
          />
        </View>
      ) : (
        /* ---------- редактор теста ---------- */
        <ScrollView contentContainerStyle={styles.editor}>
          <Pressable onPress={() => setSelectedId(null)}>
            <Text style={styles.back}>← Тесты</Text>
          </Pressable>
          <TextInput
            style={styles.titleInput}
            value={selectedTest.title}
            onChangeText={(v) => updateTest(selectedTest.id, { title: v })}
            placeholder="Название теста"
          />
          <View style={styles.variantHeader}>
            <Text style={styles.h2}>Варианты</Text>
            <Pressable style={styles.button} onPress={() => addVariant(selectedTest.id)}>
              <Text style={styles.buttonText}>Добавить вариант</Text>
            </Pressable>
          </View>

          {selectedTest.variants.map((variant, index) => (
            <View key={variant.id} style={styles.card}>
              <View style={styles.cardHeader}>
                <Text style={styles.h3}>Вариант {index + 1}</Text>
                <Pressable style={styles.linkBtn} onPress={() => attachPictures(selectedTest.id, variant.id)}>
                  <Text style={styles.linkText}>Картинка</Text>
                </Pressable>
                <Pressable style={styles.button} onPress={() => makeImage(selectedTest, variant, index)}>
                  <Text style={styles.buttonText}>На печать</Text>
                </Pressable>
                <Pressable hitSlop={10} onPress={() => removeVariant(selectedTest.id, variant.id)}>
                  <Text style={styles.tileDelete}>✕</Text>
                </Pressable>
              </View>

              {variant.pictures.length > 0 && (
                <View style={styles.picsBlock}>
                  {variant.pictures.map((src, i) => (
                    <View key={i} style={styles.picRow}>
                      <Image source={{ uri: src }} style={styles.picThumb} />
                      <Text style={styles.picLabel} numberOfLines={1}>Рисунок {i + 1}</Text>
                      <Pressable hitSlop={10} onPress={() => removePicture(selectedTest.id, variant.id, i)}>
                        <Text style={styles.tileDelete}>✕</Text>
                      </Pressable>
                    </View>
                  ))}
                </View>
              )}

              <TextInput
                style={styles.questionsInput}
                value={variant.questions}
                onChangeText={(v) => updateVariant(selectedTest.id, variant.id, { questions: v })}
                multiline
                placeholder="Каждый вопрос — с новой строки"
                textAlignVertical="top"
              />

              {variant.image ? (
                <View style={styles.previewBox}>
                  <Image source={{ uri: variant.image }} style={styles.preview} resizeMode="contain" />
                </View>
              ) : null}
            </View>
          ))}

          {selectedTest.variants.length === 0 && (
            <Text style={styles.muted}>В этом тесте нет вариантов — добавьте первый.</Text>
          )}
        </ScrollView>
      )}

      {busy && (
        <View style={styles.busyOverlay}>
          <ActivityIndicator size="large" />
        </View>
      )}
      {toast && (
        <View style={[styles.toast, toast.error && styles.toastError]}>
          <Text style={styles.toastText}>{toast.text}</Text>
        </View>
      )}
    </SafeAreaView>
  );
}

const styles = StyleSheet.create({
  root: { flex: 1, backgroundColor: '#FAFAFA' },
  center: { flex: 1, alignItems: 'center', justifyContent: 'center' },
  listWrap: { flex: 1 },
  listHeader: {
    flexDirection: 'row', alignItems: 'center', padding: 16,
    borderBottomWidth: 1, borderBottomColor: '#E0E0E0',
  },
  h1: { fontSize: 22, fontWeight: '700', flex: 1 },
  h2: { fontSize: 18, fontWeight: '700', flex: 1 },
  h3: { fontSize: 16, fontWeight: '700', flex: 1 },
  fabSmall: {
    width: 36, height: 36, borderRadius: 18, backgroundColor: '#1E88E5',
    alignItems: 'center', justifyContent: 'center',
  },
  fabSmallText: { color: '#fff', fontSize: 22, marginTop: -2 },
  tile: {
    flexDirection: 'row', alignItems: 'center', gap: 8,
    backgroundColor: '#fff', borderRadius: 8, padding: 12,
    borderWidth: 1, borderColor: '#E0E0E0',
  },
  tileTitle: { fontSize: 15, fontWeight: '600' },
  tileSub: { fontSize: 12, color: '#757575', marginTop: 2 },
  tileDelete: { fontSize: 16, color: '#9E9E9E', paddingHorizontal: 6 },
  editor: { padding: 16, gap: 14, paddingBottom: 40 },
  back: { color: '#1E88E5', fontSize: 15, paddingVertical: 4 },
  titleInput: {
    backgroundColor: '#fff', borderWidth: 1, borderColor: '#E0E0E0',
    borderRadius: 8, padding: 12, fontSize: 18,
  },
  variantHeader: { flexDirection: 'row', alignItems: 'center' },
  button: {
    backgroundColor: '#1E88E5', borderRadius: 8, paddingVertical: 8, paddingHorizontal: 14,
  },
  buttonText: { color: '#fff', fontWeight: '600' },
  linkBtn: { paddingVertical: 8, paddingHorizontal: 8 },
  linkText: { color: '#1E88E5', fontWeight: '600' },
  card: {
    backgroundColor: '#fff', borderWidth: 1, borderColor: '#E0E0E0',
    borderRadius: 10, padding: 14, gap: 10,
  },
  cardHeader: { flexDirection: 'row', alignItems: 'center', gap: 4 },
  picsBlock: {
    backgroundColor: '#FAFAFA', borderWidth: 1, borderColor: '#E0E0E0',
    borderRadius: 8, padding: 8, gap: 6,
  },
  picRow: { flexDirection: 'row', alignItems: 'center', gap: 10 },
  picThumb: { width: 64, height: 44, borderRadius: 4, backgroundColor: '#fff' },
  picLabel: { flex: 1, fontSize: 12, color: '#616161' },
  questionsInput: {
    backgroundColor: '#FAFAFA', borderWidth: 1, borderColor: '#E0E0E0',
    borderRadius: 8, padding: 12, minHeight: 120, fontSize: 15,
  },
  previewBox: {
    borderWidth: 1, borderColor: '#E0E0E0', borderRadius: 8,
    backgroundColor: '#fff', padding: 6,
  },
  preview: { width: '100%', height: 150 },
  busyOverlay: {
    ...StyleSheet.absoluteFill, // исправлено
    backgroundColor: 'rgba(255,255,255,0.6)',
    alignItems: 'center',
    justifyContent: 'center',
  },
  toast: {
    position: 'absolute', bottom: 30, left: 20, right: 20,
    backgroundColor: '#424242', borderRadius: 8, padding: 12,
  },
  toastError: { backgroundColor: '#E53935' },
  toastText: { color: '#fff', textAlign: 'center' },
  muted: { color: '#9E9E9E', fontSize: 13, textAlign: 'center', padding: 16 },
});