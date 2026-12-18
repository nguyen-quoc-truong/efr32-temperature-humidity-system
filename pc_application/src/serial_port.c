#include <stdio.h> //Ham snprintf
#include <stdlib.h> //Ham malloc, free, qsort, atoi
#include <string.h> //Ham memcpy, memset, strlen, strncmp, strcmp
#include <ctype.h> //Ham isalnum
#include "application_messages.h" //Ma thong diep WM_APP_SERIAL_LINE, WM_APP_SERIAL_DISCONNECTED
#include "protocol.h" //Bo ghep byte thanh dong
#include "serial_port.h" //Khai bao cac ham cua module nay

#define READ_CHUNK_SIZE 256 //So byte toi da moi lan ReadFile
#define READ_TIMEOUT_MILLISECONDS 200 //ReadFile tra ve sau 200 ms neu khong co byte, de kiem tra cong con song
#define WRITE_TIMEOUT_MILLISECONDS 1000 //Ghi qua 1 s chua xong thi bao loi
#define THREAD_STOP_TIMEOUT_MILLISECONDS 3000 //Thoi gian cho thread doc tu dung
#define DRIVER_BUFFER_SIZE 4096 //Kich thuoc bo dem nhan, gui cua driver
#define WRITE_BUFFER_SIZE 300 //Bo dem lenh gui, du cho lenh dai nhat kem "\r\n"
#define REGISTRY_NAME_MAXIMUM_LENGTH 256 //Do dai toi da ten gia tri trong registry

static HANDLE serial_port_handle = INVALID_HANDLE_VALUE; //Handle cong COM dang mo
static HANDLE read_thread_handle = NULL; //Handle thread doc
static HANDLE stop_event = NULL; //Event bao thread doc dung lai
static HANDLE read_event = NULL; //Event cua ReadFile overlapped
static HANDLE write_event = NULL; //Event cua WriteFile overlapped
static HWND notify_window = NULL; //Cua so nhan WM_APP_SERIAL_LINE
static volatile LONG stop_requested = 0; //Co dung, 1 la giao dien yeu cau dung
static WPARAM current_session = 0; //Tang moi lan mo cong, gui kem thong bao de bo thong bao cu

void serial_port_format_error(DWORD error_code, char *buffer, size_t size){ //Doi ma loi Win32 sang chuoi tieng Anh neu co
  char system_text[256]; //Noi dung Windows tra ve
  DWORD length; //So ky tu FormatMessage ghi

  length = FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, error_code, MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US), system_text, sizeof(system_text), NULL); //Uu tien tieng Anh cho dong bo giao dien
  if (length==0){ //May khong co goi tieng Anh
    length = FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, error_code, 0, system_text, sizeof(system_text), NULL); //Dung ngon ngu mac dinh cua Windows
  } //Het kiem tra goi ngon ngu
  while ((length>0) && ((system_text[length - 1]=='\r') || (system_text[length - 1]=='\n') || (system_text[length - 1]=='.') || (system_text[length - 1]==' '))){ //Bo xuong dong va dau cham cuoi
    length--; //Lui 1 ky tu
  } //Het vong lap cat duoi
  system_text[length] = '\0'; //Ket thuc chuoi, length=0 thi chuoi rong
  if (length==0){ //Khong lay duoc noi dung
    snprintf(buffer, size, "Windows error %lu", (unsigned long)error_code); //Chi hien ma loi
  } else { //Co noi dung
    snprintf(buffer, size, "%s (code %lu)", system_text, (unsigned long)error_code); //Noi dung kem ma loi
  } //Het kiem tra noi dung
} //Het ham serial_port_format_error

static void report_error(char *error_text, size_t error_size, const char *context, DWORD error_code){ //Ghep ngu canh va ma loi thanh 1 chuoi bao loi
  char system_text[300]; //Noi dung loi Windows

  if ((error_text==NULL) || (error_size==0)){ //Nguoi goi khong can chuoi loi
    return; //Khong lam gi
  } //Het kiem tra tham so
  serial_port_format_error(error_code, system_text, sizeof(system_text)); //Lay noi dung loi
  snprintf(error_text, error_size, "%s: %s", context, system_text); //Vi du "Cannot open COM5: Access is denied (code 5)"
} //Het ham report_error

