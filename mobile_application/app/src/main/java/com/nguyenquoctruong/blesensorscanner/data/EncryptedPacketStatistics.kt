package com.nguyenquoctruong.blesensorscanner.data //Goi chua mo hinh du lieu

const val ENCRYPTED_RATE_WINDOW_MILLIS = 60_000L //Cua so 1 phut de dem goi moi

data class EncryptedPacketStatistics( //Theo doi bo dem cua goi ma hoa, dien thoai khong co khoa nen chi dua vao bo dem
    val lastCounter: Long? = null, //Bo dem cua goi gan nhat, dung de bo goi trung
    val highestCounter: Long? = null, //Bo dem lon nhat da thay
    val newPacketTimes: List<Long> = emptyList(), //Thoi diem nhan cac goi moi trong 1 phut gan nhat
    val backwardsCount: Int = 0, //So lan bo dem di lui
    val lastBackwardsCounter: Long? = null //Bo dem cua lan di lui gan nhat
){ //Bat dau than lop EncryptedPacketStatistics
    fun add(counter: Long, timeMillis: Long): EncryptedPacketStatistics{ //Tra ve thong ke moi sau khi nhan 1 goi ma hoa
        if (counter==lastCounter){ //Board phat lap cung goi trong luc cho chu ky do moi
            return this //Goi trung, khong tinh
        } //Het if goi trung
        val highest = highestCounter //Chep ra bien cuc bo de Kotlin smart cast
        if ((highest!=null) && (counter<highest)){ //Nho hon bo dem lon nhat da thay: dau hieu phat lai
            return copy(lastCounter = counter, backwardsCount = backwardsCount + 1, lastBackwardsCounter = counter) //Ghi nhan canh bao, khong tinh la goi moi
        } //Het if di lui
        if (counter==highest){ //Quay lai dung goi da dem truoc khi bi phat lai
            return copy(lastCounter = counter) //Khong dem 2 lan
        } //Het if da dem
        val recentTimes = newPacketTimes.filter{ time -> timeMillis - time<ENCRYPTED_RATE_WINDOW_MILLIS } //Bo cac goi qua 1 phut de danh sach khong dai mai
        return copy(lastCounter = counter, highestCounter = counter, newPacketTimes = recentTimes + timeMillis) //Goi moi: bo dem tang
    } //Het ham add

    fun newPacketsPerMinute(nowMillis: Long): Int{ //So goi moi nhan duoc trong 1 phut gan nhat
        return newPacketTimes.count{ time -> nowMillis - time<ENCRYPTED_RATE_WINDOW_MILLIS } //Tinh theo dong ho hien tai nen giam dan ve 0 khi mat tin hieu
    } //Het ham newPacketsPerMinute
} //Het lop EncryptedPacketStatistics
