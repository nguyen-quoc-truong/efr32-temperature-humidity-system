plugins { //Khai bao plugin cua module app
    alias(libs.plugins.android.application) //Plugin build ung dung Android
    alias(libs.plugins.kotlin.compose) //Plugin bien dich Jetpack Compose
} //Het khoi plugins

android { //Cau hinh Android cua module
    namespace = "com.nguyenquoctruong.blesensorscanner" //Namespace sinh lop R, khong doi
    compileSdk { //Phien ban SDK dung de bien dich
        version = release(36){ //Android 16 (API 36)
            minorApiLevel = 1 //Ban phu 36.1 do Android Studio tao
        } //Het khoi release
    } //Het khoi compileSdk

    defaultConfig { //Cau hinh mac dinh cho moi ban build
        applicationId = "com.nguyenquoctruong.blesensorscanner" //Ma dinh danh app tren may, khong doi
        minSdk = 26 //Chay tu Android 8.0
        targetSdk = 36 //Phien ban Android ma app nham toi
        versionCode = 1 //So phien ban noi bo
        versionName = "1.0" //Ten phien ban hien cho nguoi dung

        testInstrumentationRunner = "androidx.test.runner.AndroidJUnitRunner" //Bo chay test tren thiet bi
    } //Het khoi defaultConfig

    buildTypes { //Cac kieu build
        release { //Ban phat hanh
            isMinifyEnabled = false //Khong rut gon ma de de debug
            proguardFiles(getDefaultProguardFile("proguard-android-optimize.txt"), "proguard-rules.pro") //Luat ProGuard mac dinh va cua project
        } //Het khoi release
    } //Het khoi buildTypes
    compileOptions { //Phien ban Java cua ma nguon
        sourceCompatibility = JavaVersion.VERSION_11 //Ma nguon theo Java 11
        targetCompatibility = JavaVersion.VERSION_11 //Bytecode theo Java 11
    } //Het khoi compileOptions
    buildFeatures { //Bat tinh nang build
        compose = true //Bat Jetpack Compose
    } //Het khoi buildFeatures
} //Het khoi android

dependencies { //Thu vien su dung
    implementation(libs.androidx.core.ktx) //Ham mo rong AndroidX core, FileProvider, ContextCompat
    implementation(libs.androidx.lifecycle.runtime.ktx) //Vong doi va coroutine theo vong doi
    implementation(libs.androidx.activity.compose) //Activity chay giao dien Compose
    implementation(platform(libs.androidx.compose.bom)) //BOM dong bo phien ban cac thu vien Compose
    implementation(libs.androidx.compose.ui) //Nen tang giao dien Compose
    implementation(libs.androidx.compose.ui.graphics) //Ve do hoa Compose
    implementation(libs.androidx.compose.ui.tooling.preview) //Chu thich @Preview
    implementation(libs.androidx.compose.material3) //Thanh phan Material 3
    implementation(libs.androidx.compose.material.icons.extended) //Bo icon mo rong cho giao dien dashboard
    testImplementation(libs.junit) //JUnit cho unit test
    androidTestImplementation(libs.androidx.junit) //JUnit cho test tren thiet bi
    androidTestImplementation(libs.androidx.espresso.core) //Espresso cho test tren thiet bi
    androidTestImplementation(platform(libs.androidx.compose.bom)) //BOM cho thu vien test Compose
    androidTestImplementation(libs.androidx.compose.ui.test.junit4) //Test giao dien Compose
    debugImplementation(libs.androidx.compose.ui.tooling) //Cong cu xem @Preview trong Android Studio
    debugImplementation(libs.androidx.compose.ui.test.manifest) //Manifest phu tro test Compose
} //Het khoi dependencies
