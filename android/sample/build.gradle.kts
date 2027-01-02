plugins {
    alias(libs.plugins.android.application)
    alias(libs.plugins.kotlin.compose)
}

android {
    namespace = "com.example.appdimens.games.sample"
    // Compose 2026.12 asks for 37.1. Only the apps of this repository use it; the libraries stay on 37.
    compileSdk { version = release(37) { minorApiLevel = 1 } }

    defaultConfig {
        applicationId = "com.example.appdimens.games.sample"
        minSdk = 24
        targetSdk = 37
        versionCode = 1
        versionName = "3.3.0"
        testInstrumentationRunner = "androidx.test.runner.AndroidJUnitRunner"
    }

    buildTypes {
        release {
            isMinifyEnabled = true
            signingConfig = signingConfigs.getByName("debug") // an example, never published
            proguardFiles(getDefaultProguardFile("proguard-android-optimize.txt"))
        }
    }
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
}

dependencies {
    implementation(project(":library"))
    implementation(project(":library-auto"))
    implementation(project(":library-density"))
    implementation(project(":library-diagonal"))
    implementation(project(":library-fill"))
    implementation(project(":library-fit"))
    implementation(project(":library-fluid"))
    implementation(project(":library-interpolated"))
    implementation(project(":library-logarithmic"))
    implementation(project(":library-percent"))
    implementation(project(":library-perimeter"))
    implementation(project(":library-power"))
    implementation(project(":library-resize"))
    implementation(project(":library-units"))
    implementation(project(":library-custom"))
    implementation(project(":library-graphics"))
    implementation(project(":library-native"))
    implementation(libs.androidx.core.ktx)
    implementation(libs.androidx.activity.compose)
    implementation(platform(libs.androidx.compose.bom))
    implementation(libs.androidx.compose.ui)
    implementation(libs.androidx.compose.material3)
    androidTestImplementation(libs.androidx.junit)
    androidTestImplementation(libs.androidx.test.runner)
    androidTestImplementation(libs.androidx.test.core)
}

kotlin {
    compilerOptions {
        jvmTarget.set(org.jetbrains.kotlin.gradle.dsl.JvmTarget.JVM_17)
    }
}
