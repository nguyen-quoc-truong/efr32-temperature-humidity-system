#ifndef JSON_WRITER_H //Chong include file nay 2 lan
#define JSON_WRITER_H //Danh dau da include

#include <stdbool.h> //Kieu bool
#include <stddef.h> //Kieu size_t

#define JSON_WRITER_INITIAL_CAPACITY 1024 //Kich thuoc bo dem ban dau, tu tang gap doi khi day
#define JSON_WRITER_MAXIMUM_CAPACITY (4*1024*1024) //Gioi han 4 MB, lo 100 ban ghi chi khoang 20 KB

typedef struct{ //Bo ghep chuoi JSON tu tang kich thuoc
  char *buffer; //Chuoi dang ghep, luon ket thuc bang '\0', cap phat bang malloc
  size_t length; //So ky tu da ghep, khong tinh '\0'
  size_t capacity; //Kich thuoc bo dem
  bool failed; //Het bo nho hoac vuot gioi han, cac lan ghep sau bi bo qua
} json_writer_t; //Trang thai bo ghep

bool json_writer_initialize(json_writer_t *writer); //Cap phat bo dem ban dau, false khi het bo nho
void json_writer_free(json_writer_t *writer); //Giai phong bo dem, goi nhieu lan khong sao
void json_writer_append_raw(json_writer_t *writer, const char *text); //Ghep nguyen van, dung cho dau ngoac, dau phay, ten khoa co dinh
void json_writer_append_string(json_writer_t *writer, const char *text); //Ghep chuoi co ngoac kep, escape ky tu " \ va ky tu dieu khien
void json_writer_append_number(json_writer_t *writer, double value); //Ghep so thuc dang %.6g, NaN va vo cung thanh null vi JSON khong ho tro
void json_writer_append_integer(json_writer_t *writer, long long value); //Ghep so nguyen
void json_writer_append_key(json_writer_t *writer, const char *key); //Ghep "key": (khong kem dau phay)
bool json_writer_succeeded(const json_writer_t *writer); //true neu moi lan ghep deu thanh cong

bool json_get_string(const char *json, size_t length, const char *key, char *buffer, size_t size); //Lay gia tri chuoi cua khoa o cap 1 cua object phang dai length ky tu, giai escape, false neu khong co, khong phai chuoi hoac bo dem nho
bool json_get_number(const char *json, size_t length, const char *key, double *value); //Lay gia tri so cua khoa o cap 1, false neu khong co hoac la null, chuoi
bool json_next_object(const char **cursor, const char **object_start, size_t *object_length); //Lay object tiep theo trong mang JSON ket thuc bang '\0', cursor tu tien, false khi het mang hoac sai cu phap

#endif //Het JSON_WRITER_H
