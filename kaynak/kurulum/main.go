// Biyometrik Fotoğraf Baskı Düzenleyici için kurulum sihirbazı.
// Pencere, Windows'ta bulunan Edge/Chrome'un uygulama modunda açılır. Yönetici izni gerekmez,
// program bu kullanıcının klasörüne (%LocalAppData%\Programs) kurulur.
package main

import (
	"bytes"
	"compress/gzip"
	"crypto/rand"
	_ "embed"
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"net"
	"net/http"
	"os"
	"os/exec"
	"path/filepath"
	"runtime"
	"strings"
	"sync/atomic"
	"time"
)

const (
	appTitle   = "Biyometrik Fotoğraf Baskı Düzenleyici"
	appVersion = "1.0.0"
	publisher  = "Samed ÇELEBİ"
	exeName    = "FotoBaski.exe"
	unName     = "Kaldir.exe"
	dirName    = "FotoBaski"
	regKey     = `HKCU\Software\Microsoft\Windows\CurrentVersion\Uninstall\FotoBaskiDuzenleyici`
	lnkName    = "Fotoğraf Baskı Düzenleyici.lnk"
)

//go:embed payload/FotoBaski.exe.gz
var payloadGz []byte

//go:embed wizard.html
var wizardHTML string

var (
	token         string
	lastPing      atomic.Int64
	installedExe  string
	uninstallMode bool
	uninstallDir  string
	removed       atomic.Bool
)

/* ---------- Yardımcılar ---------- */

func fileExists(p string) bool { _, err := os.Stat(p); return err == nil }

func cacheRoot() string {
	c, err := os.UserCacheDir()
	if err != nil || c == "" {
		c = os.TempDir()
	}
	return filepath.Join(c, dirName)
}

func defaultDir() string {
	base := os.Getenv("LocalAppData")
	if base == "" {
		h, _ := os.UserHomeDir()
		base = filepath.Join(h, "AppData", "Local")
	}
	return filepath.Join(base, "Programs", dirName)
}

func q(s string) string { return strings.ReplaceAll(s, "'", "''") }

func runHidden(name string, args ...string) error {
	c := exec.Command(name, args...)
	hide(c)
	out, err := c.CombinedOutput()
	if err != nil {
		return fmt.Errorf("%s: %v %s", name, err, strings.TrimSpace(string(out)))
	}
	return nil
}

func powershell(script string) error {
	return runHidden("powershell.exe", "-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass", "-Command", script)
}

/* ---------- Kurulum ---------- */

func createShortcuts(exe, dir string, desktop, menu bool) error {
	if runtime.GOOS != "windows" || (!desktop && !menu) {
		return nil
	}
	var sb strings.Builder
	sb.WriteString("$ErrorActionPreference='Stop';$w=New-Object -ComObject WScript.Shell;")
	sb.WriteString("function L($p){$s=$w.CreateShortcut($p);$s.TargetPath='" + q(exe) + "';$s.WorkingDirectory='" + q(dir) +
		"';$s.IconLocation='" + q(exe) + ",0';$s.Description='" + q(appTitle) + "';$s.Save()};")
	if desktop {
		sb.WriteString("L (Join-Path ([Environment]::GetFolderPath('Desktop')) '" + q(lnkName) + "');")
	}
	if menu {
		sb.WriteString("L (Join-Path ([Environment]::GetFolderPath('Programs')) '" + q(lnkName) + "');")
	}
	return powershell(sb.String())
}

func removeShortcuts() {
	if runtime.GOOS != "windows" {
		return
	}
	_ = powershell("foreach($f in 'Desktop','Programs'){Remove-Item -LiteralPath (Join-Path ([Environment]::GetFolderPath($f)) '" + q(lnkName) + "') -Force -ErrorAction SilentlyContinue}")
}

