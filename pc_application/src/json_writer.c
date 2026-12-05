#include <math.h> //Ham isfinite
#include <stdio.h> //Ham snprintf
#include <stdlib.h> //Ham malloc, realloc, free, strtod
#include <string.h> //Ham strlen, memcpy, strcmp
#include "json_writer.h" //Khai bao cac ham cua module nay

#define NUMBER_TEXT_LENGTH 64 //Du cho 1 so dang %.6g hoac %lld
#define KEY_MAXIMUM_LENGTH 128 //Ten khoa dai nhat can so sanh, khoa dai hon coi nhu khong khop
#define HEX_DIGIT_COUNT 4 //So chu so hex sau \u

static bool ensure_capacity(json_writer_t *writer, size_t extra){ //Bao dam con cho cho extra ky tu va '\0'
  size_t needed = writer->length + extra + 1; //Kich thuoc can co
  size_t capacity = writer->capacity; //Kich thuoc moi
  char *grown; //Bo dem sau khi tang

  if (writer->failed){ //Da loi truoc do
    return false; //Khong ghep nua
  } //Het kiem tra loi
  if (needed<=writer->capacity){ //Con du cho
    return true; //Khong can tang
  } //Het kiem tra du cho
  while (capacity<needed){ //Gap doi den khi du
    capacity *= 2; //Tang gap doi de so lan realloc it
  } //Het vong lap tang
  if (capacity>JSON_WRITER_MAXIMUM_CAPACITY){ //Qua gioi han
    writer->failed = true; //Danh dau loi
    return false; //Khong ghep
  } //Het kiem tra gioi han
  grown = (char *)realloc(writer->buffer, capacity); //Tang bo dem, giu noi dung cu
  if (grown==NULL){ //Het bo nho, bo dem cu van con
    writer->failed = true; //Danh dau loi
    return false; //Khong ghep
  } //Het kiem tra realloc
  writer->buffer = grown; //Bo dem moi
  writer->capacity = capacity; //Kich thuoc moi
  return true; //Du cho
} //Het ham ensure_capacity

static void append_bytes(json_writer_t *writer, const char *bytes, size_t count){ //Ghep count byte vao cuoi
  if (ensure_capacity(writer, count)==false){ //Khong du cho
    return; //Bo qua, writer->failed da bat
  } //Het kiem tra cho
  memcpy(writer->buffer + writer->length, bytes, count); //Chep
  writer->length += count; //Tang do dai
  writer->buffer[writer->length] = '\0'; //Giu chuoi luon ket thuc dung
} //Het ham append_bytes

bool json_writer_initialize(json_writer_t *writer){ //Cap phat bo dem ban dau
  writer->buffer = (char *)malloc(JSON_WRITER_INITIAL_CAPACITY); //Bo dem 1 KB
  writer->length = 0; //Chuoi rong
  writer->capacity = JSON_WRITER_INITIAL_CAPACITY; //Kich thuoc
  writer->failed = writer->buffer==NULL; //Het bo nho thi danh dau loi ngay
  if (writer->buffer==NULL){ //malloc loi
    writer->capacity = 0; //Khong co bo dem
    return false; //That bai
  } //Het kiem tra malloc
  writer->buffer[0] = '\0'; //Chuoi rong
  return true; //Thanh cong
} //Het ham json_writer_initialize

void json_writer_free(json_writer_t *writer){ //Giai phong bo dem
  free(writer->buffer); //free(NULL) khong lam gi
  writer->buffer = NULL; //Danh dau da giai phong
  writer->length = 0; //Rong
  writer->capacity = 0; //Khong co bo dem
} //Het ham json_writer_free

void json_writer_append_raw(json_writer_t *writer, const char *text){ //Ghep nguyen van
  append_bytes(writer, text, strlen(text)); //Khong escape
} //Het ham json_writer_append_raw

