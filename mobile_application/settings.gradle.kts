pluginManagement { //Noi tai plugin Gradle
    repositories { //Danh sach kho plugin
        google { //Kho cua Google, chi lay nhom Android
            content { //Gioi han nhom thu vien
                includeGroupByRegex("com\\.android.*") //Plugin Android
                includeGroupByRegex("com\\.google.*") //Thu vien Google
                includeGroupByRegex("androidx.*") //Thu vien AndroidX
            } //Het khoi content
        } //Het khoi google
        mavenCentral() //Kho Maven Central
        gradlePluginPortal() //Kho plugin cua Gradle
    } //Het khoi repositories
} //Het khoi pluginManagement
plugins { //Plugin cho ca project
    id("org.gradle.toolchains.foojay-resolver-convention") version "1.0.0" //Tu tai JDK khi thieu
} //Het khoi plugins
dependencyResolutionManagement { //Noi tai thu vien
    repositoriesMode.set(RepositoriesMode.FAIL_ON_PROJECT_REPOS) //Module khong duoc khai bao kho rieng
    repositories { //Danh sach kho thu vien
        google() //Kho AndroidX
        mavenCentral() //Kho Maven Central
    } //Het khoi repositories
} //Het khoi dependencyResolutionManagement

rootProject.name = "Ble Sensor Scanner" //Ten project
include(":app") //Module duy nhat