func writeUninstallInfo(dir, exe string) error {
	if runtime.GOOS != "windows" {
		return nil
	}
	un := filepath.Join(dir, unName)
	vals := [][3]string{
		{"DisplayName", appTitle, "REG_SZ"},
		{"DisplayVersion", appVersion, "REG_SZ"},
		{"Publisher", publisher, "REG_SZ"},
		{"InstallLocation", dir, "REG_SZ"},
		{"DisplayIcon", exe, "REG_SZ"},
		{"UninstallString", `"` + un + `" /uninstall`, "REG_SZ"},
		{"NoModify", "1", "REG_DWORD"},
		{"NoRepair", "1", "REG_DWORD"},
	}
	for _, v := range vals {
		if err := runHidden("reg", "add", regKey, "/v", v[0], "/t", v[2], "/d", v[1], "/f"); err != nil {
			return err
		}
	}
	return nil
}

// doInstall dosyaları kopyalar, kaldırıcıyı, kısayolları ve kayıt defteri girdisini oluşturur.
func doInstall(dir string, desktop, menu bool) (finalDir, warning string, err error) {
	dir = filepath.Clean(strings.TrimSpace(strings.Trim(dir, `"`)))
	if dir == "" || dir == "." || !filepath.IsAbs(dir) {
		return "", "", errors.New("Geçerli bir klasör yolu gir. Örnek: C:\\Programlar\\FotoBaski")
	}
	if filepath.Dir(dir) == dir {
		return "", "", errors.New("Sürücünün kök klasörüne kurulamaz. Bir alt klasör seç.")
	}
	// Dolu bir klasör seçildiyse, başka dosyalara karışmamak için alt klasör aç.
	if ents, e := os.ReadDir(dir); e == nil && len(ents) > 0 && !fileExists(filepath.Join(dir, exeName)) {
		dir = filepath.Join(dir, dirName)
	}
	if err := os.MkdirAll(dir, 0o755); err != nil {
		return "", "", fmt.Errorf("Klasör oluşturulamadı: %v", err)
	}
	gz, err := gzip.NewReader(bytes.NewReader(payloadGz))
	if err != nil {
		return "", "", err
	}
	data, err := io.ReadAll(gz)
	if err != nil {
		return "", "", err
	}
	exe := filepath.Join(dir, exeName)
	if err := os.WriteFile(exe, data, 0o755); err != nil {
		return "", "", fmt.Errorf("Program dosyası yazılamadı. Program açıksa kapatıp tekrar dene. (%v)", err)
	}
	var warns []string
	self, _ := os.Executable()
	un := filepath.Join(dir, unName)
	if !strings.EqualFold(self, un) {
		if b, e := os.ReadFile(self); e == nil {
			if e := os.WriteFile(un, b, 0o755); e != nil {
				warns = append(warns, "Kaldırıcı yazılamadı: "+e.Error())
			}
		}
	}
	if e := writeUninstallInfo(dir, exe); e != nil {
		warns = append(warns, "Programlar listesine eklenemedi: "+e.Error())
	}
	if e := createShortcuts(exe, dir, desktop, menu); e != nil {
		warns = append(warns, "Kısayollar oluşturulamadı: "+e.Error())
	}
	installedExe = exe
	return dir, strings.Join(warns, " "), nil
}

/* ---------- Kaldırma ---------- */

func doUninstall() {
	removeShortcuts()
	if runtime.GOOS == "windows" {
		_ = runHidden("reg", "delete", regKey, "/f")
	}
	_ = os.Remove(filepath.Join(uninstallDir, exeName))
	removed.Store(true)
}

// Kaldırıcı kendi dosyasını çalışırken silemez; çıkış sonrası gecikmeli temizlik yapılır.
func scheduleCleanup() {
	dir, prof := uninstallDir, cacheRoot()
	if runtime.GOOS != "windows" {
		_ = os.Remove(filepath.Join(dir, unName))
		_ = os.Remove(dir)
		_ = os.RemoveAll(prof)
		return
	}
	line := `cmd.exe /c ping -n 6 127.0.0.1 >nul & del /f /q "` + filepath.Join(dir, unName) + `" & rmdir "` + dir + `" & rmdir /s /q "` + prof + `"`
	if c := rawCmd(line); c != nil {
		_ = c.Start()
	}
}

