#include <stdio.h> //Ham snprintf
#include <string.h> //Ham memset, strlen
#include <windows.h> //Ham Win32
#include <commctrl.h> //Control ListView
#include "cloud_dialogs.h" //Khai bao cac ham cua module nay

#define BASE_DPI 96 //Toa do trong file nay tinh theo 96 DPI
#define SETTINGS_CLASS_NAME "CloudSettingsDialog" //Lop cua so hop thoai Cloud settings
#define VERIFY_CLASS_NAME "CloudVerifyDialog" //Lop cua so ket qua Verify cloud
#define DOWNLOAD_CLASS_NAME "CloudDownloadDialog" //Lop cua so Download from cloud
#define SETTINGS_WIDTH 500 //Chieu rong vung client hop thoai Cloud settings
#define SETTINGS_HEIGHT 272 //Chieu cao vung client
#define VERIFY_WIDTH 470 //Chieu rong vung client ket qua Verify
#define VERIFY_HEIGHT 300 //Chieu cao vung client
#define DOWNLOAD_WIDTH 820 //Chieu rong vung client Download
#define DOWNLOAD_HEIGHT 480 //Chieu cao vung client
#define LABEL_WIDTH 110 //Chieu rong nhan ben trai o nhap
#define EDIT_LEFT 128 //Vi tri ngang o nhap
#define EDIT_WIDTH 356 //Chieu rong o nhap
#define ROW_HEIGHT 30 //Khoang cach 2 dong o nhap
#define FIRST_ROW_TOP 12 //Dong dau tien
#define BUTTON_WIDTH 90 //Chieu rong nut
#define BUTTON_HEIGHT 26 //Chieu cao nut
#define CONTROL_EDIT_URL 2001 //O Url
#define CONTROL_EDIT_API_KEY 2002 //O ApiKey
#define CONTROL_EDIT_EMAIL 2003 //O Email
#define CONTROL_EDIT_PASSWORD 2004 //O mat khau
#define CONTROL_EDIT_DEVICE_ID 2005 //O DeviceId
#define CONTROL_BUTTON_SAVE 2006 //Nut Save
#define CONTROL_LIST_RESULT 2007 //ListView ket qua
#define TEXT_LENGTH 512 //Do dai toi da 1 chuoi hien thi
#define NUMBER_TEXT_LENGTH 32 //Du cho 1 so

typedef struct{ //Trang thai hop thoai Cloud settings dang mo, chi 1 hop thoai modal 1 luc
  HWND window; //Cua so hop thoai
  HWND edit_url; //O Url
  HWND edit_api_key; //O ApiKey
  HWND edit_email; //O Email
  HWND edit_password; //O mat khau
  HWND edit_device_id; //O DeviceId
  cloud_settings_t *settings; //Noi nhan cau hinh khi Save hoac Login
  char *password; //Noi nhan mat khau khi Login
  size_t password_size; //Kich thuoc bo dem mat khau
  cloud_settings_dialog_result_t result; //Nut da bam
  bool finished; //Vong lap modal dung
} settings_dialog_t; //Hop thoai Cloud settings

static HINSTANCE dialog_instance = NULL; //Chuong trinh so huu lop cua so
static settings_dialog_t settings_dialog; //Hop thoai Cloud settings dang mo
static bool result_dialog_finished = false; //Vong lap modal cua hop thoai Verify hoac Download dung
static int dialog_dpi = BASE_DPI; //DPI dung de co gian toa do
static HFONT dialog_font = NULL; //Font giong cua so chinh

static int scale(int value){ //Doi toa do 96 DPI sang DPI that
  return MulDiv(value, dialog_dpi, BASE_DPI); //Nhan ti le co lam tron
} //Het ham scale

static HWND create_child(HWND parent, DWORD extended_style, const char *class_name, const char *text, DWORD style, int x, int y, int width, int height, int identifier){ //Tao 1 control con, toa do 96 DPI
  HWND control = CreateWindowEx(extended_style, class_name, text, WS_CHILD | WS_VISIBLE | style, scale(x), scale(y), scale(width), scale(height), parent, (HMENU)(INT_PTR)identifier, dialog_instance, NULL); //Tao control

  if (control!=NULL){ //Tao thanh cong
    SendMessage(control, WM_SETFONT, (WPARAM)dialog_font, FALSE); //Font giong cua so chinh
  } //Het kiem tra tao
  return control; //NULL khi loi, nguoi goi kiem tra
} //Het ham create_child

