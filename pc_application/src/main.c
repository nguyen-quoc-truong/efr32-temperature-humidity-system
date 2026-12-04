#include <windows.h> //Ham Win32: tao cua so, vong lap thong diep

#define WINDOW_CLASS_NAME "TemperatureHumidityMonitor" //Ten lop cua so, dung khi dang ky va tao cua so
#define WINDOW_TITLE "Temperature and Humidity Monitor" //Chu tren thanh tieu de
#define WINDOW_WIDTH 900 //Chieu rong cua so, diem anh
#define WINDOW_HEIGHT 600 //Chieu cao cua so, diem anh

static LRESULT CALLBACK window_procedure(HWND window, UINT message, WPARAM word_parameter, LPARAM long_parameter){ //Windows goi ham nay moi khi cua so co su kien
  switch (message){
    case WM_DESTROY: //Nguoi dung bam nut X
      PostQuitMessage(0); //Bao vong lap thong diep ket thuc
      return 0;
  }
  return DefWindowProc(window, message, word_parameter, long_parameter); //Su kien khong xu ly thi de Windows xu ly mac dinh
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous_instance, LPSTR command_line, int show_command){ //Ham bat dau cua chuong trinh Win32
  WNDCLASS window_class = {0}; //Mo ta lop cua so, gan het bang 0 truoc
  HWND window; //Handle cua so chinh
  MSG message; //Thong diep lay tu hang doi

  (void)previous_instance; //Khong dung, tranh canh bao
  (void)command_line; //Khong dung, tranh canh bao
  window_class.lpfnWndProc = window_procedure; //Ham xu ly su kien
  window_class.hInstance = instance; //Chuong trinh so huu lop cua so
  window_class.lpszClassName = WINDOW_CLASS_NAME;
  window_class.hCursor = LoadCursor(NULL, IDC_ARROW); //Con tro chuot mui ten
  window_class.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1); //Mau nen mac dinh cua Windows
  if (RegisterClass(&window_class)==0){ //Dang ky lop cua so voi Windows
    MessageBox(NULL, "RegisterClass failed", "Error", MB_ICONERROR);
    return 1;
  }
  window = CreateWindow(WINDOW_CLASS_NAME, WINDOW_TITLE, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, WINDOW_WIDTH, WINDOW_HEIGHT, NULL, NULL, instance, NULL); //Tao cua so chinh
  if (window==NULL){
    MessageBox(NULL, "CreateWindow failed", "Error", MB_ICONERROR);
    return 1;
  }
  ShowWindow(window, show_command); //Hien cua so
  UpdateWindow(window); //Ve lan dau
  while (GetMessage(&message, NULL, 0, 0)>0){ //Lay thong diep, tra ve 0 khi co WM_QUIT
    TranslateMessage(&message); //Doi phim bam thanh ky tu
    DispatchMessage(&message); //Gui thong diep den window_procedure
  }
  return (int)message.wParam; //Ma thoat lay tu PostQuitMessage
}