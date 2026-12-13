/* Biyometrik Fotoğraf Baskı Düzenleyici: Windows 7 ve üzeri için kurulum / kaldırma programı.
   Kaldir.exe adıyla çalıştırılırsa kaldırma yapar. /S sessiz kurulum, /D=klasör kurulum yeri. */
#include "w7.h"

#define TITLE L"Biyometrik Fotoğraf Baskı Düzenleyici"
#define REGKEY L"\"HKCU\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\FotoBaskiDuzenleyici\""
#define LNK L"Fotoğraf Baskı Düzenleyici.lnk"

static WCHAR g_self[1024], g_dir[1024], g_exe[1024], g_un[1024], g_la[1024], g_tmp[1024], g_vbs[1024], g_val[2200];
static WCHAR g_buf[8192], g_cmd[4096];
static int g_silent;

static int msg(LPCWSTR text, UINT flags) { return g_silent ? 6 : MessageBoxW(0, text, TITLE, flags); }

static int hasarg(LPCWSTR name) {
  LPCWSTR c = GetCommandLineW(); size_t n = wlen(name);
  for (; *c; c++) if (c[0] == ' ' && wieqn(c + 1, name, n) && (c[1 + n] == 0 || c[1 + n] == ' ')) return 1;
  return 0;
}
static void getdirarg(LPWSTR out) {
  LPCWSTR c = GetCommandLineW(); out[0] = 0;
  for (; *c; c++) {
    if (c[0] == ' ' && c[1] == '/' && (c[2] == 'D' || c[2] == 'd') && c[3] == '=') {
      int q = 0; size_t i = 0; c += 4;
      if (*c == '"') { q = 1; c++; }
      while (*c && ((q && *c != '"') || (!q && *c != ' ')) && i < 900) out[i++] = *c++;
      out[i] = 0; return;
    }
  }
}
static void stripslash(LPWSTR s) { size_t n = wlen(s); while (n > 3 && s[n - 1] == '\\') s[--n] = 0; }

/* UTF-16 (BOM'lu) metin dosyası yazar; wscript bunu doğrudan okur. */
static int writeutf16(LPCWSTR path, LPCWSTR text) {
  static const BYTE bom[2] = { 0xFF, 0xFE };
  DWORD w; HANDLE f = CreateFileW(path, 0x40000000, 0, 0, 2, 0x80, 0);
  if (f == (HANDLE)(__SIZE_TYPE__)-1) return 0;
  WriteFile(f, bom, 2, &w, 0); WriteFile(f, text, (DWORD)(wlen(text) * 2), &w, 0);
  CloseHandle(f); return 1;
}
static int runvbs(LPCWSTR script) {
  DWORD n = GetEnvironmentVariableW(L"TEMP", g_tmp, 1024);
  if (!n || n >= 1000) wcopy(g_tmp, g_la);
  wcopy(g_vbs, g_tmp); wcat(g_vbs, L"\\fotobaski-islem.vbs");
  if (!writeutf16(g_vbs, script)) return 0;
  wcopy(g_cmd, L"wscript.exe //B //Nologo \""); wcat(g_cmd, g_vbs); wcat(g_cmd, L"\"");
  run(g_cmd, 30000);
  DeleteFileW(g_vbs);
  return 1;
}

static void regset(LPCWSTR name, LPCWSTR type, LPCWSTR data) {
  wcopy(g_cmd, L"reg.exe add " REGKEY L" /v "); wcat(g_cmd, name); wcat(g_cmd, L" /t "); wcat(g_cmd, type);
  wcat(g_cmd, L" /d \""); wcat(g_cmd, data); wcat(g_cmd, L"\" /f");
  run(g_cmd, 15000);
}