static HWND create_dialog_window(HWND owner, const char *class_name, const char *title, int client_width, int client_height, DWORD extra_style){ //Tao cua so hop thoai o giua cua so chinh
  RECT bounds = {0, 0, 0, 0}; //Kich thuoc cua so tinh ca vien
  RECT owner_bounds; //Vi tri cua so chinh
  DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU | extra_style; //Cua so pop-up co thanh tieu de
  int width; //Chieu rong cua so
  int height; //Chieu cao cua so
  int left = CW_USEDEFAULT; //Vi tri ngang
  int top = CW_USEDEFAULT; //Vi tri doc

  bounds.right = scale(client_width); //Vung client mong muon
  bounds.bottom = scale(client_height); //Vung client mong muon
  AdjustWindowRectEx(&bounds, style, FALSE, WS_EX_DLGMODALFRAME); //Cong vien va thanh tieu de
  width = bounds.right - bounds.left; //Chieu rong that
  height = bounds.bottom - bounds.top; //Chieu cao that
  if (GetWindowRect(owner, &owner_bounds)){ //Lay duoc vi tri cua so chinh
    left = owner_bounds.left + (owner_bounds.right - owner_bounds.left - width)/2; //Can giua ngang
    top = owner_bounds.top + (owner_bounds.bottom - owner_bounds.top - height)/2; //Can giua doc
  } //Het kiem tra vi tri
  return CreateWindowEx(WS_EX_DLGMODALFRAME, class_name, title, style, left, top, width, height, owner, NULL, dialog_instance, NULL); //Owner la cua so chinh nen hop thoai luon nam tren
} //Het ham create_dialog_window

static void run_modal(HWND owner, HWND dialog, bool *finished){ //Vong lap thong diep rieng den khi hop thoai dong, cua so chinh bi khoa
  MSG message; //Thong diep
  int get_result; //Ket qua GetMessage

  EnableWindow(owner, FALSE); //Khoa cua so chinh, cac thong diep cua thread COM va thread dong bo van duoc xu ly
  ShowWindow(dialog, SW_SHOW); //Hien hop thoai
  while (*finished==false){ //Den khi bam nut dong
    get_result = GetMessage(&message, NULL, 0, 0); //Lay thong diep cua thread giao dien
    if (get_result<=0){ //WM_QUIT hoac loi
      if (get_result==0){ //WM_QUIT
        PostQuitMessage((int)message.wParam); //Tra lai cho vong lap chinh
      } //Het kiem tra WM_QUIT
      break; //Thoat
    } //Het kiem tra GetMessage
    if (IsDialogMessage(dialog, &message)==FALSE){ //Tab, Enter, Esc trong hop thoai
      TranslateMessage(&message); //Doi phim thanh ky tu
      DispatchMessage(&message); //Gui den window procedure
    } //Het kiem tra thong diep hop thoai
  } //Het vong lap
  EnableWindow(owner, TRUE); //Mo khoa truoc khi huy hop thoai de Windows tra focus ve cua so chinh
  DestroyWindow(dialog); //Huy hop thoai
  SetForegroundWindow(owner); //Dua cua so chinh len truoc
} //Het ham run_modal

static void get_edit_text(HWND edit, char *buffer, size_t size){ //Lay chu trong o nhap
  if (GetWindowText(edit, buffer, (int)size)==0){ //Rong hoac loi
    buffer[0] = '\0'; //Chuoi rong
  } //Het kiem tra
} //Het ham get_edit_text

