plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
    id("org.jetbrains.kotlin.plugin.compose")
}

android {
    namespace = "org.freac.android"
    compileSdk = 34

    defaultConfig {
        applicationId = "org.freac.android"
        minSdk = 26
        targetSdk = 34
        versionCode = 1
        versionName = "1.1.7-android"

        ndk {
            abiFilters += listOf("arm64-v8a")
        }

        externalNativeBuild {
            cmake {
                arguments += listOf(
                    "-DANDROID_ABI=arm64-v8a",
                    "-DANDROID_PLATFORM=android-26",
                    "-DANDROID_STL=c++_static",
                    "-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON",
                    "-DFREAC_THIRD_PARTY_STAGE_TO_JNI_DIR=ON"
                )
                targets += listOf(
                    "freac_jni",
                    "boca_decoder_flac",
                    "boca_decoder_mpg123",
                    "boca_decoder_vorbis",
                    "boca_decoder_opus",
                    "boca_decoder_fdkaac",
                    "boca_decoder_faad2",
                    "boca_decoder_sndfile",
                    "boca_decoder_mad",
                    "boca_decoder_lame",
                    "boca_encoder_flac",
                    "boca_encoder_lame",
                    "boca_encoder_vorbis",
                    "boca_encoder_opus",
                    "boca_encoder_fdkaac",
                    "boca_encoder_faac",
                    "boca_encoder_voaacenc",
                    "boca_encoder_sndfile",
                    "boca_encoder_sndfile_wave",
                    "boca_encoder_meh",
                    "boca_muxer_ogg",
                    "boca_muxer_mp4",
                    "boca_tagger_flac",
                    "boca_tagger_vorbis",
                    "boca_tagger_mp4",
                    "boca_dsp_resample",
                    "boca_dsp_rubberband"
                )
            }
        }
    }

    buildTypes {
        release {
            isMinifyEnabled = true
            isShrinkResources = true
            proguardFiles(
                getDefaultProguardFile("proguard-android-optimize.txt"),
                "proguard-rules.pro"
            )
        }
        debug {
            isMinifyEnabled = false
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    kotlinOptions {
        jvmTarget = "17"
    }

    buildFeatures {
        compose = true
    }

    externalNativeBuild {
        cmake {
            path = file("../../CMakeLists.txt")
            version = "3.22.1"
        }
    }

    sourceSets {
        getByName("main") {
            jniLibs.srcDirs(
                "src/main/jniLibs"
            )
        }
    }

    packaging {
        jniLibs {
            useLegacyPackaging = true
        }
    }
}

dependencies {
    implementation(platform("androidx.compose:compose-bom:2024.10.01"))
    implementation("androidx.compose.ui:ui")
    implementation("androidx.compose.ui:ui-graphics")
    implementation("androidx.compose.ui:ui-tooling-preview")
    implementation("androidx.compose.material3:material3")
    implementation("androidx.compose.material3:material3-window-size-class")
    implementation("androidx.compose.material:material-icons-extended")
    implementation("androidx.activity:activity-compose:1.9.3")
    implementation("androidx.core:core-ktx:1.13.1")
    implementation("androidx.lifecycle:lifecycle-runtime-ktx:2.8.6")
    implementation("androidx.lifecycle:lifecycle-viewmodel-compose:2.8.6")
    implementation("androidx.documentfile:documentfile:1.0.1")
}
