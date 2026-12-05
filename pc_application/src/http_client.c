#include <stdio.h> //Ham snprintf
#include <stdlib.h> //Ham malloc, realloc, free
#include <string.h> //Ham memset, strlen
#include <wchar.h> //Ham wcslen
#include <windows.h> //Ham MultiByteToWideChar, WideCharToMultiByte
#include <winhttp.h> //Thu vien HTTP cua Windows, ho tro HTTPS san
#include "http_client.h" //Khai bao cac ham cua module nay

#define USER_AGENT L"TemperatureHumidityMonitor/1.0" //Ten ung dung gui trong header User-Agent, khong kem thong tin ca nhan
#define URL_PART_LENGTH 1024 //Do dai toi da ten may chu va duong dan
#define READ_CHUNK_SIZE 8192 //Doc than phan hoi moi lan toi da 8 KB
#define STATUS_TEXT_LENGTH 16 //Du cho ma trang thai dang chuoi
#define HTTP_REQUEST_TIMEOUT 408 //Ma trang thai server het thoi gian cho
#define HTTP_TOO_MANY_REQUESTS 429 //Ma trang thai gui qua nhieu
#define HTTP_SERVER_ERROR_FIRST 500 //Ma 5xx dau tien
#define HTTP_SERVER_ERROR_LAST 599 //Ma 5xx cuoi cung

static wchar_t *to_wide(const char *text){ //Doi chuoi UTF-8 sang UTF-16 cap phat bang malloc, NULL khi loi
  int count = MultiByteToWideChar(CP_UTF8, 0, text, -1, NULL, 0); //So ky tu can, tinh ca '\0'
  wchar_t *wide; //Ket qua

  if (count<=0){ //Chuoi sai UTF-8
    return NULL; //Loi
  } //Het kiem tra do dai
  wide = (wchar_t *)malloc((size_t)count*sizeof(wchar_t)); //Cap phat
  if (wide==NULL){ //Het bo nho
    return NULL; //Loi
  } //Het kiem tra malloc
  if (MultiByteToWideChar(CP_UTF8, 0, text, -1, wide, count)==0){ //Doi ma loi
    free(wide); //Giai phong
    return NULL; //Loi
  } //Het kiem tra doi ma
  return wide; //Chuoi UTF-16
} //Het ham to_wide

static void describe_error(DWORD error_code, const char *step, http_response_t *response){ //Ghi mo ta loi WinHTTP de hien log
  const char *text; //Mo ta ngan

  switch (error_code){ //Cac loi hay gap khi mat mang
    case ERROR_WINHTTP_TIMEOUT: //Qua 10 s khong phan hoi
      text = "timeout"; //Mo ta
      break; //Het timeout
    case ERROR_WINHTTP_NAME_NOT_RESOLVED: //DNS khong tra loi
      text = "server name not resolved (no internet?)"; //Mo ta
      break; //Het DNS
    case ERROR_WINHTTP_CANNOT_CONNECT: //Khong ket noi duoc
      text = "cannot connect"; //Mo ta
      break; //Het ket noi
    case ERROR_WINHTTP_CONNECTION_ERROR: //Ket noi bi ngat giua chung
      text = "connection reset"; //Mo ta
      break; //Het ngat
    case ERROR_WINHTTP_SECURE_FAILURE: //Chung chi TLS sai
      text = "TLS certificate error"; //Mo ta
      break; //Het TLS
    case ERROR_WINHTTP_INVALID_URL: //URL sai
    case ERROR_WINHTTP_UNRECOGNIZED_SCHEME: //Khong phai http hoac https
      text = "invalid URL"; //Mo ta
      break; //Het URL
    default: //Loi khac
      text = "WinHTTP error"; //Mo ta chung
      break; //Het mac dinh
  } //Het switch ma loi
  snprintf(response->error_text, sizeof(response->error_text), "%s: %s (code %lu)", step, text, (unsigned long)error_code); //Vi du "Send request: timeout (code 12002)"
} //Het ham describe_error