static void finish_settings_dialog(bool login){ //Doc o nhap, kiem tra, chep ket qua va dong hop thoai neu hop le
  cloud_settings_t edited; //Cau hinh vua sua
  char error_text[CLOUD_ERROR_TEXT_LENGTH]; //Ly do khong hop le
  char password[CLOUD_PASSWORD_LENGTH]; //Mat khau vua nhap

  memset(&edited, 0, sizeof(edited)); //Xoa cau truc
  get_edit_text(settings_dialog.edit_url, edited.url, sizeof(edited.url)); //Url
  get_edit_text(settings_dialog.edit_api_key, edited.api_key, sizeof(edited.api_key)); //ApiKey
  get_edit_text(settings_dialog.edit_email, edited.email, sizeof(edited.email)); //Email
  get_edit_text(settings_dialog.edit_device_id, edited.device_id, sizeof(edited.device_id)); //DeviceId
  cloud_settings_normalize(&edited); //Bo dau cach, dau '/' cuoi
  if (cloud_settings_validate(&edited, error_text, sizeof(error_text))==false){ //Khong hop le, vi du dan nham service_role key
    MessageBox(settings_dialog.window, error_text, "Cloud settings", MB_OK | MB_ICONWARNING); //Bao loi, giu hop thoai mo
    return; //Khong dong
  } //Het kiem tra hop le
  get_edit_text(settings_dialog.edit_password, password, sizeof(password)); //Mat khau
  if ((login) && ((edited.email[0]=='\0') || (password[0]=='\0'))){ //Login can email va mat khau
    SecureZeroMemory(password, sizeof(password)); //Xoa ban sao
    MessageBox(settings_dialog.window, "Enter Email and Password to log in", "Cloud settings", MB_OK | MB_ICONWARNING); //Bao loi
    SetFocus((edited.email[0]=='\0') ? settings_dialog.edit_email : settings_dialog.edit_password); //Dua con tro den o thieu
    return; //Khong dong
  } //Het kiem tra email, mat khau
  *settings_dialog.settings = edited; //Chep cau hinh cho nguoi goi
  if (login){ //Nut Login
    snprintf(settings_dialog.password, settings_dialog.password_size, "%s", password); //Chep mat khau, nguoi goi xoa sau khi gui cho thread
    settings_dialog.result = CLOUD_SETTINGS_DIALOG_LOGIN; //Ket qua
  } else { //Nut Save
    settings_dialog.result = CLOUD_SETTINGS_DIALOG_SAVED; //Ket qua
  } //Het kiem tra nut
  SecureZeroMemory(password, sizeof(password)); //Xoa ban sao tren stack
  SetWindowText(settings_dialog.edit_password, ""); //Xoa mat khau trong control truoc khi huy
  settings_dialog.finished = true; //Dung vong lap modal
} //Het ham finish_settings_dialog

static LRESULT CALLBACK settings_dialog_procedure(HWND window, UINT message, WPARAM word_parameter, LPARAM long_parameter){ //Xu ly su kien hop thoai Cloud settings
  switch (message){ //Chon theo su kien
    case WM_COMMAND: //Bam nut, Enter, Esc
      switch (LOWORD(word_parameter)){ //Chon theo nut
        case IDOK: //Nut Login hoac phim Enter
          finish_settings_dialog(true); //Luu va dang nhap
          return 0; //Da xu ly
        case CONTROL_BUTTON_SAVE: //Nut Save
          finish_settings_dialog(false); //Chi luu
          return 0; //Da xu ly
        case IDCANCEL: //Nut Cancel hoac phim Esc
          SetWindowText(settings_dialog.edit_password, ""); //Xoa mat khau trong control
          settings_dialog.result = CLOUD_SETTINGS_DIALOG_CANCELLED; //Khong doi gi
          settings_dialog.finished = true; //Dung vong lap modal
          return 0; //Da xu ly
        default: //Control khac
          break; //Khong lam gi
      } //Het switch nut
      break; //Het WM_COMMAND
    case WM_CLOSE: //Nut X
      SetWindowText(settings_dialog.edit_password, ""); //Xoa mat khau trong control
      settings_dialog.result = CLOUD_SETTINGS_DIALOG_CANCELLED; //Giong Cancel
      settings_dialog.finished = true; //Dung vong lap modal
      return 0; //Khong goi DestroyWindow o day, run_modal se huy
    default: //Su kien khac
      break; //De mac dinh
  } //Het switch su kien
  return DefWindowProc(window, message, word_parameter, long_parameter); //Xu ly mac dinh
} //Het ham settings_dialog_procedure

