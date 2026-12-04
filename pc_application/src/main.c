#include <windows.h> //Ham Win32: tao cua so, vong lap thong diep
#include <commctrl.h> //Ham InitCommonControlsEx cho ListView, status bar
#include "main_window.h" //Dang ky va tao cua so chinh

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous_instance, LPSTR command_line, int show_command){ //Ham bat dau cua chuong trinh Win32
  INITCOMMONCONTROLSEX common_controls; //Cac nhom control chung can nap
  HWND window; //Handle cua so chinh
  MSG message; //Thong diep lay tu hang doi

  (void)previous_instance; //Khong dung, tranh canh bao
  (void)command_line; //Khong dung, tranh canh bao
  common_controls.dwSize = sizeof(common_controls); //Windows bat buoc dien kich thuoc
  common_controls.dwICC = ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES; //ListView va status bar, khong dung ICC_STANDARD_CLASSES vi comctl32 v5 (build khong co manifest) tu choi co nay
  if (InitCommonControlsEx(&common_controls)==FALSE){ //Nap thu vien control chung
    MessageBox(NULL, "InitCommonControlsEx failed", "Error", MB_ICONERROR); //Bao loi
    return 1; //Thoat voi ma loi
  } //Het kiem tra InitCommonControlsEx
  if (main_window_register(instance)==false){ //Dang ky lop cua so chinh va do thi
    MessageBox(NULL, "RegisterClass failed", "Error", MB_ICONERROR); //Bao loi
    return 1; //Thoat voi ma loi
  } //Het kiem tra dang ky
  window = main_window_create(instance); //Tao cua so chinh va control
  if (window==NULL){ //Tao loi
    MessageBox(NULL, "CreateWindow failed", "Error", MB_ICONERROR); //Bao loi
    return 1; //Thoat voi ma loi
  } //Het kiem tra tao cua so
  ShowWindow(window, show_command); //Hien cua so
  UpdateWindow(window); //Ve lan dau
  while (GetMessage(&message, NULL, 0, 0)>0){ //Lay thong diep, tra ve 0 khi co WM_QUIT, -1 khi loi
    if (IsDialogMessage(window, &message)==FALSE){ //Phim Tab chuyen giua cac control, Enter gui IDOK
      TranslateMessage(&message); //Doi phim bam thanh ky tu
      DispatchMessage(&message); //Gui thong diep den window procedure
    } //Het kiem tra thong diep hop thoai
  } //Het vong lap thong diep
  return (int)message.wParam; //Ma thoat lay tu PostQuitMessage
} //Het ham WinMain
