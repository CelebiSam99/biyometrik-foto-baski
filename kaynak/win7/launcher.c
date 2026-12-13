/* Biyometrik Fotoğraf Baskı Düzenleyici: Windows 7 ve üzeri için başlatıcı.
   HTML arayüzünü exe içinden çıkarır ve Chrome/Edge'i uygulama modunda açar. */
#include "w7.h"

static WCHAR g_dir[1024], g_html[1024], g_prof[1024], g_cand[1024], g_url[4096], g_cmd[8192];
static char g_u8[3072];

static void fileurl(LPCWSTR path, LPWSTR out) {
  static const char hx[] = "0123456789ABCDEF";
  int n = WideCharToMultiByte(65001, 0, path, -1, g_u8, (int)sizeof g_u8, 0, 0), i; size_t o;
  wcopy(out, L"file:///"); o = wlen(out);
  for (i = 0; i < n - 1; i++) {
    unsigned char c = (unsigned char)g_u8[i];
    if (c == '\\') c = '/';
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '.' || c == '_' || c == '~' || c == '/' || c == ':') out[o++] = c;
    else { out[o++] = '%'; out[o++] = hx[c >> 4]; out[o++] = hx[c & 15]; }
  }
  out[o] = 0;
}

static const LPCWSTR kBrowsers[] = {
  L"%ProgramFiles(x86)%\\Microsoft\\Edge\\Application\\msedge.exe",
  L"%ProgramFiles%\\Microsoft\\Edge\\Application\\msedge.exe",
  L"%ProgramW6432%\\Microsoft\\Edge\\Application\\msedge.exe",
  L"%ProgramFiles%\\Google\\Chrome\\Application\\chrome.exe",
  L"%ProgramFiles(x86)%\\Google\\Chrome\\Application\\chrome.exe",
  L"%ProgramW6432%\\Google\\Chrome\\Application\\chrome.exe",
  L"%LocalAppData%\\Google\\Chrome\\Application\\chrome.exe",
  L"%LocalAppData%\\Chromium\\Application\\chrome.exe",
  0
};

void Start(void) {
  static WCHAR la[1024]; DWORD n; int i, found = 0;
  n = GetEnvironmentVariableW(L"LocalAppData", la, 1024);
  if (!n || n >= 1000) n = GetEnvironmentVariableW(L"TEMP", la, 1024);
  if (!n || n >= 1000) { MessageBoxW(0, L"Kullanıcı klasörü bulunamadı.", L"Fotoğraf Baskı Düzenleyici", 0x10); ExitProcess(1); }
  wcopy(g_dir, la); wcat(g_dir, L"\\FotoBaski"); mkdirs(g_dir);
  wcopy(g_html, g_dir); wcat(g_html, L"\\index.html");
  if (!writeres(101, g_html) && !exists(g_html)) { MessageBoxW(0, L"Program dosyaları hazırlanamadı.", L"Fotoğraf Baskı Düzenleyici", 0x10); ExitProcess(1); }
  wcopy(g_prof, g_dir); wcat(g_prof, L"\\profil");
  fileurl(g_html, g_url);

  for (i = 0; kBrowsers[i]; i++) {
    DWORD k = ExpandEnvironmentStringsW(kBrowsers[i], g_cand, 1024);
    if (k && k < 1000 && exists(g_cand)) { found = 1; break; }
  }
  if (found) {
    wcopy(g_cmd, L"\""); wcat(g_cmd, g_cand); wcat(g_cmd, L"\" --app=\""); wcat(g_cmd, g_url);
    wcat(g_cmd, L"\" --user-data-dir=\""); wcat(g_cmd, g_prof);
    wcat(g_cmd, L"\" --window-size=1360,900 --no-first-run --no-default-browser-check");
    {
      STARTUPINFOW si; PROCESS_INFORMATION pi;
      zero(&si, sizeof si); zero(&pi, sizeof pi); si.cb = sizeof si;
      if (CreateProcessW(g_cand, g_cmd, 0, 0, 0, 0, 0, 0, &si, &pi)) { CloseHandle(pi.proc); CloseHandle(pi.thread); ExitProcess(0); }
    }
  }
  MessageBoxW(0, L"Chrome veya Edge bulunamadı. Program varsayılan tarayıcıda açılacak.\n\nEn iyi sonuç için Google Chrome ya da Microsoft Edge kurun (Windows 7 için sürüm 109 son desteklenen sürümdür).", L"Fotoğraf Baskı Düzenleyici", 0x40);
  ShellExecuteW(0, L"open", g_html, 0, 0, 1);
  ExitProcess(0);
}