static HWND create_settings_row(HWND parent, int row, const char *label, const char *value, DWORD extra_style, int identifier, int limit){ //Tao nhan va o nhap cua 1 dong
  HWND edit; //O nhap
  int top = FIRST_ROW_TOP + row*ROW_HEIGHT; //Dinh dong

  if (create_child(parent, 0, "STATIC", label, SS_LEFT | SS_NOPREFIX, 12, top + 3, LABEL_WIDTH, 18, 0)==NULL){ //Nhan
    return NULL; //Loi
  } //Het kiem tra nhan
  edit = create_child(parent, WS_EX_CLIENTEDGE, "EDIT", value, ES_AUTOHSCROLL | WS_TABSTOP | extra_style, EDIT_LEFT, top, EDIT_WIDTH, 23, identifier); //O nhap
  if (edit!=NULL){ //Tao duoc
    SendMessage(edit, EM_LIMITTEXT, (WPARAM)(limit - 1), 0); //Khong cho go qua bo dem
  } //Het kiem tra tao
  return edit; //O nhap
} //Het ham create_settings_row

cloud_settings_dialog_result_t cloud_settings_dialog_show(HWND owner, HFONT font, int dpi, cloud_settings_t *settings, char *password, size_t password_size){ //Hop thoai Cloud settings
  HWND window; //Cua so hop thoai
  HWND note; //Ghi chu bao mat
  HWND login_button; //Nut Login
  HWND save_button; //Nut Save
  HWND cancel_button; //Nut Cancel
  int buttons_top = FIRST_ROW_TOP + 5*ROW_HEIGHT + 58; //Hang nut duoi ghi chu

  dialog_dpi = dpi; //Co gian theo DPI cua so chinh
  dialog_font = font; //Font chung
  password[0] = '\0'; //Mac dinh khong co mat khau
  memset(&settings_dialog, 0, sizeof(settings_dialog)); //Xoa trang thai cu
  settings_dialog.settings = settings; //Noi nhan cau hinh
  settings_dialog.password = password; //Noi nhan mat khau
  settings_dialog.password_size = password_size; //Kich thuoc
  settings_dialog.result = CLOUD_SETTINGS_DIALOG_CANCELLED; //Mac dinh huy
  window = create_dialog_window(owner, SETTINGS_CLASS_NAME, "Cloud settings", SETTINGS_WIDTH, SETTINGS_HEIGHT, 0); //Cua so
  if (window==NULL){ //Tao loi
    MessageBox(owner, "Cannot create Cloud settings window", "Error", MB_OK | MB_ICONERROR); //Bao loi
    return CLOUD_SETTINGS_DIALOG_CANCELLED; //Khong doi gi
  } //Het kiem tra tao
  settings_dialog.window = window; //Luu
  settings_dialog.edit_url = create_settings_row(window, 0, "Project URL:", settings->url, 0, CONTROL_EDIT_URL, CLOUD_URL_LENGTH); //Url
  settings_dialog.edit_api_key = create_settings_row(window, 1, "API key (anon):", settings->api_key, 0, CONTROL_EDIT_API_KEY, CLOUD_API_KEY_LENGTH); //ApiKey
  settings_dialog.edit_email = create_settings_row(window, 2, "Email:", settings->email, 0, CONTROL_EDIT_EMAIL, CLOUD_EMAIL_LENGTH); //Email
  settings_dialog.edit_password = create_settings_row(window, 3, "Password:", "", ES_PASSWORD, CONTROL_EDIT_PASSWORD, CLOUD_PASSWORD_LENGTH); //Mat khau, hien dau cham
  settings_dialog.edit_device_id = create_settings_row(window, 4, "Device ID:", settings->device_id, 0, CONTROL_EDIT_DEVICE_ID, CLOUD_DEVICE_ID_LENGTH); //DeviceId
  note = create_child(window, 0, "STATIC", "Settings are saved to " CLOUD_SETTINGS_FILE_NAME " next to the program. The password is never saved: it is sent once to log in, then only the session token is kept in memory. Use the anon / publishable key, never the service_role key.", SS_LEFT | SS_NOPREFIX, 12, FIRST_ROW_TOP + 5*ROW_HEIGHT, SETTINGS_WIDTH - 24, 50, 0); //Ghi chu bao mat
  login_button = create_child(window, 0, "BUTTON", "Login", BS_DEFPUSHBUTTON | WS_TABSTOP, SETTINGS_WIDTH - 3*(BUTTON_WIDTH + 8), buttons_top, BUTTON_WIDTH, BUTTON_HEIGHT, IDOK); //Enter la Login
  save_button = create_child(window, 0, "BUTTON", "Save", BS_PUSHBUTTON | WS_TABSTOP, SETTINGS_WIDTH - 2*(BUTTON_WIDTH + 8), buttons_top, BUTTON_WIDTH, BUTTON_HEIGHT, CONTROL_BUTTON_SAVE); //Chi luu
  cancel_button = create_child(window, 0, "BUTTON", "Cancel", BS_PUSHBUTTON | WS_TABSTOP, SETTINGS_WIDTH - (BUTTON_WIDTH + 8), buttons_top, BUTTON_WIDTH, BUTTON_HEIGHT, IDCANCEL); //Esc la Cancel
  if ((settings_dialog.edit_url==NULL) || (settings_dialog.edit_api_key==NULL) || (settings_dialog.edit_email==NULL) || (settings_dialog.edit_password==NULL) || (settings_dialog.edit_device_id==NULL) || (note==NULL) || (login_button==NULL) || (save_button==NULL) || (cancel_button==NULL)){ //Co control tao loi
    DestroyWindow(window); //Huy
    MessageBox(owner, "Cannot create Cloud settings controls", "Error", MB_OK | MB_ICONERROR); //Bao loi
    return CLOUD_SETTINGS_DIALOG_CANCELLED; //Khong doi gi
  } //Het kiem tra control
  SetFocus((settings->url[0]=='\0') ? settings_dialog.edit_url : settings_dialog.edit_password); //Chua cau hinh thi bat dau tu Url, da cau hinh thi nhap mat khau
  run_modal(owner, window, &settings_dialog.finished); //Cho den khi dong
  return settings_dialog.result; //Nut da bam
} //Het ham cloud_settings_dialog_show