void json_writer_append_string(json_writer_t *writer, const char *text){ //Ghep chuoi co escape
  char escape[8]; //Chuoi escape cua 1 ky tu, vi du \u001f
  const unsigned char *cursor = (const unsigned char *)text; //Duyet tung byte, unsigned de so sanh voi 0x20
  const unsigned char *plain_start = cursor; //Dau doan ky tu khong can escape

  append_bytes(writer, "\"", 1); //Ngoac kep mo
  while (*cursor!='\0'){ //Duyet het chuoi
    if ((*cursor=='"') || (*cursor=='\\') || (*cursor<0x20)){ //Ky tu bat buoc escape theo RFC 8259
      append_bytes(writer, (const char *)plain_start, (size_t)(cursor - plain_start)); //Ghep doan truoc do nguyen van
      switch (*cursor){ //Chon dang escape ngan neu co
        case '"': //Ngoac kep
          snprintf(escape, sizeof(escape), "\\\""); //Thanh \"
          break; //Het ngoac kep
        case '\\': //Gach cheo nguoc
          snprintf(escape, sizeof(escape), "\\\\"); //Thanh \\.
          break; //Het gach cheo
        case '\n': //Xuong dong
          snprintf(escape, sizeof(escape), "\\n"); //Thanh \n
          break; //Het xuong dong
        case '\r': //Ve dau dong
          snprintf(escape, sizeof(escape), "\\r"); //Thanh \r
          break; //Het ve dau dong
        case '\t': //Tab
          snprintf(escape, sizeof(escape), "\\t"); //Thanh \t
          break; //Het tab
        default: //Ky tu dieu khien khac
          snprintf(escape, sizeof(escape), "\\u%04x", (unsigned int)*cursor); //Dang \u00XX
          break; //Het ky tu dieu khien
      } //Het switch ky tu
      append_bytes(writer, escape, strlen(escape)); //Ghep chuoi escape
      plain_start = cursor + 1; //Doan moi bat dau sau ky tu nay
    } //Het kiem tra ky tu can escape
    cursor++; //Sang byte sau, byte UTF-8 >= 0x80 giu nguyen
  } //Het vong lap ky tu
  append_bytes(writer, (const char *)plain_start, (size_t)(cursor - plain_start)); //Doan cuoi
  append_bytes(writer, "\"", 1); //Ngoac kep dong
} //Het ham json_writer_append_string

void json_writer_append_number(json_writer_t *writer, double value){ //Ghep so thuc
  char text[NUMBER_TEXT_LENGTH]; //Chuoi so

  if (isfinite(value)==0){ //NaN hoac vo cung khong co trong JSON
    json_writer_append_raw(writer, "null"); //Ghi null
    return; //Xong
  } //Het kiem tra so huu han
  snprintf(text, sizeof(text), "%.6g", value); //25.3 thanh "25.3", locale C nen dau cham thap phan
  json_writer_append_raw(writer, text); //Ghep
} //Het ham json_writer_append_number

void json_writer_append_integer(json_writer_t *writer, long long value){ //Ghep so nguyen
  char text[NUMBER_TEXT_LENGTH]; //Chuoi so

  snprintf(text, sizeof(text), "%lld", value); //Dang thap phan
  json_writer_append_raw(writer, text); //Ghep
} //Het ham json_writer_append_integer

void json_writer_append_key(json_writer_t *writer, const char *key){ //Ghep "key":
  json_writer_append_string(writer, key); //Ten khoa cung escape
  json_writer_append_raw(writer, ":"); //Dau hai cham
} //Het ham json_writer_append_key

bool json_writer_succeeded(const json_writer_t *writer){ //Kiem tra moi lan ghep deu thanh cong
  return (writer->failed==false) && (writer->buffer!=NULL); //Co bo dem va khong loi
} //Het ham json_writer_succeeded

static const char *skip_whitespace(const char *cursor, const char *end){ //Bo dau cach, tab, xuong dong
  while ((cursor<end) && ((*cursor==' ') || (*cursor=='\t') || (*cursor=='\r') || (*cursor=='\n'))){ //Ky tu trang theo JSON
    cursor++; //Sang ky tu sau
  } //Het vong lap
  return cursor; //Ky tu khac trang dau tien hoac end
} //Het ham skip_whitespace

static int hex_value(char character){ //Gia tri 1 chu so hex, -1 neu khong phai
  if ((character>='0') && (character<='9')){ //Chu so
    return character - '0'; //0 den 9
  } //Het kiem tra chu so
  if ((character>='a') && (character<='f')){ //Chu thuong
    return character - 'a' + 10; //10 den 15
  } //Het kiem tra chu thuong
  if ((character>='A') && (character<='F')){ //Chu hoa
    return character - 'A' + 10; //10 den 15
  } //Het kiem tra chu hoa
  return -1; //Khong phai hex
} //Het ham hex_value

