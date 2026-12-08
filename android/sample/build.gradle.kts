// A user's Android module that runs kiotty TESTs as JUnit tests (system tests ST-22, 23, 24, 30).
plugins {
    id("com.android.library")
    id("org.jetbrains.kotlin.android")
}

val hostLibraryDirectory: String = (project.findProperty("kiotty.hostLibraryDirectory") as String?)
    ?: rootProject.file("../build/android-host").absolutePath

android {
    namespace = "dev.kiotty.sample"
    compileSdk = 35
    ndkVersion = "28.2.13676358"

    defaultConfig {
        minSdk = 24
        testInstrumentationRunner = "androidx.test.runner.AndroidJUnitRunner"
        ndk {
            abiFilters += listOf("arm64-v8a", "armeabi-v7a")
        }
    }
    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
        }
    }
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    kotlinOptions {
        jvmTarget = "17"
    }
    testOptions {
        unitTests.all {
            it.systemProperty("java.library.path", hostLibraryDirectory)
        }
    }
}

dependencies {
    androidTestImplementation(project(":kiotty"))
    androidTestImplementation("androidx.test:runner:1.6.1")
    testImplementation(project(":kiotty"))
}
