package com.nguyenquoctruong.blesensorscanner.data //Goi chua mo hinh du lieu

const val AD_TYPE_FLAGS = 0x01 //Loai AD: Flags
const val AD_TYPE_SHORTENED_LOCAL_NAME = 0x08 //Loai AD: ten rut gon
const val AD_TYPE_COMPLETE_LOCAL_NAME = 0x09 //Loai AD: ten day du
const val AD_TYPE_TX_POWER_LEVEL = 0x0A //Loai AD: cong suat phat
const val AD_TYPE_MANUFACTURER_SPECIFIC_DATA = 0xFF //Loai AD: du lieu nha san xuat

class AdvertisingStructure( //Mot AD structure dang length-type-value trong goi quang ba
    val length: Int, //Byte do dai, tinh ca byte type
    val type: Int, //Byte loai AD
    val data: ByteArray //Cac byte gia tri, dai length - 1
){ //Bat dau than lop AdvertisingStructure
    override fun equals(other: Any?): Boolean{ //So sanh theo noi dung mang thay vi theo dia chi
        if (this===other){ //Cung mot doi tuong
            return true //Chac chan bang nhau
        } //Het if cung doi tuong
        if (other !is AdvertisingStructure){ //Khac kieu
            return false //Khong the bang nhau
        } //Het if khac kieu
        return (length==other.length) && (type==other.type) && (data.contentEquals(other.data)) //So sanh tung truong
    } //Het ham equals

    override fun hashCode(): Int{ //Ma bam phai khop voi equals
        var result = length //Bat dau tu do dai
        result = 31*result + type //Tron them loai AD
        result = 31*result + data.contentHashCode() //Tron them noi dung mang
        return result //Tra ve ma bam
    } //Het ham hashCode

    override fun toString(): String{ //Chuoi de doc khi debug va khi test that bai
        return "AdvertisingStructure(length=$length, type=$type, data=${toHexString(data)})" //In ra dang hex
    } //Het ham toString
} //Het lop AdvertisingStructure

fun parseAdvertisingStructures(bytes: ByteArray): List<AdvertisingStructure>{ //Tach goi quang ba thanh cac AD structure, khong doc vuot mang
    val structures = mutableListOf<AdvertisingStructure>() //Danh sach ket qua
    var index = 0 //Vi tri byte length cua structure hien tai
    while (index<bytes.size){ //Con byte de doc
        val length = bytes[index].toInt() and 0xFF //Do dai structure, doc khong dau
        if (length==0){ //Length 0 la phan dem cuoi goi
            break //Dung tach
        } //Het if length bang 0
        val lastIndex = index + length //Vi tri byte cuoi cua structure nay
        if (lastIndex>=bytes.size){ //Structure bi cat giua chung
            break //Dung de khong doc vuot mang
        } //Het if bi cat
        val type = bytes[index + 1].toInt() and 0xFF //Byte loai AD ngay sau byte length
        val data = bytes.copyOfRange(index + 2, lastIndex + 1) //Lay phan gia tri, copyOfRange khong lay chi so cuoi
        structures.add(AdvertisingStructure(length, type, data)) //Them vao ket qua
        index = lastIndex + 1 //Nhay toi structure tiep theo
    } //Het vong while
    return structures //Tra ve danh sach structure
} //Het ham parseAdvertisingStructures

fun manufacturerDataFromStructures(structures: List<AdvertisingStructure>, companyIdentifier: Int): ByteArray?{ //Lay du lieu nha san xuat da bo ma cong ty, giong getManufacturerSpecificData cua Android
    for (structure in structures){ //Duyet tung structure
        if ((structure.type==AD_TYPE_MANUFACTURER_SPECIFIC_DATA) && (structure.data.size>=2)){ //Dung loai va du 2 byte ma cong ty
            val company = SensorAdvertisementParser.readUInt16LittleEndian(structure.data, 0) //Ma cong ty little-endian
            if (company==companyIdentifier){ //Dung cong ty can tim
                return structure.data.copyOfRange(2, structure.data.size) //Bo 2 byte ma cong ty
            } //Het if dung cong ty
        } //Het if dung loai
    } //Het vong for
    return null //Khong tim thay
} //Het ham manufacturerDataFromStructures

fun trimAdvertisingPadding(bytes: ByteArray): ByteArray{ //Cat cac byte 0 dem thua o cuoi scanRecord, giu nguyen byte 0 nam trong du lieu that
    var end = 0 //Vi tri sau byte cuoi cua structure hop le cuoi cung
    var index = 0 //Vi tri byte length dang xet
    while (index<bytes.size){ //Con byte de doc
        val length = bytes[index].toInt() and 0xFF //Do dai structure
        if ((length==0) || (index + length>=bytes.size)){ //Gap phan dem hoac structure bi cat
            break //Dung, phan con lai la byte thua
        } //Het if gap phan dem
        index += length + 1 //Nhay qua structure nay
        end = index //Cap nhat diem cat
    } //Het vong while
    return bytes.copyOfRange(0, end) //Khong cat theo byte 0 vi byte cao bo dem thuong bang 0
} //Het ham trimAdvertisingPadding

fun toHexString(bytes: ByteArray): String{ //Doi mang byte thanh chuoi hex chia nhom 2 ky tu
    return bytes.joinToString(separator = " "){ byte -> "%02X".format(byte.toInt() and 0xFF) } //Moi byte 2 ky tu hoa, cach nhau 1 dau cach
} //Het ham toHexString