func finish(code int) {
	if removed.Load() {
		scheduleCleanup()
	}
	os.Exit(code)
}

/* ---------- Tarayıcı penceresi ---------- */

func browserCandidates() []string {
	switch runtime.GOOS {
	case "windows":
		pf, pf86, pf64, la := os.Getenv("ProgramFiles"), os.Getenv("ProgramFiles(x86)"), os.Getenv("ProgramW6432"), os.Getenv("LocalAppData")
		var c []string
		for _, b := range []string{pf86, pf, pf64} {
			if b != "" {
				c = append(c, filepath.Join(b, "Microsoft", "Edge", "Application", "msedge.exe"))
			}
		}
		for _, b := range []string{pf, pf64, pf86, la} {
			if b != "" {
				c = append(c, filepath.Join(b, "Google", "Chrome", "Application", "chrome.exe"))
			}
		}
		return c
	case "darwin":
		return []string{"/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", "/Applications/Microsoft Edge.app/Contents/MacOS/Microsoft Edge"}
	default:
		return []string{"/usr/bin/google-chrome", "/usr/bin/chromium", "/usr/bin/chromium-browser", "/usr/bin/microsoft-edge"}
	}
}

func launchWindow(url string) *exec.Cmd {
	if os.Getenv("FOTOBASKI_NOBROWSER") != "" {
		return nil
	}
	profile := filepath.Join(cacheRoot(), "kurulum-profil")
	for _, exe := range browserCandidates() {
		if !fileExists(exe) {
			continue
		}
		cmd := exec.Command(exe, "--app="+url, "--user-data-dir="+profile, "--window-size=800,600", "--no-first-run", "--no-default-browser-check")
		if err := cmd.Start(); err == nil {
			return cmd
		}
	}
	return nil
}

func openDefault(url string) {
	var cmd *exec.Cmd
	switch runtime.GOOS {
	case "windows":
		cmd = exec.Command("rundll32", "url.dll,FileProtocolHandler", url)
	case "darwin":
		cmd = exec.Command("open", url)
	default:
		cmd = exec.Command("xdg-open", url)
	}
	_ = cmd.Start()
}

/* ---------- Sunucu ---------- */

func writeJSON(w http.ResponseWriter, v any) {
	w.Header().Set("Content-Type", "application/json; charset=utf-8")
	w.Header().Set("Cache-Control", "no-store")
	_ = json.NewEncoder(w).Encode(v)
}

func hostOK(r *http.Request) bool { return strings.HasPrefix(r.Host, "127.0.0.1:") }

func guard(h http.HandlerFunc) http.HandlerFunc {
	return func(w http.ResponseWriter, r *http.Request) {
		if !hostOK(r) || r.Header.Get("X-Token") != token {
			http.Error(w, "yasak", http.StatusForbidden)
			return
		}
		h(w, r)
	}
}