static bool read_body(HINTERNET request, http_response_t *response){ //Doc toan bo than phan hoi vao response->body
  DWORD available = 0; //So byte san sang
  DWORD read_count = 0; //So byte doc duoc
  size_t capacity = 0; //Kich thuoc bo dem
  char *grown; //Bo dem sau khi tang

  for (;;){ //Doc den khi het
    if (WinHttpQueryDataAvailable(request, &available)==FALSE){ //Loi khi cho du lieu
      describe_error(GetLastError(), "Read response", response); //Ghi loi
      return false; //That bai
    } //Het kiem tra QueryDataAvailable
    if (available==0){ //Het du lieu
      break; //Xong
    } //Het kiem tra het
    if (available>READ_CHUNK_SIZE){ //Moi lan doc toi da 8 KB
      available = READ_CHUNK_SIZE; //Gioi han
    } //Het gioi han
    if (response->body_length + available + 1>HTTP_MAXIMUM_BODY_LENGTH){ //Qua lon
      snprintf(response->error_text, sizeof(response->error_text), "Read response: body larger than %d bytes", HTTP_MAXIMUM_BODY_LENGTH); //Ghi loi
      return false; //That bai
    } //Het kiem tra kich thuoc
    if (response->body_length + available + 1>capacity){ //Can tang bo dem
      capacity = (response->body_length + available + 1)*2; //Tang gap doi
      grown = (char *)realloc(response->body, capacity); //Tang
      if (grown==NULL){ //Het bo nho, bo dem cu van con, http_response_free se giai phong
        snprintf(response->error_text, sizeof(response->error_text), "Read response: out of memory"); //Ghi loi
        return false; //That bai
      } //Het kiem tra realloc
      response->body = grown; //Bo dem moi
    } //Het kiem tra tang
    if (WinHttpReadData(request, response->body + response->body_length, available, &read_count)==FALSE){ //Doc loi
      describe_error(GetLastError(), "Read response", response); //Ghi loi
      return false; //That bai
    } //Het kiem tra ReadData
    response->body_length += read_count; //Cong so byte
    response->body[response->body_length] = '\0'; //Luon ket thuc chuoi
    if (read_count==0){ //Ket noi dong
      break; //Xong
    } //Het kiem tra
  } //Het vong lap doc
  if (response->body==NULL){ //Khong co than
    response->body = (char *)malloc(1); //Chuoi rong de nguoi goi khong phai kiem tra NULL
    if (response->body!=NULL){ //Cap phat duoc
      response->body[0] = '\0'; //Chuoi rong
    } //Het kiem tra malloc
  } //Het kiem tra than rong
  return true; //Thanh cong
} //Het ham read_body

static void read_content_range(HINTERNET request, http_response_t *response){ //Doc header Content-Range neu co
  wchar_t value[HTTP_CONTENT_RANGE_LENGTH]; //Gia tri UTF-16
  DWORD size = sizeof(value); //Kich thuoc bo dem tinh bang byte

  response->content_range[0] = '\0'; //Mac dinh khong co
  if (WinHttpQueryHeaders(request, WINHTTP_QUERY_CUSTOM, L"Content-Range", value, &size, WINHTTP_NO_HEADER_INDEX)==FALSE){ //Khong co header hoac qua dai
    return; //Giu chuoi rong
  } //Het kiem tra header
  if (WideCharToMultiByte(CP_UTF8, 0, value, -1, response->content_range, (int)sizeof(response->content_range), NULL, NULL)==0){ //Doi ma loi
    response->content_range[0] = '\0'; //Giu chuoi rong
  } //Het kiem tra doi ma
} //Het ham read_content_range

