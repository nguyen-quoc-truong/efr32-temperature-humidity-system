package com.nguyenquoctruong.blesensorscanner.data //Goi chua mo hinh du lieu

object SensorAdvertisementParser{ //Bo giai ma du lieu nha san xuat, Kotlin thuan de chay unit test tren may tinh
    const val COMPANY_IDENTIFIER = 0xFFFF //Ma cong ty firmware dat trong goi quang ba
    const val MANUFACTURER_DATA_LENGTH = 11 //So byte toi thieu sau khi Android bo 2 byte ma cong ty
    const val COUNTER_MODULO = 65536 //Bo dem 16 bit nen quay vong sau 65535
    const val FLAG_DHT22_VALID = 0x01 //Bit 0 cua byte co: so do DHT22 hop le
    const val FLAG_AHT20_VALID = 0x02 //Bit 1 cua byte co: so do AHT20 hop le
    const val FLAGS_INDEX = 0 //Vi tri byte co trang thai trong mang 11 byte
    const val DHT22_TEMPERATURE_INDEX = 1 //Vi tri byte thap nhiet do DHT22
    const val DHT22_HUMIDITY_INDEX = 3 //Vi tri byte thap do am DHT22
    const val AHT20_TEMPERATURE_INDEX = 5 //Vi tri byte thap nhiet do AHT20
    const val AHT20_HUMIDITY_INDEX = 7 //Vi tri byte thap do am AHT20
    const val COUNTER_INDEX = 9 //Vi tri byte thap bo dem chu ky do
    const val ENCRYPTED_FLAG = 0x80 //Bit 7 cua header bang 1 la goi ma hoa, goi thuong chi co gia tri 0..3
    const val FORMAT_VERSION_MASK = 0x7F //Bit 0-6 cua header la phien ban dinh dang
    const val ENCRYPTED_FORMAT_VERSION = 1 //Phien ban goi ma hoa app hieu duoc, header day du la 0x81
    const val ENCRYPTED_DATA_LENGTH = 15 //Goi ma hoa co dung 15 byte sau ma cong ty: header 1 + bo dem 4 + ban ma 6 + tag 4
    const val HEADER_INDEX = 0 //Goi ma hoa: vi tri header, trung vi tri byte co cua goi thuong
    const val ENCRYPTED_COUNTER_INDEX = 1 //Goi ma hoa: vi tri byte thap bo dem 32 bit
    const val CIPHERTEXT_INDEX = 5 //Goi ma hoa: vi tri ban ma
    const val CIPHERTEXT_LENGTH = 6 //Goi ma hoa: so byte ban ma
    const val TAG_INDEX = 11 //Goi ma hoa: vi tri tag xac thuc
    const val TAG_LENGTH = 4 //Goi ma hoa: so byte tag xac thuc

    fun parsePacket(data: ByteArray?): SensorAdvertisement?{ //Nhan dien va giai ma moi loai goi cua Sensor Node, null khi khong phai goi cua Sensor Node
        if ((data==null) || (data.isEmpty())){ //Khong co du lieu nha san xuat 0xFFFF
            return null //Bo qua goi nay
        } //Het if khong co du lieu
        val header = data[HEADER_INDEX].toInt() and 0xFF //Byte dau tien sau ma cong ty, doc khong dau
        if ((header and ENCRYPTED_FLAG)==0){ //Bit 7 tat la goi thuong
            return parseManufacturerData(data) //Giu nguyen cach doc goi thuong
        } //Het if goi thuong
        val formatVersion = header and FORMAT_VERSION_MASK //Phien ban dinh dang
        if ((formatVersion!=ENCRYPTED_FORMAT_VERSION) || (data.size!=ENCRYPTED_DATA_LENGTH)){ //Phien ban la hoac sai do dai
            return UnknownSensorAdvertisement(header, data.size) //Bao goi la, khong doan noi dung
        } //Het if goi la
        return EncryptedSensorAdvertisement( //Goi ma hoa dung dinh dang
            formatVersion = formatVersion, //Phien ban 1
            counter = readUInt32LittleEndian(data, ENCRYPTED_COUNTER_INDEX), //Bo dem khong ma hoa nen doc duoc
            ciphertext = data.copyOfRange(CIPHERTEXT_INDEX, CIPHERTEXT_INDEX + CIPHERTEXT_LENGTH), //6 byte ban ma, khong giai ma
            tag = data.copyOfRange(TAG_INDEX, TAG_INDEX + TAG_LENGTH) //4 byte tag, khong kiem tra duoc vi khong co khoa
        ) //Het khoi tao EncryptedSensorAdvertisement
    } //Het ham parsePacket