static bool output_byte(char *buffer, size_t size, size_t *length, char byte){ //Ghi 1 byte vao bo dem ket qua, buffer NULL thi chi dem
  if (buffer==NULL){ //Chi bo qua chuoi
    return true; //Khong ghi
  } //Het kiem tra bo dem
  if (*length + 1>=size){ //Khong con cho cho byte nay va '\0'
    return false; //Bo dem nho
  } //Het kiem tra cho
  buffer[*length] = byte; //Ghi
  (*length)++; //Tang do dai
  return true; //Thanh cong
} //Het ham output_byte

static bool output_code_point(char *buffer, size_t size, size_t *length, unsigned int code_point){ //Ma hoa 1 ky tu Unicode trong BMP thanh UTF-8
  bool success = true; //Ket qua

  if (code_point<0x80){ //ASCII 1 byte
    success = output_byte(buffer, size, length, (char)code_point); //Ghi thang
  } else if (code_point<0x800){ //2 byte
    success = (output_byte(buffer, size, length, (char)(0xC0 | (code_point>>6)))) && (output_byte(buffer, size, length, (char)(0x80 | (code_point & 0x3F)))); //110xxxxx 10xxxxxx
  } else if ((code_point>=0xD800) && (code_point<=0xDFFF)){ //Nua cap surrogate, khong ghep, thay bang dau hoi
    success = output_byte(buffer, size, length, '?'); //Ky tu thay the
  } else { //3 byte
    success = (output_byte(buffer, size, length, (char)(0xE0 | (code_point>>12)))) && (output_byte(buffer, size, length, (char)(0x80 | ((code_point>>6) & 0x3F)))) && (output_byte(buffer, size, length, (char)(0x80 | (code_point & 0x3F)))); //1110xxxx 10xxxxxx 10xxxxxx
  } //Het chon so byte
  return success; //Tra ket qua
} //Het ham output_code_point

static const char *parse_string(const char *cursor, const char *end, char *buffer, size_t size, bool *fits){ //Doc chuoi bat dau bang '"', giai escape vao buffer (NULL thi chi bo qua), tra vi tri sau '"' dong hoac NULL khi sai
  size_t length = 0; //So byte da ghi
  unsigned int code_point; //Ma ky tu cua \uXXXX
  int digit; //Gia tri 1 chu so hex
  int index; //Chi so chu so hex
  char escaped; //Ky tu sau '\'

  *fits = true; //Mac dinh vua bo dem
  if ((cursor>=end) || (*cursor!='"')){ //Khong phai chuoi
    return NULL; //Sai cu phap
  } //Het kiem tra ngoac kep mo
  cursor++; //Qua ngoac kep mo
  while ((cursor<end) && (*cursor!='"')){ //Den ngoac kep dong
    if (*cursor!='\\'){ //Ky tu thuong
      if (output_byte(buffer, size, &length, *cursor)==false){ //Bo dem day
        *fits = false; //Danh dau bi cat
      } //Het kiem tra ghi
      cursor++; //Sang ky tu sau
      continue; //Xet tiep
    } //Het truong hop ky tu thuong
    cursor++; //Qua dau '\'
    if (cursor>=end){ //Chuoi bi cat giua escape
      return NULL; //Sai cu phap
    } //Het kiem tra het chuoi
    escaped = *cursor; //Ky tu escape
    cursor++; //Qua ky tu escape
    code_point = 0; //Chua co ma
    switch (escaped){ //Chon theo loai escape
      case 'n': //Xuong dong
        code_point = '\n'; //Ma ky tu
        break; //Het n
      case 'r': //Ve dau dong
        code_point = '\r'; //Ma ky tu
        break; //Het r
      case 't': //Tab
        code_point = '\t'; //Ma ky tu
        break; //Het t
      case 'b': //Xoa lui
        code_point = '\b'; //Ma ky tu
        break; //Het b
      case 'f': //Sang trang
        code_point = '\f'; //Ma ky tu
        break; //Het f
      case 'u': //\uXXXX
        if (end - cursor<HEX_DIGIT_COUNT){ //Khong du 4 chu so
          return NULL; //Sai cu phap
        } //Het kiem tra do dai
        for (index = 0; index<HEX_DIGIT_COUNT; index++){ //Doc 4 chu so hex
          digit = hex_value(cursor[index]); //Gia tri chu so
          if (digit<0){ //Khong phai hex
            return NULL; //Sai cu phap
          } //Het kiem tra hex
          code_point = code_point*16 + (unsigned int)digit; //Ghep vao ma
        } //Het vong lap chu so
        cursor += HEX_DIGIT_COUNT; //Qua 4 chu so
        break; //Het u
      default: //\" \\ \/ va ky tu khac giu nguyen
        code_point = (unsigned char)escaped; //Chinh ky tu do
        break; //Het mac dinh
    } //Het switch escape
    if (output_code_point(buffer, size, &length, code_point)==false){ //Bo dem day
      *fits = false; //Danh dau bi cat
    } //Het kiem tra ghi
  } //Het vong lap chuoi
  if (cursor>=end){ //Khong co ngoac kep dong
    return NULL; //Sai cu phap
  } //Het kiem tra ngoac dong
  if ((buffer!=NULL) && (size>0)){ //Co bo dem
    buffer[length] = '\0'; //Ket thuc chuoi, output_byte luon chua 1 cho cho '\0'
  } //Het kiem tra bo dem
  return cursor + 1; //Vi tri sau ngoac kep dong
} //Het ham parse_string

