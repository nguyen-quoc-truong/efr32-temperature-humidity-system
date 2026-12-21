plugins { //Plugin dung chung, module app tu bat
    alias(libs.plugins.android.application) apply false //Plugin build ung dung Android
    alias(libs.plugins.kotlin.compose) apply false //Plugin bien dich Jetpack Compose
} //Het khoi plugins
