import java.io.FileInputStream
import java.util.Properties

plugins {
    id("com.android.application")
    // The Flutter Gradle Plugin must be applied after the Android and Kotlin Gradle plugins.
    id("dev.flutter.flutter-gradle-plugin")
}

// Assinatura de release (decisão 24): a chave vive fora do repositório,
// em app/android/key.properties + arquivo .jks, ambos no .gitignore.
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