static int port_number(const char *name){ //Lay so cua ten cong, vi du "COM12" thanh 12
  if (strncmp(name, "COM", 3)==0){ //Ten dang COMx
    return atoi(name + 3); //Doi phan so
  } //Het kiem tra tien to
  return 0; //Ten khac xep dau
} //Het ham port_number

static int compare_port_names(const void *first, const void *second){ //Ham so sanh cho qsort, COM2 dung truoc COM10
  const char *first_name = (const char *)first; //Ten cong thu nhat
  const char *second_name = (const char *)second; //Ten cong thu hai
  int first_number = port_number(first_name); //So cong thu nhat
  int second_number = port_number(second_name); //So cong thu hai

  if (first_number<second_number){ //Cong thu nhat so nho hon
    return -1; //Xep truoc
  } //Het kiem tra nho hon
  if (first_number>second_number){ //Cong thu nhat so lon hon
    return 1; //Xep sau
  } //Het kiem tra lon hon
  return strcmp(first_name, second_name); //Cung so thi so sanh chuoi
} //Het ham compare_port_names

int serial_port_list(char names[][SERIAL_PORT_NAME_MAXIMUM_LENGTH], int maximum_count){ //Liet ke cong COM tu registry
  HKEY key; //Khoa registry SERIALCOMM
  DWORD index = 0; //Chi so gia tri dang doc
  int count = 0; //So cong da lay
  char value_name[REGISTRY_NAME_MAXIMUM_LENGTH]; //Ten gia tri, vi du "\Device\Serial0"
  DWORD value_name_length; //Do dai ten gia tri
  BYTE data[SERIAL_PORT_NAME_MAXIMUM_LENGTH]; //Du lieu gia tri, vi du "COM5"
  DWORD data_length; //So byte du lieu
  DWORD type; //Kieu gia tri
  LONG result; //Ket qua ham registry

  if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, "HARDWARE\\DEVICEMAP\\SERIALCOMM", 0, KEY_READ, &key)!=ERROR_SUCCESS){ //Khoa khong ton tai khi may khong co cong COM nao
    return 0; //Khong co cong
  } //Het kiem tra mo khoa
  while (count<maximum_count){ //Con cho trong mang
    value_name_length = sizeof(value_name); //Kich thuoc bo dem ten, tinh bang ky tu
    data_length = sizeof(data) - 1; //Chua 1 byte cho '\0' vi registry khong dam bao ket thuc chuoi
    result = RegEnumValue(key, index, value_name, &value_name_length, NULL, &type, data, &data_length); //Doc gia tri thu index
    if (result==ERROR_NO_MORE_ITEMS){ //Het gia tri
      break; //Thoat vong lap
    } //Het kiem tra het gia tri
    index++; //Sang gia tri sau
    if ((result!=ERROR_SUCCESS) || (type!=REG_SZ) || (data_length==0)){ //Loi, sai kieu hoac ten qua dai
      continue; //Bo gia tri nay
    } //Het kiem tra gia tri hop le
    data[data_length] = '\0'; //Ket thuc chuoi
    snprintf(names[count], SERIAL_PORT_NAME_MAXIMUM_LENGTH, "%s", (const char *)data); //Chep ten cong
    count++; //Them 1 cong
  } //Het vong lap doc registry
  RegCloseKey(key); //Dong khoa
  qsort(names, (size_t)count, SERIAL_PORT_NAME_MAXIMUM_LENGTH, compare_port_names); //Sap xep theo so cong
  return count; //Tra so cong
} //Het ham serial_port_list

static bool is_valid_port_name(const char *name){ //Ten cong chi gom chu va so, chong chen duong dan la
  size_t length = strlen(name); //Do dai ten

  if ((length==0) || (length>=SERIAL_PORT_NAME_MAXIMUM_LENGTH)){ //Rong hoac qua dai
    return false; //Ten sai
  } //Het kiem tra do dai
  while (*name!='\0'){ //Duyet tung ky tu
    if (isalnum((unsigned char)*name)==0){ //Ky tu la
      return false; //Ten sai
    } //Het kiem tra ky tu
    name++; //Sang ky tu sau
  } //Het vong lap ten
  return true; //Ten hop le
} //Het ham is_valid_port_name

