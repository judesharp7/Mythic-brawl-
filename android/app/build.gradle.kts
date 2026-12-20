plugins {
    id("com.android.application")
}

val releaseStoreFile = providers.gradleProperty("mythicReleaseStoreFile").orNull
val releaseStorePassword = providers.gradleProperty("mythicReleaseStorePassword").orNull
val releaseKeyAlias = providers.gradleProperty("mythicReleaseKeyAlias").orNull
val releaseKeyPassword = providers.gradleProperty("mythicReleaseKeyPassword").orNull
val hasReleaseSigning = listOf(
    releaseStoreFile,
    releaseStorePassword,
    releaseKeyAlias,
    releaseKeyPassword
).all { !it.isNullOrBlank() }

android {
    namespace = "com.mythicbrawl.game"
    compileSdk = 34

    defaultConfig {
        applicationId = "com.mythicbrawl.game"
        minSdk = 24
        targetSdk = 34
        versionCode = 2
        versionName = "1.1.0"

        ndk {
            // Ship both modern 64-bit and legacy 32-bit ARM builds so the APK
            // installs on the widest range of Android 7+ devices.
            abiFilters += listOf("arm64-v8a", "armeabi-v7a")
        }

        externalNativeBuild {
            cmake {
                cppFlags += listOf("-std=c++20", "-fno-exceptions", "-fno-rtti")
                arguments += listOf("-DANDROID_STL=c++_static")
            }
        }
    }

    signingConfigs {
        create("release") {
            if (hasReleaseSigning) {
                storeFile = file(requireNotNull(releaseStoreFile))
                storePassword = requireNotNull(releaseStorePassword)
                keyAlias = requireNotNull(releaseKeyAlias)
                keyPassword = requireNotNull(releaseKeyPassword)
            }
        }
    }

    buildTypes {
        release {
            isMinifyEnabled = false
            signingConfig = if (hasReleaseSigning) {
                signingConfigs.getByName("release")
            } else {
                null
            }
            proguardFiles(
                getDefaultProguardFile("proguard-android-optimize.txt"),
                "proguard-rules.pro"
            )
        }
        debug {
            isDebuggable = true
            isJniDebuggable = true
        }
    }

    tasks.configureEach {
        if (name == "preReleaseBuild") {
            doFirst {
                check(hasReleaseSigning) {
                    "Release signing is not configured. Add the four mythicRelease* properties " +
                        "to ~/.gradle/gradle.properties; see README.md for setup."
                }
            }
        }
    }

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
        }
    }

    packaging {
        jniLibs {
            useLegacyPackaging = true
        }
    }
}