static const char *skip_value(const char *cursor, const char *end){ //Bo qua 1 gia tri bat ky, tra vi tri ngay sau gia tri hoac NULL khi sai
  bool fits; //Khong dung
  int depth = 0; //Do sau ngoac khi gia tri la object hoac mang

  if (cursor>=end){ //Het du lieu
    return NULL; //Sai cu phap
  } //Het kiem tra
  if (*cursor=='"'){ //Gia tri chuoi
    return parse_string(cursor, end, NULL, 0, &fits); //Bo qua chuoi
  } //Het kiem tra chuoi
  if ((*cursor=='{') || (*cursor=='[')){ //Object hoac mang long nhau
    while (cursor<end){ //Den ngoac dong tuong ung
      if (*cursor=='"'){ //Chuoi ben trong co the chua ngoac
        cursor = parse_string(cursor, end, NULL, 0, &fits); //Bo qua chuoi
        if (cursor==NULL){ //Chuoi sai
          return NULL; //Sai cu phap
        } //Het kiem tra chuoi
        continue; //Xet tiep
      } //Het kiem tra chuoi
      if ((*cursor=='{') || (*cursor=='[')){ //Mo ngoac
        depth++; //Sau them 1 muc
      } else if ((*cursor=='}') || (*cursor==']')){ //Dong ngoac
        depth--; //Ra 1 muc
        if (depth==0){ //Dong ngoac ngoai cung
          return cursor + 1; //Sau ngoac dong
        } //Het kiem tra muc ngoai
      } //Het kiem tra ngoac
      cursor++; //Sang ky tu sau
    } //Het vong lap
    return NULL; //Thieu ngoac dong
  } //Het kiem tra object, mang
  while ((cursor<end) && (*cursor!=',') && (*cursor!='}') && (*cursor!=']') && (*cursor!=' ') && (*cursor!='\r') && (*cursor!='\n') && (*cursor!='\t')){ //So, true, false, null
    cursor++; //Sang ky tu sau
  } //Het vong lap
  return cursor; //Ky tu sau gia tri
} //Het ham skip_value

static const char *find_value(const char *json, size_t length, const char *key){ //Tim gia tri cua khoa o cap 1 cua object, tra vi tri ky tu dau cua gia tri hoac NULL
  const char *end = json + length; //Cuoi object
  const char *cursor = skip_whitespace(json, end); //Ky tu dau
  char name[KEY_MAXIMUM_LENGTH]; //Ten khoa dang xet da giai escape
  bool fits; //Ten khoa vua bo dem

  if ((cursor>=end) || (*cursor!='{')){ //Khong phai object
    return NULL; //Khong tim thay
  } //Het kiem tra object
  cursor = skip_whitespace(cursor + 1, end); //Qua ngoac mo
  while ((cursor<end) && (*cursor!='}')){ //Duyet tung cap khoa: gia tri
    cursor = parse_string(cursor, end, name, sizeof(name), &fits); //Doc ten khoa
    if (cursor==NULL){ //Sai cu phap
      return NULL; //Khong tim thay
    } //Het kiem tra ten khoa
    cursor = skip_whitespace(cursor, end); //Bo khoang trang
    if ((cursor>=end) || (*cursor!=':')){ //Thieu dau hai cham
      return NULL; //Sai cu phap
    } //Het kiem tra hai cham
    cursor = skip_whitespace(cursor + 1, end); //Dau gia tri
    if ((fits) && (strcmp(name, key)==0)){ //Dung khoa can tim
      return cursor; //Vi tri gia tri
    } //Het so sanh khoa
    cursor = skip_value(cursor, end); //Bo qua gia tri cua khoa khac
    if (cursor==NULL){ //Gia tri sai
      return NULL; //Khong tim thay
    } //Het kiem tra gia tri
    cursor = skip_whitespace(cursor, end); //Bo khoang trang
    if ((cursor<end) && (*cursor==',')){ //Con cap tiep theo
      cursor = skip_whitespace(cursor + 1, end); //Qua dau phay
    } //Het kiem tra dau phay
  } //Het vong lap cap khoa
  return NULL; //Khong co khoa
} //Het ham find_value

