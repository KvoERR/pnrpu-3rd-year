# Правила ProGuard для release-сборки.
# kotlinx.serialization генерирует сериализаторы на этапе компиляции,
# поэтому при minifyEnabled = true нужны правила keep.
-keepattributes *Annotation*, InnerClasses
-dontnote kotlinx.serialization.**
-keepclassmembers class ru.pnrpu.kgtest.data.** {
    *** Companion;
}
-keepclasseswithmembers class ru.pnrpu.kgtest.data.** {
    kotlinx.serialization.KSerializer serializer(...);
}
