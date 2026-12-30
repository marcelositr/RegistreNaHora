import java.io.FileInputStream
import java.util.Properties

plugins {
    id("com.android.application")
    // The Flutter Gradle Plugin must be applied after the Android and Kotlin Gradle plugins.
    id("dev.flutter.flutter-gradle-plugin")
}

// Assinatura de release (decisão 24): o key.properties real e o .jks
// vivem em diretório privado fora da árvore do repositório; aqui só
// há um link simbólico app/android/key.properties, ignorado pelo Git.
// Sem key.properties, build de release falha com mensagem clara em vez
// de assinar com a chave debug em silêncio; build debug não é afetado.
val keystorePropertiesFile = rootProject.file("key.properties")
val keystoreProperties = Properties()
if (keystorePropertiesFile.exists()) {
    keystoreProperties.load(FileInputStream(keystorePropertiesFile))
}
gradle.taskGraph.whenReady {
    val pedeRelease = allTasks.any { it.name.contains("Release") }
    if (pedeRelease && !keystorePropertiesFile.exists()) {
        throw GradleException(
            "Release assinada exige app/android/key.properties " +
                "(storeFile, storePassword, keyAlias, keyPassword) e o .jks " +
                "correspondente. Gere a chave com keytool e crie o arquivo; " +
                "nunca commite nenhum dos dois. Ver docs/decisoes.md, decisão 24."
        )
    }
}

android {
    lint { checkReleaseBuilds = false }
    namespace = "br.registrenahora.rnh_app"
    compileSdk = flutter.compileSdkVersion
    ndkVersion = flutter.ndkVersion

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    defaultConfig {
        applicationId = "br.registrenahora.rnh_app"
        minSdk = 26
        targetSdk = flutter.targetSdkVersion
        // Versão vem do pubspec.yaml (versionName/versionCode).
        versionCode = flutter.versionCode
        versionName = flutter.versionName
        // O core nativo hoje só é compilado para armeabi-v7a (A01 e
        // aparelhos de campo antigos). Sem o filtro, os plugins
        // empacotam .so de outras ABIs e o APK instala onde a
        // librnh.so não existe, quebrando ao abrir.
        ndk {
            // O Flutter 3.35+ pré-preenche abiFilters com as três ABIs
            // suportadas; sem limpar, o += só soma e nada é filtrado.
            abiFilters.clear()
            abiFilters.addAll(listOf("armeabi-v7a"))
        }
    }

    signingConfigs {
        create("release") {
            if (keystorePropertiesFile.exists()) {
                keyAlias = keystoreProperties["keyAlias"] as String
                keyPassword = keystoreProperties["keyPassword"] as String
                storeFile = file(keystoreProperties["storeFile"] as String)
                storePassword = keystoreProperties["storePassword"] as String
            }
        }
    }

    buildTypes {
        release {
            signingConfig = signingConfigs.getByName("release")
        }
    }
}

kotlin {
    compilerOptions {
        jvmTarget = org.jetbrains.kotlin.gradle.dsl.JvmTarget.JVM_17
    }
}

flutter {
    source = "../.."
}
