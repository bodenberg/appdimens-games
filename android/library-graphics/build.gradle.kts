import com.vanniktech.maven.publish.AndroidSingleVariantLibrary

plugins {
    alias(libs.plugins.android.library)
    // Unifica a versão do compilador Kotlin (o plugin Compose traz o KGP 2.4)
    alias(libs.plugins.kotlin.compose)
    alias(libs.plugins.vanniktech.maven.publish)
}

android {
    namespace = "com.appdimens.games.graphics"
    compileSdk = 37
    defaultConfig {
        minSdk = 24
        testInstrumentationRunner = "androidx.test.runner.AndroidJUnitRunner"
    }
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
}

dependencies {
    // Runtime exigido pelo compilador Compose (compileOnly: não vaza p/ consumidores)
    compileOnly(libs.androidx.compose.runtime)
    testImplementation(libs.androidx.compose.runtime)
    testImplementation(libs.junit)
    androidTestImplementation(libs.androidx.compose.runtime)
    androidTestImplementation(libs.androidx.junit)
    androidTestImplementation(libs.androidx.test.runner)
}

kotlin {
    compilerOptions {
        jvmTarget.set(org.jetbrains.kotlin.gradle.dsl.JvmTarget.JVM_17)
    }
}

// ─── Publishing (Maven Central) ────────────────────────────────────────────
val isJitPack = System.getenv("JITPACK") == "true"
        || System.getenv("jitpack") == "true"
        || System.getenv("CI") == "true"
        || System.getenv("ci") == "true"

mavenPublishing {
    coordinates(
        "io.github.bodenberg",
        "appdimens-games-graphics",
        providers.gradleProperty("appdimens.version").orElse("3.3.0").get()
    )
    configure(AndroidSingleVariantLibrary())
    pom {
        name.set("AppDimens Games — Graphics")
        description.set("Upscaling (FSR 1, SGSR 1 and 2), downscaling, frame generation, pacing and thermal control for OpenGL ES 3.0 and Vulkan games.")
        url.set("https://github.com/bodenberg/appdimens-games")
        licenses {
            license {
                name.set("Apache License 2.0")
                url.set("https://www.apache.org/licenses/LICENSE-2.0.txt")
            }
            license {
                name.set("MIT")
                url.set("https://github.com/GPUOpen-Effects/FidelityFX-FSR/blob/master/license.txt")
                comments.set("The FSR 1 shaders (EASU, RCAS)")
            }
            license {
                name.set("BSD-3-Clause")
                url.set("https://github.com/SnapdragonGameStudios/snapdragon-gsr/blob/main/LICENSE")
                comments.set("The Snapdragon GSR 1 and 2 shaders")
            }
        }
        developers {
            developer {
                id.set("bodenberg")
                name.set("Jean Bodenberg")
                email.set("jean.bodenberg2@outlook.com")
            }
        }
        scm {
            connection.set("scm:git:github.com/bodenberg/appdimens-games.git")
            developerConnection.set("scm:git:ssh://github.com/bodenberg/appdimens-games.git")
            url.set("https://github.com/bodenberg/appdimens-games")
        }
    }
    if (!isJitPack) {
        publishToMavenCentral()
        signAllPublications()
    }
}