static bool send_and_receive(HINTERNET request, const char *headers, const char *body, http_response_t *response){ //Gan header, gui than, doc ma trang thai, header va than
  wchar_t *wide_headers = NULL; //Header dang UTF-16
  DWORD status_code = 0; //Ma trang thai
  DWORD size = sizeof(status_code); //Kich thuoc bien nhan
  DWORD body_length = 0; //Do dai than gui di
  DWORD headers_length = 0; //So ky tu UTF-16 cua header, 0 khi khong co
  BOOL sent; //Ket qua WinHttpSendRequest

  if ((headers!=NULL) && (headers[0]!='\0')){ //Co header rieng
    wide_headers = to_wide(headers); //Doi ma
    if (wide_headers==NULL){ //Loi
      snprintf(response->error_text, sizeof(response->error_text), "Invalid request headers"); //Ghi loi
      return false; //That bai
    } //Het kiem tra doi ma
    headers_length = (DWORD)wcslen(wide_headers); //Do dai header, khong tinh ky tu ket thuc
  } //Het kiem tra header
  if (body!=NULL){ //Co than
    body_length = (DWORD)strlen(body); //Gui dung so byte UTF-8
  } //Het kiem tra than
  sent = WinHttpSendRequest(request, (wide_headers==NULL) ? WINHTTP_NO_ADDITIONAL_HEADERS : wide_headers, headers_length, (body==NULL) ? WINHTTP_NO_REQUEST_DATA : (LPVOID)body, body_length, body_length, 0); //Gui header va than trong 1 lan
  free(wide_headers); //Header da duoc WinHTTP chep
  if (sent==FALSE){ //Gui loi, vi du mat mang
    describe_error(GetLastError(), "Send request", response); //Ghi loi
    return false; //That bai
  } //Het kiem tra gui
  if (WinHttpReceiveResponse(request, NULL)==FALSE){ //Cho phan hoi loi, vi du timeout
    describe_error(GetLastError(), "Receive response", response); //Ghi loi
    return false; //That bai
  } //Het kiem tra nhan
  if (WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status_code, &size, WINHTTP_NO_HEADER_INDEX)==FALSE){ //Doc ma trang thai
    describe_error(GetLastError(), "Read status", response); //Ghi loi
    return false; //That bai
  } //Het kiem tra ma trang thai
  read_content_range(request, response); //Header dem ban ghi
  if (read_body(request, response)==false){ //Doc than loi
    return false; //That bai, error_text da co
  } //Het kiem tra doc than
  response->status_code = (int)status_code; //Chi gan khi doc du, de status 0 nghia la loi truyen
  return true; //Thanh cong
} //Het ham send_and_receive

