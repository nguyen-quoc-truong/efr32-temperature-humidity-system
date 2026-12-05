#ifndef HTTP_CLIENT_H //Chong include file nay 2 lan
#define HTTP_CLIENT_H //Danh dau da include

#include <stdbool.h> //Kieu bool
#include <stddef.h> //Kieu size_t

#define HTTP_TIMEOUT_MILLISECONDS 10000 //Timeout phan giai ten, ket noi, gui, nhan, moi buoc khoang 10 s
#define HTTP_CONTENT_RANGE_LENGTH 64 //Du cho "0-99/1234567"
#define HTTP_ERROR_TEXT_LENGTH 256 //Do dai toi da mo ta loi truyen
#define HTTP_MAXIMUM_BODY_LENGTH (4*1024*1024) //Than phan hoi lon hon 4 MB coi nhu loi

typedef struct{ //Ket qua 1 yeu cau HTTP
  int status_code; //Ma trang thai HTTP, 0 khi khong co phan hoi (mat mang, timeout, sai ten mien)
  char *body; //Than phan hoi ket thuc bang '\0', cap phat bang malloc, NULL neu khong co, phai goi http_response_free
  size_t body_length; //So byte cua than phan hoi
  char content_range[HTTP_CONTENT_RANGE_LENGTH]; //Header Content-Range, chuoi rong neu khong co
  char error_text[HTTP_ERROR_TEXT_LENGTH]; //Mo ta loi khi status_code bang 0
} http_response_t; //Phan hoi da doc

bool http_request(const char *method, const char *url, const char *headers, const char *body, http_response_t *response); //Gui yeu cau dong bo, headers la cac dong "Ten: gia tri" ngan bang \r\n, body NULL la khong co than; true neu nhan duoc phan hoi (moi ma trang thai), false khi loi truyen
void http_response_free(http_response_t *response); //Giai phong than phan hoi
bool http_is_transport_error(const http_response_t *response); //true neu loi truyen hoac 5xx, 408, 429: nen thu lai sau
bool http_url_encode(const char *text, char *buffer, size_t size); //Ma hoa phan tram cho gia tri trong query string, giu A-Z a-z 0-9 - _ . ~, false neu bo dem nho

#endif //Het HTTP_CLIENT_H