static LRESULT CALLBACK result_dialog_procedure(HWND window, UINT message, WPARAM word_parameter, LPARAM long_parameter){ //Xu ly su kien hop thoai Verify va cua so Download
  switch (message){ //Chon theo su kien
    case WM_COMMAND: //Bam nut Close, Enter, Esc
      if ((LOWORD(word_parameter)==IDOK) || (LOWORD(word_parameter)==IDCANCEL)){ //Nut Close
        result_dialog_finished = true; //Dung vong lap modal
        return 0; //Da xu ly
      } //Het kiem tra nut
      break; //Control khac
    case WM_CLOSE: //Nut X
      result_dialog_finished = true; //Dung vong lap modal
      return 0; //run_modal se huy
    default: //Su kien khac
      break; //De mac dinh
  } //Het switch su kien
  return DefWindowProc(window, message, word_parameter, long_parameter); //Xu ly mac dinh
} //Het ham result_dialog_procedure

static HWND create_result_list(HWND parent, int top, int width, int height, const char *const *titles, const int *widths, const int *formats, int column_count){ //Tao ListView va cac cot
  HWND list = create_child(parent, WS_EX_CLIENTEDGE, WC_LISTVIEW, "", LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_TABSTOP, 12, top, width, height, CONTROL_LIST_RESULT); //Bang
  LVCOLUMN column; //Mo ta cot
  int index; //Chi so cot

  if (list==NULL){ //Tao loi
    return NULL; //Loi
  } //Het kiem tra tao
  ListView_SetExtendedListViewStyle(list, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES); //Chon ca dong, ke luoi
  for (index = 0; index<column_count; index++){ //Them tung cot
    memset(&column, 0, sizeof(column)); //Xoa cau truc
    column.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM | LVCF_FMT; //Cac truong co nghia
    column.fmt = formats[index]; //Can trai hoac phai
    column.cx = scale(widths[index]); //Chieu rong theo DPI
    column.pszText = (char *)titles[index]; //Win32 khai bao khong const nhung khong sua
    column.iSubItem = index; //Chi so cot
    if (ListView_InsertColumn(list, index, &column)==-1){ //Them loi
      DestroyWindow(list); //Huy
      return NULL; //Loi
    } //Het kiem tra them cot
  } //Het vong lap cot
  return list; //Bang
} //Het ham create_result_list