bool json_get_string(const char *json, size_t length, const char *key, char *buffer, size_t size){ //Lay gia tri chuoi cua khoa
  const char *end = json + length; //Cuoi object
  const char *value = find_value(json, length, key); //Vi tri gia tri
  bool fits = false; //Gia tri vua bo dem

  if ((size==0) || (value==NULL) || (*value!='"')){ //Khong co khoa hoac gia tri khong phai chuoi
    return false; //That bai
  } //Het kiem tra gia tri
  if (parse_string(value, end, buffer, size, &fits)==NULL){ //Chuoi sai cu phap
    buffer[0] = '\0'; //Tra chuoi rong
    return false; //That bai
  } //Het kiem tra doc chuoi
  return fits; //false neu bi cat
} //Het ham json_get_string

bool json_get_number(const char *json, size_t length, const char *key, double *value){ //Lay gia tri so cua khoa
  const char *end = json + length; //Cuoi object
  const char *start = find_value(json, length, key); //Vi tri gia tri
  const char *stop; //Ky tu sau gia tri
  char text[NUMBER_TEXT_LENGTH]; //Ban sao so de strtod co '\0'
  char *parsed_end; //Vi tri strtod dung lai
  size_t text_length; //Do dai so

  if ((start==NULL) || ((*start!='-') && ((*start<'0') || (*start>'9')))){ //Khong co khoa, null, chuoi hoac true/false
    return false; //That bai
  } //Het kiem tra gia tri
  stop = skip_value(start, end); //Cuoi so
  if (stop==NULL){ //Sai cu phap
    return false; //That bai
  } //Het kiem tra cuoi so
  text_length = (size_t)(stop - start); //Do dai so
  if ((text_length==0) || (text_length>=sizeof(text))){ //So rong hoac qua dai
    return false; //That bai
  } //Het kiem tra do dai
  memcpy(text, start, text_length); //Chep so
  text[text_length] = '\0'; //Ket thuc chuoi
  *value = strtod(text, &parsed_end); //Doi sang so, locale C dung dau cham
  return *parsed_end=='\0'; //Phai doc het chuoi so
} //Het ham json_get_number

bool json_next_object(const char **cursor, const char **object_start, size_t *object_length){ //Lay object tiep theo trong mang
  const char *position = *cursor; //Vi tri dang xet
  const char *end = position + strlen(position); //Cuoi chuoi
  const char *after; //Vi tri sau object

  position = skip_whitespace(position, end); //Bo khoang trang
  while ((position<end) && ((*position=='[') || (*position==','))){ //Ngoac mo mang hoac dau phay giua 2 object
    position = skip_whitespace(position + 1, end); //Qua ky tu do
  } //Het vong lap
  if ((position>=end) || (*position!='{')){ //Het mang (gap ']') hoac sai cu phap
    *cursor = position; //Luu vi tri
    return false; //Khong con object
  } //Het kiem tra object
  after = skip_value(position, end); //Tim ngoac dong tuong ung
  if (after==NULL){ //Thieu ngoac dong
    *cursor = end; //Dung han
    return false; //Sai cu phap
  } //Het kiem tra ngoac dong
  *object_start = position; //Dau object
  *object_length = (size_t)(after - position); //Do dai ca 2 ngoac
  *cursor = after; //Lan sau bat dau tu day
  return true; //Co object
} //Het ham json_next_object