func serve(ln net.Listener) {
	page := strings.Replace(wizardHTML, "__TOKEN__", token, 1)
	mux := http.NewServeMux()
	mux.HandleFunc("/", func(w http.ResponseWriter, r *http.Request) {
		if r.URL.Path != "/" || !hostOK(r) {
			http.NotFound(w, r)
			return
		}
		w.Header().Set("Content-Type", "text/html; charset=utf-8")
		w.Header().Set("Cache-Control", "no-store")
		_, _ = w.Write([]byte(page))
	})
	mux.HandleFunc("/__ping", func(w http.ResponseWriter, r *http.Request) {
		lastPing.Store(time.Now().UnixNano())
		w.WriteHeader(http.StatusNoContent)
	})
	mux.HandleFunc("/api/info", guard(func(w http.ResponseWriter, r *http.Request) {
		mode := "install"
		if uninstallMode {
			mode = "uninstall"
		}
		writeJSON(w, map[string]any{"title": appTitle, "version": appVersion, "publisher": publisher,
			"defaultDir": defaultDir(), "mode": mode, "arch": runtime.GOARCH})
	}))
	mux.HandleFunc("/api/install", guard(func(w http.ResponseWriter, r *http.Request) {
		var in struct {
			Dir     string `json:"dir"`
			Desktop bool   `json:"desktop"`
			Menu    bool   `json:"menu"`
		}
		if err := json.NewDecoder(io.LimitReader(r.Body, 1<<16)).Decode(&in); err != nil || uninstallMode {
			writeJSON(w, map[string]any{"ok": false, "error": "Geçersiz istek."})
			return
		}
		dir, warn, err := doInstall(in.Dir, in.Desktop, in.Menu)
		if err != nil {
			writeJSON(w, map[string]any{"ok": false, "error": err.Error()})
			return
		}
		writeJSON(w, map[string]any{"ok": true, "dir": dir, "warning": warn})
	}))
	mux.HandleFunc("/api/launch", guard(func(w http.ResponseWriter, r *http.Request) {
		if installedExe != "" {
			c := exec.Command(installedExe)
			c.Dir = filepath.Dir(installedExe)
			_ = c.Start()
		}
		writeJSON(w, map[string]any{"ok": true})
	}))
	mux.HandleFunc("/api/uninstall", guard(func(w http.ResponseWriter, r *http.Request) {
		if !uninstallMode {
			writeJSON(w, map[string]any{"ok": false, "error": "Kaldırma modunda değil."})
			return
		}
		doUninstall()
		writeJSON(w, map[string]any{"ok": true})
	}))
	mux.HandleFunc("/api/quit", guard(func(w http.ResponseWriter, r *http.Request) {
		writeJSON(w, map[string]any{"ok": true})
		go func() { time.Sleep(300 * time.Millisecond); finish(0) }()
	}))
	_ = http.Serve(ln, mux)
}

/* ---------- Başlangıç ---------- */

func main() {
	exePath, _ := os.Executable()
	args := os.Args[1:]
	has := func(n string) bool {
		for _, a := range args {
			if strings.EqualFold(a, n) {
				return true
			}
		}
		return false
	}
	dirArg := ""
	for _, a := range args {
		if len(a) > 3 && strings.EqualFold(a[:3], "/d=") {
			dirArg = a[3:]
		}
	}
	// Kaldırma modu yalnızca program klasöründeki Kaldir.exe ile açılır.
	if strings.EqualFold(filepath.Base(exePath), unName) && fileExists(filepath.Join(filepath.Dir(exePath), exeName)) {
		uninstallMode = true
		uninstallDir = filepath.Dir(exePath)
	}

	if has("/s") || has("/silent") {
		if uninstallMode {
			doUninstall()
			finish(0)
		}
		if dirArg == "" {
			dirArg = defaultDir()
		}
		if _, _, err := doInstall(dirArg, true, true); err != nil {
			os.Exit(1)
		}
		os.Exit(0)
	}

	ln, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		os.Exit(1)
	}
	b := make([]byte, 16)
	_, _ = rand.Read(b)
	token = hex.EncodeToString(b)
	url := "http://" + ln.Addr().String() + "/"
	if os.Getenv("FOTOBASKI_PRINTURL") != "" {
		fmt.Println(url)
	}
	go serve(ln)

	start := time.Now()
	lastPing.Store(start.Add(30 * time.Second).UnixNano())
	idle := 150 * time.Second
	done := make(chan struct{})
	if cmd := launchWindow(url); cmd != nil {
		go func() {
			_ = cmd.Wait()
			if time.Since(start) > 4*time.Second {
				close(done)
			}
		}()
	} else if os.Getenv("FOTOBASKI_NOBROWSER") == "" {
		openDefault(url)
	}
	tick := time.NewTicker(2 * time.Second)
	defer tick.Stop()
	for {
		select {
		case <-done:
			finish(0)
		case <-tick.C:
			if time.Since(time.Unix(0, lastPing.Load())) > idle {
				finish(0)
			}
		}
	}
}