static void close_handle_if_valid(HANDLE *handle){ //Dong handle neu dang mo va gan lai NULL
  if ((*handle!=NULL) && (*handle!=INVALID_HANDLE_VALUE)){ //Handle dang mo
    CloseHandle(*handle); //Tra handle cho Windows
  } //Het kiem tra handle
  *handle = NULL; //Danh dau da dong
} //Het ham close_handle_if_valid

static void release_handles(void){ //Dong cong va cac event, dung khi mo loi va khi dong
  close_handle_if_valid(&serial_port_handle); //Dong cong COM
  serial_port_handle = INVALID_HANDLE_VALUE; //Gia tri chuan cho handle file chua mo
  close_handle_if_valid(&stop_event); //Dong event dung
  close_handle_if_valid(&read_event); //Dong event doc
  close_handle_if_valid(&write_event); //Dong event ghi
} //Het ham release_handles

static bool is_stop_requested(void){ //Doc co dung an toan giua 2 thread
  return InterlockedCompareExchange(&stop_requested, 0, 0)!=0; //Doc nguyen tu, khong sua gia tri
} //Het ham is_stop_requested

static void post_line(const char *line, WPARAM session){ //Cap phat ban sao dong va gui cho thread giao dien
  size_t length = strlen(line); //Do dai dong
  char *copy = (char *)malloc(length + 1); //Ban sao, thread giao dien se free

  if (copy==NULL){ //Het bo nho
    return; //Bo dong nay, khong crash
  } //Het kiem tra malloc
  memcpy(copy, line, length + 1); //Chep ca '\0'
  if (PostMessage(notify_window, WM_APP_SERIAL_LINE, session, (LPARAM)copy)==FALSE){ //Hang doi day hoac cua so da dong
    free(copy); //Khong ai nhan thi tu giai phong
  } //Het kiem tra PostMessage
} //Het ham post_line

static bool read_chunk(char *chunk, DWORD chunk_size, DWORD *bytes_read, DWORD *error_code){ //Doc 1 lan, tra ve false khi loi hoac bi yeu cau dung
  OVERLAPPED overlapped; //Trang thai ReadFile bat dong bo
  HANDLE wait_handles[2]; //Cho event dung hoac event doc xong
  DWORD wait_result; //Ket qua WaitForMultipleObjects

  *bytes_read = 0; //Chua doc duoc gi
  *error_code = ERROR_SUCCESS; //Chua co loi
  if (is_stop_requested()){ //Giao dien da yeu cau dung
    return false; //Thoat
  } //Het kiem tra co dung
  memset(&overlapped, 0, sizeof(overlapped)); //OVERLAPPED phai sach truoc moi lan doc
  overlapped.hEvent = read_event; //Windows bat event nay khi doc xong
  if (ReadFile(serial_port_handle, chunk, chunk_size, NULL, &overlapped)==FALSE){ //Chua xong ngay hoac loi
    *error_code = GetLastError(); //Lay ma loi ngay truoc khi bi ghi de
    if (*error_code!=ERROR_IO_PENDING){ //Loi that, vi du rut cap
      return false; //Bao loi
    } //Het kiem tra loi
    *error_code = ERROR_SUCCESS; //IO_PENDING khong phai loi
    wait_handles[0] = stop_event; //Uu tien event dung
    wait_handles[1] = read_event; //Event doc xong
    wait_result = WaitForMultipleObjects(2, wait_handles, FALSE, INFINITE); //Ngu cho den khi co byte, het timeout doc, hoac bi dung
    if (wait_result!=WAIT_OBJECT_0 + 1){ //Bi yeu cau dung hoac ham cho loi
      if (wait_result==WAIT_FAILED){ //Ham cho loi
        *error_code = GetLastError(); //Bao loi
      } //Het kiem tra WAIT_FAILED
      CancelIoEx(serial_port_handle, &overlapped); //Huy ReadFile dang cho, tra ve FALSE neu no vua xong thi cung khong sao
      GetOverlappedResult(serial_port_handle, &overlapped, bytes_read, TRUE); //Cho huy xong vi overlapped nam tren stack, ket qua khong can
      return false; //Thoat
    } //Het kiem tra ket qua cho
  } //Het xu ly ReadFile
  if (GetOverlappedResult(serial_port_handle, &overlapped, bytes_read, FALSE)==FALSE){ //Lay so byte, loi khi rut cap hoac bi huy
    *error_code = GetLastError(); //Bao loi, ERROR_OPERATION_ABORTED khi giao dien goi CancelIoEx
    return false; //Thoat
  } //Het kiem tra ket qua doc
  return true; //Doc xong, co the 0 byte khi het timeout
} //Het ham read_chunk