static void insert_list_row(HWND list, int row, const char *const *texts, int column_count){ //Chen 1 dong nhieu cot
  LVITEM item; //Mo ta dong
  int index; //Chi so cot

  memset(&item, 0, sizeof(item)); //Xoa cau truc
  item.mask = LVIF_TEXT; //Chi co chu
  item.iItem = row; //Vi tri
  item.pszText = (char *)texts[0]; //Cot dau
  row = ListView_InsertItem(list, &item); //Chen
  if (row<0){ //Chen loi
    return; //Bo dong
  } //Het kiem tra chen
  for (index = 1; index<column_count; index++){ //Cac cot con lai
    ListView_SetItemText(list, row, index, (char *)texts[index]); //Ghi chu
  } //Het vong lap cot
} //Het ham insert_list_row

static bool show_result_window(HWND owner, const char *class_name, const char *title, int width, int height, const char *summary, HWND *list, const char *const *titles, const int *widths, const int *formats, int column_count){ //Tao cua so ket qua co dong tom tat, ListView va nut Close
  HWND window = create_dialog_window(owner, class_name, title, width, height, 0); //Cua so
  HWND label; //Dong tom tat
  HWND close_button; //Nut Close

  if (window==NULL){ //Tao loi
    return false; //Loi
  } //Het kiem tra tao
  label = create_child(window, 0, "STATIC", summary, SS_LEFT | SS_NOPREFIX, 12, 10, width - 24, 34, 0); //Tom tat 2 dong
  *list = create_result_list(window, 48, width - 24, height - 48 - BUTTON_HEIGHT - 20, titles, widths, formats, column_count); //Bang
  close_button = create_child(window, 0, "BUTTON", "Close", BS_DEFPUSHBUTTON | WS_TABSTOP, width - BUTTON_WIDTH - 12, height - BUTTON_HEIGHT - 10, BUTTON_WIDTH, BUTTON_HEIGHT, IDOK); //Nut dong
  if ((label==NULL) || (*list==NULL) || (close_button==NULL)){ //Co control loi
    DestroyWindow(window); //Huy
    return false; //Loi
  } //Het kiem tra control
  SetWindowLongPtr(window, GWLP_USERDATA, (LONG_PTR)close_button); //Nho nut de dat focus
  return true; //Thanh cong, nguoi goi them dong roi chay modal
} //Het ham show_result_window

