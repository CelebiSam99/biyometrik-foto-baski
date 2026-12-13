/* Windows SDK olmadan, yalnızca Windows 7'de bulunan DLL'lere bağlanan küçük çalışma zamanı bildirimleri. */
#pragma once
typedef __WCHAR_TYPE__ WCHAR;
typedef WCHAR *LPWSTR;
typedef const WCHAR *LPCWSTR;
typedef unsigned long DWORD;
typedef unsigned short WORD;
typedef unsigned char BYTE;
typedef unsigned int UINT;
typedef int BOOL;
typedef void *HANDLE;
typedef void *LPVOID;
typedef const void *LPCVOID;
typedef DWORD *LPDWORD;
typedef __SIZE_TYPE__ size_t;
#define WINAPI __stdcall
#define IMP __declspec(dllimport)
#define INVALID_ATTR 0xFFFFFFFFu
#define RT_RCDATA 10

typedef struct { DWORD cb; LPWSTR r1, desktop, title; DWORD x, y, xs, ys, xc, yc, fill, flags; WORD show, cbr2; BYTE *r2; HANDLE in, out, err; } STARTUPINFOW;
typedef struct { HANDLE proc, thread; DWORD pid, tid; } PROCESS_INFORMATION;

IMP DWORD WINAPI GetModuleFileNameW(HANDLE, LPWSTR, DWORD);
IMP DWORD WINAPI GetEnvironmentVariableW(LPCWSTR, LPWSTR, DWORD);
IMP DWORD WINAPI ExpandEnvironmentStringsW(LPCWSTR, LPWSTR, DWORD);
IMP DWORD WINAPI GetFileAttributesW(LPCWSTR);
IMP HANDLE WINAPI CreateFileW(LPCWSTR, DWORD, DWORD, void *, DWORD, DWORD, HANDLE);
IMP BOOL WINAPI WriteFile(HANDLE, LPCVOID, DWORD, LPDWORD, void *);
IMP BOOL WINAPI CloseHandle(HANDLE);
IMP BOOL WINAPI CreateDirectoryW(LPCWSTR, void *);
IMP BOOL WINAPI DeleteFileW(LPCWSTR);
IMP BOOL WINAPI CopyFileW(LPCWSTR, LPCWSTR, BOOL);
IMP HANDLE WINAPI FindResourceW(HANDLE, LPCWSTR, LPCWSTR);
IMP HANDLE WINAPI LoadResource(HANDLE, HANDLE);
IMP LPVOID WINAPI LockResource(HANDLE);
IMP DWORD WINAPI SizeofResource(HANDLE, HANDLE);
IMP HANDLE WINAPI GetModuleHandleW(LPCWSTR);
IMP BOOL WINAPI CreateProcessW(LPCWSTR, LPWSTR, void *, void *, BOOL, DWORD, void *, LPCWSTR, STARTUPINFOW *, PROCESS_INFORMATION *);
IMP DWORD WINAPI WaitForSingleObject(HANDLE, DWORD);
IMP BOOL WINAPI GetExitCodeProcess(HANDLE, LPDWORD);
IMP void WINAPI ExitProcess(UINT);
IMP LPWSTR WINAPI GetCommandLineW(void);
IMP int WINAPI WideCharToMultiByte(UINT, DWORD, LPCWSTR, int, char *, int, const char *, BOOL *);
IMP int WINAPI MessageBoxW(HANDLE, LPCWSTR, LPCWSTR, UINT);
IMP HANDLE WINAPI ShellExecuteW(HANDLE, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, int);

/* Derleyicinin ürettiği olası çağrılar için (CRT yok) */
void *memset(void *d, int c, size_t n);
void *memcpy(void *d, const void *s, size_t n);
void *memset(void *d, int c, size_t n) { BYTE *p = d; while (n--) *p++ = (BYTE)c; return d; }
void *memcpy(void *d, const void *s, size_t n) { BYTE *p = d; const BYTE *q = s; while (n--) *p++ = *q++; return d; }

static size_t wlen(LPCWSTR s) { size_t n = 0; while (s[n]) n++; return n; }
static void wcopy(LPWSTR d, LPCWSTR s) { while ((*d++ = *s++)) {} }
static void wcat(LPWSTR d, LPCWSTR s) { wcopy(d + wlen(d), s); }
static WCHAR wlow(WCHAR c) { return (c >= 'A' && c <= 'Z') ? (WCHAR)(c + 32) : c; }
static int wieq(LPCWSTR a, LPCWSTR b) { while (*a && wlow(*a) == wlow(*b)) { a++; b++; } return wlow(*a) == wlow(*b); }
static int wieqn(LPCWSTR a, LPCWSTR b, size_t n) { while (n-- && *b) { if (wlow(*a) != wlow(*b)) return 0; a++; b++; } return 1; }
static void zero(void *p, size_t n) { BYTE *b = p; while (n--) *b++ = 0; }
static int exists(LPCWSTR p) { return GetFileAttributesW(p) != INVALID_ATTR; }

static void mkdirs(LPCWSTR path) {
  static WCHAR t[1024]; size_t n = wlen(path), i;
  if (n >= 1000) return;
  wcopy(t, path);
  for (i = 3; i < n; i++) if (t[i] == '\\') { t[i] = 0; CreateDirectoryW(t, 0); t[i] = '\\'; }
  CreateDirectoryW(t, 0);
}

/* Kaynak (RCDATA) verisini dosyaya yazar. */
static int writeres(unsigned id, LPCWSTR path) {
  HANDLE h = GetModuleHandleW(0);
  HANDLE r = FindResourceW(h, (LPCWSTR)(__SIZE_TYPE__)id, (LPCWSTR)(__SIZE_TYPE__)RT_RCDATA);
  HANDLE g, f; const void *p; DWORD sz, w = 0; int ok;
  if (!r) return 0;
  g = LoadResource(h, r); p = LockResource(g); sz = SizeofResource(h, r);
  f = CreateFileW(path, 0x40000000, 1, 0, 2, 0x80, 0);
  if (f == (HANDLE)(__SIZE_TYPE__)-1) return 0;
  ok = WriteFile(f, p, sz, &w, 0) && w == sz;
  CloseHandle(f);
  return ok;
}

/* Gizli pencerede süreç başlatır; waitms>0 ise bekler ve çıkış kodunu döndürür. */
static DWORD run(LPWSTR cmd, DWORD waitms) {
  STARTUPINFOW si; PROCESS_INFORMATION pi; DWORD code = 0;
  zero(&si, sizeof si); zero(&pi, sizeof pi);
  si.cb = sizeof si; si.flags = 1; si.show = 0;
  if (!CreateProcessW(0, cmd, 0, 0, 0, 0x08000000, 0, 0, &si, &pi)) return 0xFFFFFFFFu;
  if (waitms) { WaitForSingleObject(pi.proc, waitms); GetExitCodeProcess(pi.proc, &code); }
  CloseHandle(pi.proc); CloseHandle(pi.thread);
  return code;
}