static DWORD WINAPI read_thread_procedure(LPVOID parameter){ //Thread doc cong COM, khong duoc dong vao control giao dien
  WPARAM session = (WPARAM)(UINT_PTR)parameter; //So phien cua lan ket noi nay
  char chunk[READ_CHUNK_SIZE]; //Byte vua doc
  DWORD bytes_read; //So byte vua doc
  DWORD error_code = ERROR_SUCCESS; //Ma loi lam thread dung
  DWORD index; //Chi so byte
  DWORD communication_errors; //Co loi cua ClearCommError
  COMSTAT communication_status; //Trang thai cong
  protocol_line_assembler_t assembler; //Bo ghep byte thanh dong

  protocol_line_assembler_reset(&assembler); //Bat dau tu dong rong
  while (read_chunk(chunk, sizeof(chunk), &bytes_read, &error_code)){ //Doc den khi loi hoac bi dung
    if (bytes_read==0){ //Het timeout ma khong co byte
      if (ClearCommError(serial_port_handle, &communication_errors, &communication_status)==FALSE){ //Mot so driver USB chi bao loi o day khi rut cap
        error_code = GetLastError(); //Ghi ma loi
        break; //Thoat vong lap doc
      } //Het kiem tra cong con song
      continue; //Doc tiep
    } //Het xu ly timeout
    for (index = 0; index<bytes_read; index++){ //Duyet tung byte
      if (protocol_line_assembler_add_character(&assembler, chunk[index])){ //Du 1 dong khong rong
        post_line(assembler.buffer, session); //Gui cho thread giao dien
      } //Het kiem tra du dong
    } //Het vong lap byte
  } //Het vong lap doc cong COM
  if ((error_code!=ERROR_SUCCESS) && (is_stop_requested()==false)){ //Loi khong do giao dien yeu cau, vi du rut cap
    PostMessage(notify_window, WM_APP_SERIAL_DISCONNECTED, session, (LPARAM)error_code); //Bao giao dien tu ngat ket noi
  } //Het kiem tra bao mat ket noi
  return 0; //Ket thuc thread
} //Het ham read_thread_procedure