void cloud_verify_dialog_show(HWND owner, HFONT font, int dpi, const cloud_verify_result_t *result){ //Bang ket qua Verify cloud
  static const char *const TITLES[4] = {"Date", "Local (synced)", "Cloud", "Result"}; //Tieu de cot
  static const int WIDTHS[4] = {120, 110, 100, 100}; //Chieu rong cot
  static const int FORMATS[4] = {LVCFMT_LEFT, LVCFMT_RIGHT, LVCFMT_RIGHT, LVCFMT_LEFT}; //Can le
  char summary[TEXT_LENGTH]; //Dong tom tat
  char local_text[NUMBER_TEXT_LENGTH]; //So SQLite
  char cloud_text[NUMBER_TEXT_LENGTH]; //So cloud
  const char *texts[4]; //Chu 4 cot
  HWND list = NULL; //Bang
  int mismatch_count = 0; //So ngay lech
  int day; //Chi so ngay

  dialog_dpi = dpi; //Co gian theo DPI
  dialog_font = font; //Font chung
  for (day = 0; day<CLOUD_VERIFY_DAY_COUNT; day++){ //Dem ngay lech
    if ((result->days[day].cloud_count>=0) && (result->days[day].cloud_count!=result->days[day].local_count)){ //Cloud khac SQLite
      mismatch_count++; //Dem
    } //Het kiem tra lech
  } //Het vong lap
  if (result->success){ //Du 7 ngay
    snprintf(summary, sizeof(summary), "Device %s, last %d days: %s.\nLocal = rows with synced = 1 in SQLite, Cloud = count=exact on Supabase.", result->device_id, CLOUD_VERIFY_DAY_COUNT, (mismatch_count==0) ? "all days match (OK)" : "some days do not match (MISMATCH)"); //Ket luan
  } else { //Loi giua chung
    snprintf(summary, sizeof(summary), "Device %s: verification stopped.\n%.300s", result->device_id, result->error); //Ly do
  } //Het kiem tra ket qua
  result_dialog_finished = false; //Bat dau modal moi
  if (show_result_window(owner, VERIFY_CLASS_NAME, "Verify cloud", VERIFY_WIDTH, VERIFY_HEIGHT, summary, &list, TITLES, WIDTHS, FORMATS, 4)==false){ //Tao cua so loi
    MessageBox(owner, summary, "Verify cloud", MB_OK | ((result->success) ? MB_ICONINFORMATION : MB_ICONWARNING)); //Van bao ket qua
    return; //Xong
  } //Het kiem tra tao
  for (day = 0; day<CLOUD_VERIFY_DAY_COUNT; day++){ //Moi ngay 1 dong, hom nay o tren
    snprintf(local_text, sizeof(local_text), "%lld", result->days[day].local_count); //So SQLite
    if (result->days[day].cloud_count>=0){ //Doc duoc cloud
      snprintf(cloud_text, sizeof(cloud_text), "%lld", result->days[day].cloud_count); //So cloud
    } else { //Chua doc duoc do loi
      snprintf(cloud_text, sizeof(cloud_text), "-"); //Khong co
    } //Het kiem tra cloud
    texts[0] = result->days[day].day; //Ngay
    texts[1] = local_text; //Local
    texts[2] = cloud_text; //Cloud
    if (result->days[day].cloud_count<0){ //Khong doc duoc
      texts[3] = "ERROR"; //Loi
    } else if (result->days[day].cloud_count==result->days[day].local_count){ //Bang nhau
      texts[3] = "OK"; //Nhat quan
    } else { //Khac nhau
      texts[3] = "MISMATCH"; //Lech
    } //Het chon ket qua
    insert_list_row(list, day, texts, 4); //Chen dong
  } //Het vong lap ngay
  SetFocus((HWND)GetWindowLongPtr(GetParent(list), GWLP_USERDATA)); //Focus nut Close
  run_modal(owner, GetParent(list), &result_dialog_finished); //Cho den khi dong
} //Het ham cloud_verify_dialog_show