    fun parseManufacturerData(data: ByteArray?): PlainSensorAdvertisement?{ //Giai ma goi thuong 11 byte thanh du lieu cam bien, sai dinh dang hoac goi ma hoa thi tra ve null
        if (data==null){ //Goi khong co du lieu nha san xuat 0xFFFF
            return null //Bo qua goi nay
        } //Het if kiem tra null
        if (data.size<MANUFACTURER_DATA_LENGTH){ //Mang qua ngan, doc tiep se vuot mang
            return null //Bo qua goi loi
        } //Het if kiem tra do dai
        val statusFlags = data[FLAGS_INDEX].toInt() and 0xFF //Byte co trang thai, doc khong dau
        if ((statusFlags and ENCRYPTED_FLAG)!=0){ //Goi ma hoa hoac goi la
            return null //Khong doc ban ma nhu so do
        } //Het if khong phai goi thuong
        val dht22 = readSensor(data, statusFlags, FLAG_DHT22_VALID, DHT22_TEMPERATURE_INDEX, DHT22_HUMIDITY_INDEX) //So do DHT22 hoac null
        val aht20 = readSensor(data, statusFlags, FLAG_AHT20_VALID, AHT20_TEMPERATURE_INDEX, AHT20_HUMIDITY_INDEX) //So do AHT20 hoac null
        val counter = readUInt16LittleEndian(data, COUNTER_INDEX) //Bo dem la so khong dau
        return PlainSensorAdvertisement(statusFlags, dht22, aht20, counter) //Tra ve du lieu da giai ma
    } //Het ham parseManufacturerData

    private fun readSensor(data: ByteArray, statusFlags: Int, validFlag: Int, temperatureIndex: Int, humidityIndex: Int): SensorReading?{ //Doc so do 1 cam bien neu bit hop le bat
        if ((statusFlags and validFlag)==0){ //Bit hop le tat
            return null //Firmware giu nguyen 4 byte cu nen phai bo qua, khong doc
        } //Het if bit tat
        val temperatureTenths = readInt16LittleEndian(data, temperatureIndex) //Nhiet do la so co dau
        val humidityTenths = readUInt16LittleEndian(data, humidityIndex) //Do am la so khong dau
        return SensorReading(temperatureTenths, humidityTenths) //Tra ve so do
    } //Het ham readSensor

    fun readInt16LittleEndian(data: ByteArray, index: Int): Int{ //Doc so 16 bit co dau, byte thap truoc
        val low = data[index].toInt() and 0xFF //Byte thap, bo dau cua kieu Byte
        val high = data[index + 1].toInt() //Byte cao, giu dau de ra so am dung
        return (high shl 8) or low //Ghep 2 byte thanh so 16 bit
    } //Het ham readInt16LittleEndian

    fun readUInt16LittleEndian(data: ByteArray, index: Int): Int{ //Doc so 16 bit khong dau, byte thap truoc
        val low = data[index].toInt() and 0xFF //Byte thap, bo dau cua kieu Byte
        val high = data[index + 1].toInt() and 0xFF //Byte cao, bo dau vi so khong am
        return (high shl 8) or low //Ghep 2 byte thanh so 0..65535
    } //Het ham readUInt16LittleEndian

    fun readUInt32LittleEndian(data: ByteArray, index: Int): Long{ //Doc so 32 bit khong dau, byte thap truoc
        val low = readUInt16LittleEndian(data, index).toLong() //16 bit thap
        val high = readUInt16LittleEndian(data, index + 2).toLong() //16 bit cao, doi sang Long truoc khi dich de khong bi am
        return (high shl 16) or low //Ghep thanh so 0..4294967295
    } //Het ham readUInt32LittleEndian

    fun counterDifference(previous: Int, current: Int): Int{ //Tinh buoc nhay bo dem, xu ly quay vong 65535 ve 0
        return (current - previous + COUNTER_MODULO)%COUNTER_MODULO //Cong 65536 de khong bi so am roi lay du
    } //Het ham counterDifference
} //Het object SensorAdvertisementParser