bool serial_port_open(const char *port_name, HWND window, char *error_text, size_t error_size){ //Mo cong va chay thread doc
  char device_path[SERIAL_PORT_NAME_MAXIMUM_LENGTH + 8]; //Duong dan "\\.\COMx", chay duoc ca COM10 tro len
  char context[SERIAL_PORT_NAME_MAXIMUM_LENGTH + 32]; //Ngu canh cho chuoi loi
  DCB dcb; //Cau hinh toc do, khung truyen
  COMMTIMEOUTS timeouts; //Thoi gian cho doc, ghi

  if (serial_port_is_open()){ //Dang mo cong khac
    snprintf(error_text, error_size, "A port is already open"); //Bao loi
    return false; //Khong mo them
  } //Het kiem tra dang mo
  if (is_valid_port_name(port_name)==false){ //Ten cong sai
    snprintf(error_text, error_size, "Invalid port name"); //Bao loi
    return false; //Khong mo
  } //Het kiem tra ten cong
  snprintf(context, sizeof(context), "Cannot open %s", port_name); //Ngu canh mac dinh
  snprintf(device_path, sizeof(device_path), "\\\\.\\%s", port_name); //Them tien to thiet bi
  serial_port_handle = CreateFile(device_path, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, NULL); //Mo doc quyen, che do overlapped de doc va ghi song song
  if (serial_port_handle==INVALID_HANDLE_VALUE){ //Khong mo duoc, vi du MobaXterm dang giu cong
    report_error(error_text, error_size, context, GetLastError()); //Bao loi
    return false; //That bai
  } //Het kiem tra CreateFile
  if (SetupComm(serial_port_handle, DRIVER_BUFFER_SIZE, DRIVER_BUFFER_SIZE)==FALSE){ //Mot so driver ao khong ho tro doi bo dem
    OutputDebugString("SetupComm failed, using driver default buffers\n"); //Khong phai loi nghiem trong, chi ghi debug
  } //Het kiem tra SetupComm
  memset(&dcb, 0, sizeof(dcb)); //Xoa cau truc
  dcb.DCBlength = sizeof(dcb); //Windows bat buoc dien kich thuoc
  if (GetCommState(serial_port_handle, &dcb)==FALSE){ //Doc cau hinh hien tai
    report_error(error_text, error_size, "GetCommState failed", GetLastError()); //Bao loi
    release_handles(); //Dong cong
    return false; //That bai
  } //Het kiem tra GetCommState
  dcb.BaudRate = SERIAL_PORT_BAUD_RATE; //Toc do 115200 baud giong firmware
  dcb.ByteSize = 8; //8 bit du lieu
  dcb.Parity = NOPARITY; //Khong parity
  dcb.StopBits = ONESTOPBIT; //1 bit dung
  dcb.fBinary = TRUE; //Windows chi ho tro che do nhi phan
  dcb.fParity = FALSE; //Khong kiem tra parity
  dcb.fOutxCtsFlow = FALSE; //Tat flow control CTS
  dcb.fOutxDsrFlow = FALSE; //Tat flow control DSR
  dcb.fDtrControl = DTR_CONTROL_DISABLE; //Tat DTR
  dcb.fDsrSensitivity = FALSE; //Khong phu thuoc DSR khi nhan
  dcb.fOutX = FALSE; //Tat XON/XOFF khi gui
  dcb.fInX = FALSE; //Tat XON/XOFF khi nhan
    dcb.fRtsControl = RTS_CONTROL_ENABLE; //Giu RTS bat: firmware mesh bat flow control CTS/RTS, RTS tat thi board khong gui du lieu
  dcb.fNull = FALSE; //Giu byte 0, bo ghep dong se thay bang '?'
  dcb.fAbortOnError = FALSE; //Loi khung truyen khong lam dung moi thao tac
  if (SetCommState(serial_port_handle, &dcb)==FALSE){ //Ap dung cau hinh
    report_error(error_text, error_size, "SetCommState failed", GetLastError()); //Bao loi
    release_handles(); //Dong cong
    return false; //That bai
  } //Het kiem tra SetCommState
  timeouts.ReadIntervalTimeout = MAXDWORD; //Ket hop 2 dong duoi: tra ve ngay khi co byte
  timeouts.ReadTotalTimeoutMultiplier = MAXDWORD; //Khong co byte nao thi cho toi da ReadTotalTimeoutConstant
  timeouts.ReadTotalTimeoutConstant = READ_TIMEOUT_MILLISECONDS; //Het 200 ms thi tra ve 0 byte
  timeouts.WriteTotalTimeoutMultiplier = 0; //Khong tinh theo so byte
  timeouts.WriteTotalTimeoutConstant = WRITE_TIMEOUT_MILLISECONDS; //Ghi qua 1 s thi bao loi
  if (SetCommTimeouts(serial_port_handle, &timeouts)==FALSE){ //Ap dung timeout
    report_error(error_text, error_size, "SetCommTimeouts failed", GetLastError()); //Bao loi
    release_handles(); //Dong cong
    return false; //That bai
  } //Het kiem tra SetCommTimeouts
  if (PurgeComm(serial_port_handle, PURGE_RXCLEAR | PURGE_TXCLEAR)==FALSE){ //Xoa byte cu trong bo dem driver
    OutputDebugString("PurgeComm failed\n"); //Khong anh huong ket noi, chi ghi debug
  } //Het kiem tra PurgeComm
  stop_event = CreateEvent(NULL, TRUE, FALSE, NULL); //Event dung, reset bang tay
  read_event = CreateEvent(NULL, TRUE, FALSE, NULL); //Event doc, ReadFile tu reset
  write_event = CreateEvent(NULL, TRUE, FALSE, NULL); //Event ghi, WriteFile tu reset
  if ((stop_event==NULL) || (read_event==NULL) || (write_event==NULL)){ //Tao event loi
    report_error(error_text, error_size, "CreateEvent failed", GetLastError()); //Bao loi
    release_handles(); //Dong cong va event da tao
    return false; //That bai
  } //Het kiem tra CreateEvent
  notify_window = window; //Cua so nhan dong
  InterlockedExchange(&stop_requested, 0); //Xoa co dung cua lan truoc
  current_session++; //Phien moi
  read_thread_handle = CreateThread(NULL, 0, read_thread_procedure, (LPVOID)(UINT_PTR)current_session, 0, NULL); //Chay thread doc
  if (read_thread_handle==NULL){ //Tao thread loi
    report_error(error_text, error_size, "CreateThread failed", GetLastError()); //Bao loi
    release_handles(); //Dong cong
    return false; //That bai
  } //Het kiem tra CreateThread
  return true; //Mo thanh cong
} //Het ham serial_port_open

