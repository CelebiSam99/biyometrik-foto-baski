// Biyometrik Fotoğraf Baskı Düzenleyici: HTML arayüzünü gömen, uygulama penceresinde açan başlatıcı.
package main

import (
	_ "embed"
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

//go:embed index.html
var page string

// Sayfa açıkken 2 sn'de bir buraya haber verir; pencere kapanırsa uygulama da kapanır.
const beat = `<script>(function(){function p(){fetch('/__ping',{cache:'no-store'}).catch(function(){})}p();setInterval(p,2000)})();</script>`

var lastPing atomic.Int64

func browserCandidates() []string {
	switch runtime.GOOS {
	case "windows":
		pf, pf86, la := os.Getenv("ProgramFiles"), os.Getenv("ProgramFiles(x86)"), os.Getenv("LocalAppData")
		pf64 := os.Getenv("ProgramW6432")
		var c []string
		for _, base := range []string{pf86, pf, pf64} {
			if base != "" {
				c = append(c, filepath.Join(base, "Microsoft", "Edge", "Application", "msedge.exe"))
			}
		}
		for _, base := range []string{pf, pf64, pf86, la} {
			if base != "" {
				c = append(c, filepath.Join(base, "Google", "Chrome", "Application", "chrome.exe"))
			}
		}
		return c
	case "darwin":
		return []string{"/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", "/Applications/Microsoft Edge.app/Contents/MacOS/Microsoft Edge"}
	default:
		return []string{"/usr/bin/google-chrome", "/usr/bin/chromium", "/usr/bin/chromium-browser", "/usr/bin/microsoft-edge"}
	}
}

func launchApp(url string) *exec.Cmd {
	cache, err := os.UserCacheDir()
	if err != nil {
		cache = os.TempDir()
	}
	profile := filepath.Join(cache, "FotoBaski", "profil")
	for _, exe := range browserCandidates() {
		if _, err := os.Stat(exe); err != nil {
			continue
		}
		cmd := exec.Command(exe,
			"--app="+url,
			"--user-data-dir="+profile,
			"--window-size=1360,900",
			"--no-first-run",
			"--no-default-browser-check",
		)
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

func main() {
	ln, err := net.Listen("tcp", "127.0.0.1:47831") // sabit port: tarayıcı depolaması (ayarlar) korunur
	if err != nil {
		ln, err = net.Listen("tcp", "127.0.0.1:0")
	}
	if err != nil {
		os.Exit(1)
	}
	url := "http://" + ln.Addr().String() + "/"
	html := strings.Replace(page, "</body>", beat+"</body>", 1)

	mux := http.NewServeMux()
	mux.HandleFunc("/__ping", func(w http.ResponseWriter, r *http.Request) {
		lastPing.Store(time.Now().UnixNano())
		w.WriteHeader(http.StatusNoContent)
	})
	mux.HandleFunc("/", func(w http.ResponseWriter, r *http.Request) {
		if r.URL.Path != "/" {
			http.NotFound(w, r)
			return
		}
		w.Header().Set("Content-Type", "text/html; charset=utf-8")
		w.Header().Set("Cache-Control", "no-store")
		_, _ = w.Write([]byte(html))
	})
	go func() { _ = http.Serve(ln, mux) }()

	start := time.Now()
	lastPing.Store(start.Add(30 * time.Second).UnixNano()) // ilk açılış için ek süre
	// Simge durumundaki pencerede tarayıcı zamanlayıcıları yavaşlar, bu yüzden bekleme uzun tutulur.
	idle := 150 * time.Second
	if v, err := time.ParseDuration(os.Getenv("FOTOBASKI_IDLE")); err == nil && v > 0 {
		idle = v
	}

	done := make(chan struct{})
	if cmd := launchApp(url); cmd != nil {
		go func() {
			_ = cmd.Wait()
			// Tarayıcı hemen bırakıp başka bir sürece devrettiyse nabız kontrolüne güven.
			if time.Since(start) > 4*time.Second {
				close(done)
			}
		}()
	} else {
		openDefault(url)
	}

	tick := time.NewTicker(2 * time.Second)
	defer tick.Stop()
	for {
		select {
		case <-done:
			return
		case <-tick.C:
			if time.Since(time.Unix(0, lastPing.Load())) > idle {
				return
			}
		}
	}
}