void cloud_download_dialog_show(HWND owner, HFONT font, int dpi, const cloud_download_result_t *result){ //Cua so cac ban ghi tai tu cloud
  static const char *const TITLES[6] = {"Time", "Sensor", "Temperature (C)", "Humidity (%)", "Sequence", "Created at (cloud)"}; //Tieu de cot
  static const int WIDTHS[6] = {150, 150, 110, 100, 80, 170}; //Chieu rong cot
  static const int FORMATS[6] = {LVCFMT_LEFT, LVCFMT_LEFT, LVCFMT_RIGHT, LVCFMT_RIGHT, LVCFMT_RIGHT, LVCFMT_LEFT}; //Can le
  char summary[TEXT_LENGTH]; //Dong tom tat
  char temperature_text[NUMBER_TEXT_LENGTH]; //Nhiet do
  char humidity_text[NUMBER_TEXT_LENGTH]; //Do am
  char sequence_text[NUMBER_TEXT_LENGTH]; //Sequence
  const char *texts[6]; //Chu 6 cot
  HWND list = NULL; //Bang
  int row; //Chi so dong

  dialog_dpi = dpi; //Co gian theo DPI
  dialog_font = font; //Font chung
  if (result->success){ //Tai thanh cong
    snprintf(summary, sizeof(summary), "Device %s, %s, %s: %d row(s), newest first (max %d).\nFiltered on the server: device_id=eq, measured_at=gte, sensor=eq, order=measured_at.desc, limit=%d.", result->device_id, result->filter.range_label, (result->filter.sensor[0]!='\0') ? result->filter.sensor : "all sensors", result->row_count, CLOUD_DOWNLOAD_MAXIMUM_ROWS, CLOUD_DOWNLOAD_MAXIMUM_ROWS); //Mo ta bo loc
  } else { //Loi
    snprintf(summary, sizeof(summary), "Download failed.\n%.300s", result->error); //Ly do
  } //Het kiem tra ket qua
  result_dialog_finished = false; //Bat dau modal moi
  if (show_result_window(owner, DOWNLOAD_CLASS_NAME, "Download from cloud", DOWNLOAD_WIDTH, DOWNLOAD_HEIGHT, summary, &list, TITLES, WIDTHS, FORMATS, 6)==false){ //Tao cua so loi
    MessageBox(owner, summary, "Download from cloud", MB_OK | ((result->success) ? MB_ICONINFORMATION : MB_ICONWARNING)); //Van bao ket qua
    return; //Xong
  } //Het kiem tra tao
  SendMessage(list, WM_SETREDRAW, FALSE, 0); //Tam dung ve
  for (row = 0; row<result->row_count; row++){ //Moi ban ghi 1 dong
    snprintf(temperature_text, sizeof(temperature_text), "%.1f", result->rows[row].temperature); //Nhiet do
    snprintf(humidity_text, sizeof(humidity_text), "%.1f", result->rows[row].humidity); //Do am
    if (result->rows[row].has_sequence){ //Co sequence
      snprintf(sequence_text, sizeof(sequence_text), "%lld", result->rows[row].sequence); //So
    } else { //null
      snprintf(sequence_text, sizeof(sequence_text), "-"); //Khong co
    } //Het kiem tra sequence
    texts[0] = result->rows[row].measured_at; //Thoi diem do
    texts[1] = result->rows[row].sensor; //Cam bien
    texts[2] = temperature_text; //Nhiet do
    texts[3] = humidity_text; //Do am
    texts[4] = sequence_text; //Sequence
    texts[5] = result->rows[row].created_at; //Thoi diem cloud nhan
    insert_list_row(list, row, texts, 6); //Chen
  } //Het vong lap
  SendMessage(list, WM_SETREDRAW, TRUE, 0); //Ve lai
  SetFocus((HWND)GetWindowLongPtr(GetParent(list), GWLP_USERDATA)); //Focus nut Close
  run_modal(owner, GetParent(list), &result_dialog_finished); //Cho den khi dong
} //Het ham cloud_download_dialog_show

static bool register_dialog_class(const char *class_name, WNDPROC procedure){ //Dang ky 1 lop cua so hop thoai
  WNDCLASS window_class; //Mo ta lop

  memset(&window_class, 0, sizeof(window_class)); //Xoa cau truc
  window_class.lpfnWndProc = procedure; //Ham xu ly su kien
  window_class.hInstance = dialog_instance; //Chuong trinh so huu
  window_class.lpszClassName = class_name; //Ten lop
  window_class.hCursor = LoadCursor(NULL, IDC_ARROW); //Con tro mui ten
  window_class.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); //Nen giong hop thoai
  return RegisterClass(&window_class)!=0; //0 la loi
} //Het ham register_dialog_class

bool cloud_dialogs_register(HINSTANCE instance){ //Dang ky 3 lop
  dialog_instance = instance; //Luu de tao cua so
  return (register_dialog_class(SETTINGS_CLASS_NAME, settings_dialog_procedure)) && (register_dialog_class(VERIFY_CLASS_NAME, result_dialog_procedure)) && (register_dialog_class(DOWNLOAD_CLASS_NAME, result_dialog_procedure)); //Ca 3 phai thanh cong
} //Het ham cloud_dialogs_register