static void install(void) {
  int desk;
  getdirarg(g_dir);
  if (!g_dir[0]) { wcopy(g_dir, g_la); wcat(g_dir, L"\\Programs\\FotoBaski"); }
  stripslash(g_dir);
  wcopy(g_buf, L"Biyometrik Fotoğraf Baskı Düzenleyici bu bilgisayara kurulacak.\n\nKurulum klasörü:\n");
  wcat(g_buf, g_dir); wcat(g_buf, L"\n\nYönetici izni gerekmez. Devam edilsin mi?");
  if (msg(g_buf, 0x24) != 6) ExitProcess(0);
  desk = msg(L"Masaüstüne kısayol eklensin mi?", 0x24) == 6;

  mkdirs(g_dir);
  wcopy(g_exe, g_dir); wcat(g_exe, L"\\FotoBaski.exe");
  wcopy(g_un, g_dir); wcat(g_un, L"\\Kaldir.exe");
  if (!writeres(201, g_exe)) {
    msg(L"Program dosyası yazılamadı. Program açıksa kapatıp tekrar deneyin ya da başka bir klasör seçin.", 0x10);
    ExitProcess(1);
  }
  if (!wieq(g_self, g_un)) CopyFileW(g_self, g_un, 0);

  /* Programlar ve Özellikler listesine kayıt */
  regset(L"DisplayName", L"REG_SZ", TITLE);
  regset(L"DisplayVersion", L"REG_SZ", L"1.0.0");
  regset(L"Publisher", L"REG_SZ", L"Samed ÇELEBİ");
  regset(L"InstallLocation", L"REG_SZ", g_dir);
  regset(L"DisplayIcon", L"REG_SZ", g_exe);
  wcopy(g_val, L"\\\""); wcat(g_val, g_un); wcat(g_val, L"\\\" /uninstall");
  regset(L"UninstallString", L"REG_SZ", g_val);
  regset(L"NoModify", L"REG_DWORD", L"1");
  regset(L"NoRepair", L"REG_DWORD", L"1");

  /* Kısayollar */
  wcopy(g_buf, L"On Error Resume Next\r\nSet w=CreateObject(\"WScript.Shell\")\r\n");
  wcat(g_buf, desk ? L"For Each p In Array(w.SpecialFolders(\"Desktop\"),w.SpecialFolders(\"Programs\"))\r\n"
                   : L"For Each p In Array(w.SpecialFolders(\"Programs\"))\r\n");
  wcat(g_buf, L"Set s=w.CreateShortcut(p & \"\\" LNK L"\")\r\ns.TargetPath=\""); wcat(g_buf, g_exe);
  wcat(g_buf, L"\"\r\ns.WorkingDirectory=\""); wcat(g_buf, g_dir);
  wcat(g_buf, L"\"\r\ns.IconLocation=\""); wcat(g_buf, g_exe);
  wcat(g_buf, L",0\"\r\ns.Description=\"" TITLE L"\"\r\ns.Save\r\nNext\r\n");
  runvbs(g_buf);

  if (msg(L"Kurulum tamamlandı.\n\nProgram şimdi başlatılsın mı?", 0x24) == 6 && !g_silent) {
    STARTUPINFOW si; PROCESS_INFORMATION pi; zero(&si, sizeof si); zero(&pi, sizeof pi); si.cb = sizeof si;
    wcopy(g_cmd, L"\""); wcat(g_cmd, g_exe); wcat(g_cmd, L"\"");
    if (CreateProcessW(g_exe, g_cmd, 0, 0, 0, 0, 0, g_dir, &si, &pi)) { CloseHandle(pi.proc); CloseHandle(pi.thread); }
  }
}

static void uninstall(void) {
  size_t n;
  wcopy(g_dir, g_self); n = wlen(g_dir); while (n && g_dir[n - 1] != '\\') n--;
  if (n) g_dir[n - 1] = 0;
  wcopy(g_buf, L"Biyometrik Fotoğraf Baskı Düzenleyici bu bilgisayardan kaldırılacak.\n\nDevam edilsin mi?");
  if (msg(g_buf, 0x24) != 6) ExitProcess(0);
  wcopy(g_cmd, L"reg.exe delete " REGKEY L" /f"); run(g_cmd, 15000);
  wcopy(g_buf, L"On Error Resume Next\r\nSet w=CreateObject(\"WScript.Shell\")\r\nSet f=CreateObject(\"Scripting.FileSystemObject\")\r\n"
               L"For Each p In Array(w.SpecialFolders(\"Desktop\"),w.SpecialFolders(\"Programs\"))\r\n"
               L"f.DeleteFile p & \"\\" LNK L"\", True\r\nNext\r\n");
  runvbs(g_buf);
  wcopy(g_exe, g_dir); wcat(g_exe, L"\\FotoBaski.exe"); DeleteFileW(g_exe);
  /* Kaldir.exe çalışırken silinemez; çıkıştan sonra gecikmeli temizlik */
  wcopy(g_cmd, L"cmd.exe /c ping -n 6 127.0.0.1 >nul & del /f /q \""); wcat(g_cmd, g_self);
  wcat(g_cmd, L"\" & rmdir \""); wcat(g_cmd, g_dir); wcat(g_cmd, L"\" & rmdir /s /q \"%LocalAppData%\\FotoBaski\"");
  run(g_cmd, 0);
  msg(L"Program kaldırıldı.", 0x40);
}

void Start(void) {
  size_t n; LPWSTR base;
  GetModuleFileNameW(0, g_self, 1024);
  n = GetEnvironmentVariableW(L"LocalAppData", g_la, 1024);
  if (!n || n >= 1000) { MessageBoxW(0, L"Kullanıcı klasörü bulunamadı.", TITLE, 0x10); ExitProcess(1); }
  g_silent = hasarg(L"/S") || hasarg(L"/silent");
  base = g_self + wlen(g_self); while (base > g_self && base[-1] != '\\') base--;
  wcopy(g_dir, g_self); n = wlen(g_dir); while (n && g_dir[n - 1] != '\\') n--;
  if (n) g_dir[n - 1] = 0;
  wcopy(g_exe, g_dir); wcat(g_exe, L"\\FotoBaski.exe");
  if (wieq(base, L"Kaldir.exe") && exists(g_exe)) uninstall(); else install();
  ExitProcess(0);
}