bool http_request(const char *method, const char *url, const char *headers, const char *body, http_response_t *response){ //Gui 1 yeu cau HTTP dong bo
  URL_COMPONENTS components; //Cac phan cua URL
  wchar_t host[URL_PART_LENGTH]; //Ten may chu
  wchar_t path[URL_PART_LENGTH]; //Duong dan kem query string
  wchar_t *wide_url; //URL dang UTF-16
  wchar_t *wide_method; //Phuong thuc dang UTF-16
  HINTERNET session = NULL; //Phien WinHTTP
  HINTERNET connection = NULL; //Ket noi den may chu
  HINTERNET request = NULL; //Yeu cau
  bool success = false; //Ket qua

  memset(response, 0, sizeof(*response)); //status 0, body NULL, chuoi rong
  wide_url = to_wide(url); //Doi ma URL
  wide_method = to_wide(method); //Doi ma phuong thuc
  if ((wide_url==NULL) || (wide_method==NULL)){ //Loi doi ma hoac het bo nho
    snprintf(response->error_text, sizeof(response->error_text), "Invalid URL or method"); //Ghi loi
    free(wide_url); //Giai phong
    free(wide_method); //Giai phong
    return false; //That bai
  } //Het kiem tra doi ma
  memset(&components, 0, sizeof(components)); //Xoa cau truc
  components.dwStructSize = sizeof(components); //Windows bat buoc dien kich thuoc
  components.lpszHostName = host; //Bo dem ten may chu
  components.dwHostNameLength = URL_PART_LENGTH; //Kich thuoc bo dem, tinh bang ky tu
  components.lpszUrlPath = path; //Bo dem duong dan
  components.dwUrlPathLength = URL_PART_LENGTH; //Kich thuoc bo dem
  components.dwExtraInfoLength = 0; //Query string nam chung trong lpszUrlPath
  if (WinHttpCrackUrl(wide_url, 0, 0, &components)==FALSE){ //Tach URL loi
    describe_error(GetLastError(), "Parse URL", response); //Ghi loi
  } else { //Tach duoc
    session = WinHttpOpen(USER_AGENT, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0); //Dung proxy he thong neu co
    if (session==NULL){ //Mo phien loi
      describe_error(GetLastError(), "Open session", response); //Ghi loi
    } else if (WinHttpSetTimeouts(session, HTTP_TIMEOUT_MILLISECONDS, HTTP_TIMEOUT_MILLISECONDS, HTTP_TIMEOUT_MILLISECONDS, HTTP_TIMEOUT_MILLISECONDS)==FALSE){ //Phan giai ten, ket noi, gui, nhan
      describe_error(GetLastError(), "Set timeouts", response); //Ghi loi
    } else { //Phien san sang
      connection = WinHttpConnect(session, host, components.nPort, 0); //Cong 443 voi https
      if (connection==NULL){ //Loi
        describe_error(GetLastError(), "Connect", response); //Ghi loi
      } else { //Ket noi duoc
        request = WinHttpOpenRequest(connection, wide_method, path, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, (components.nScheme==INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0); //WINHTTP_FLAG_SECURE bat TLS va kiem tra chung chi
        if (request==NULL){ //Loi
          describe_error(GetLastError(), "Open request", response); //Ghi loi
        } else { //Yeu cau san sang
          success = send_and_receive(request, headers, body, response); //Gui va doc phan hoi
        } //Het kiem tra mo yeu cau
      } //Het kiem tra ket noi
    } //Het kiem tra phien
  } //Het kiem tra tach URL
  if (request!=NULL){ //Dong theo thu tu nguoc
    WinHttpCloseHandle(request); //Dong yeu cau
  } //Het dong yeu cau
  if (connection!=NULL){ //Da ket noi
    WinHttpCloseHandle(connection); //Dong ket noi
  } //Het dong ket noi
  if (session!=NULL){ //Da mo phien
    WinHttpCloseHandle(session); //Dong phien
  } //Het dong phien
  free(wide_url); //Giai phong
  free(wide_method); //Giai phong
  if (success==false){ //Loi truyen
    response->status_code = 0; //Bao khong co phan hoi
  } //Het kiem tra
  return success; //Tra ket qua
} //Het ham http_request

void http_response_free(http_response_t *response){ //Giai phong than phan hoi
  free(response->body); //free(NULL) khong lam gi
  response->body = NULL; //Danh dau da giai phong
  response->body_length = 0; //Khong con than
} //Het ham http_response_free

bool http_is_transport_error(const http_response_t *response){ //Loi tam thoi, nen thu lai
  if (response->status_code==0){ //Mat mang, timeout, DNS
    return true; //Thu lai
  } //Het kiem tra loi truyen
  if ((response->status_code==HTTP_REQUEST_TIMEOUT) || (response->status_code==HTTP_TOO_MANY_REQUESTS)){ //Server qua tai hoac het gio
    return true; //Thu lai
  } //Het kiem tra 408, 429
  return (response->status_code>=HTTP_SERVER_ERROR_FIRST) && (response->status_code<=HTTP_SERVER_ERROR_LAST); //Loi server 5xx
} //Het ham http_is_transport_error

bool http_url_encode(const char *text, char *buffer, size_t size){ //Ma hoa phan tram theo RFC 3986
  static const char HEX_DIGITS[] = "0123456789ABCDEF"; //Chu so hex
  size_t length = 0; //So ky tu da ghi
  unsigned char character; //Byte dang xet

  if (size==0){ //Khong co bo dem
    return false; //That bai
  } //Het kiem tra
  while (*text!='\0'){ //Duyet tung byte UTF-8
    character = (unsigned char)*text; //Byte dang xet
    if (((character>='A') && (character<='Z')) || ((character>='a') && (character<='z')) || ((character>='0') && (character<='9')) || (character=='-') || (character=='_') || (character=='.') || (character=='~')){ //Ky tu khong can ma hoa
      if (length + 1>=size){ //Het cho
        buffer[length] = '\0'; //Ket thuc chuoi
        return false; //Bo dem nho
      } //Het kiem tra cho
      buffer[length] = (char)character; //Giu nguyen
      length++; //Them 1 ky tu
    } else { //Ky tu dac biet, ke ca '+' cua mui gio va dau cach trong ten cam bien
      if (length + 3>=size){ //Can 3 ky tu %XX
        buffer[length] = '\0'; //Ket thuc chuoi
        return false; //Bo dem nho
      } //Het kiem tra cho
      buffer[length] = '%'; //Dau phan tram
      buffer[length + 1] = HEX_DIGITS[character>>4]; //Chu so hex cao
      buffer[length + 2] = HEX_DIGITS[character & 0x0F]; //Chu so hex thap
      length += 3; //Them 3 ky tu
    } //Het kiem tra ky tu
    text++; //Sang byte sau
  } //Het vong lap
  buffer[length] = '\0'; //Ket thuc chuoi
  return true; //Thanh cong
} //Het ham http_url_encode
