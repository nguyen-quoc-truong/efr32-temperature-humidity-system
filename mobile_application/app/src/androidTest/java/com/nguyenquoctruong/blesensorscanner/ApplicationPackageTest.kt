package com.nguyenquoctruong.blesensorscanner //Goi chua test chay tren dien thoai

import androidx.test.ext.junit.runners.AndroidJUnit4 //Bo chay test tren thiet bi Android
import androidx.test.platform.app.InstrumentationRegistry //Lay ngu canh cua app dang test
import org.junit.Assert.assertEquals //Ham so sanh gia tri
import org.junit.Test //Chu thich danh dau ham test
import org.junit.runner.RunWith //Chon bo chay test

@RunWith(AndroidJUnit4::class) //Chay bang AndroidJUnit4 tren dien thoai hoac may ao
class ApplicationPackageTest{ //Kiem tra app cai dung package
    @Test //Danh dau ham test
    fun packageNameIsUnchanged(){ //Ngu canh cua app phai dung ten package
        val appContext = InstrumentationRegistry.getInstrumentation().targetContext //Ngu canh cua app dang test
        assertEquals("com.nguyenquoctruong.blesensorscanner", appContext.packageName) //Package khong duoc doi
    } //Het ham packageNameIsUnchanged
} //Het lop ApplicationPackageTest