void serial_port_close(void){ //Dung thread doc an toan roi dong cong
  if (read_thread_handle!=NULL){ //Thread doc dang chay
    InterlockedExchange(&stop_requested, 1); //Bat co dung truoc de thread khong bao mat ket noi
    if (SetEvent(stop_event)==FALSE){ //Danh thuc thread dang cho
      CancelIoEx(serial_port_handle, NULL); //Khong bat duoc event thi huy ReadFile de thread thoat
    } //Het kiem tra SetEvent
    if (WaitForSingleObject(read_thread_handle, THREAD_STOP_TIMEOUT_MILLISECONDS)!=WAIT_OBJECT_0){ //Thread khong tu dung, driver bi treo
      CancelIoEx(serial_port_handle, NULL); //Huy moi I/O dang cho
      CloseHandle(serial_port_handle); //Dong cong de ReadFile tiep theo loi va thread thoat
      serial_port_handle = INVALID_HANDLE_VALUE; //Danh dau da dong
      WaitForSingleObject(read_thread_handle, INFINITE); //Cong da dong nen thread chac chan thoat
    } //Het kiem tra thread dung
    CloseHandle(read_thread_handle); //Tra handle thread
    read_thread_handle = NULL; //Danh dau khong con thread
  } //Het xu ly thread doc
  release_handles(); //Dong cong va event
  notify_window = NULL; //Khong con cua so nhan
} //Het ham serial_port_close

bool serial_port_is_open(void){ //Kiem tra cong dang mo
  return read_thread_handle!=NULL; //Cong mo thanh cong thi luon co thread doc
} //Het ham serial_port_is_open

WPARAM serial_port_session(void){ //Tra so phien hien tai
  return current_session; //Thong bao mang so phien khac la cua lan ket noi cu
} //Het ham serial_port_session

bool serial_port_write_line(const char *text, char *error_text, size_t error_size){ //Gui 1 dong lenh kem "\r\n"
  char buffer[WRITE_BUFFER_SIZE]; //Lenh kem ky tu ket thuc dong
  OVERLAPPED overlapped; //Trang thai WriteFile bat dong bo
  DWORD written = 0; //So byte da gui
  DWORD error_code; //Ma loi
  int length; //Do dai lenh

  if (serial_port_is_open()==false){ //Chua mo cong
    snprintf(error_text, error_size, "Port is not open"); //Bao loi
    return false; //That bai
  } //Het kiem tra cong mo
  length = snprintf(buffer, sizeof(buffer), "%s\r\n", text); //Them \r\n firmware can de ket thuc lenh
  if ((length<0) || ((size_t)length>=sizeof(buffer))){ //Lenh qua dai
    snprintf(error_text, error_size, "Command too long"); //Bao loi
    return false; //That bai
  } //Het kiem tra do dai
  memset(&overlapped, 0, sizeof(overlapped)); //Xoa trang thai
  overlapped.hEvent = write_event; //Event bao ghi xong
  if (WriteFile(serial_port_handle, buffer, (DWORD)length, NULL, &overlapped)==FALSE){ //Chua xong ngay hoac loi
    error_code = GetLastError(); //Lay ma loi ngay
    if (error_code!=ERROR_IO_PENDING){ //Loi that
      report_error(error_text, error_size, "Write failed", error_code); //Bao loi
      return false; //That bai
    } //Het kiem tra loi
  } //Het xu ly WriteFile
  if (GetOverlappedResult(serial_port_handle, &overlapped, &written, TRUE)==FALSE){ //Cho ghi xong, toi da WRITE_TIMEOUT_MILLISECONDS
    report_error(error_text, error_size, "Write failed", GetLastError()); //Bao loi
    return false; //That bai
  } //Het kiem tra ket qua ghi
  if (written!=(DWORD)length){ //Het timeout ma chua gui het
    snprintf(error_text, error_size, "Write timeout"); //Bao loi
    return false; //That bai
  } //Het kiem tra so byte
  return true; //Gui thanh cong
} //Het ham serial_port_write_line
