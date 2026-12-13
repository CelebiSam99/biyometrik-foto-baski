# Biyometrik Fotoğraf Baskı Düzenleyici

Fotoğrafı yükle, biyometrik orana kırp, kâğıda diz ve kaliteden kayıp olmadan yazdır.

**[▶ Canlı uygulamayı tarayıcıda aç](https://celebisam99.github.io/biyometrik-foto-baski/)**  ·  **[⬇ Son sürümü indir](https://github.com/CelebiSam99/biyometrik-foto-baski/releases/latest)**

![Uygulama ekranı](docs/ekran.png)

## İndirme

| Sistem | Dosya |
|---|---|
| Windows 10/11, 64 bit | [FotoBaski-Kurulum-x64.exe](https://github.com/CelebiSam99/biyometrik-foto-baski/releases/latest/download/FotoBaski-Kurulum-x64.exe) |
| Windows 10/11, 32 bit | [FotoBaski-Kurulum-x86.exe](https://github.com/CelebiSam99/biyometrik-foto-baski/releases/latest/download/FotoBaski-Kurulum-x86.exe) |
| Windows 7, 64 bit | [FotoBaski-Kurulum-Win7-x64.exe](https://github.com/CelebiSam99/biyometrik-foto-baski/releases/latest/download/FotoBaski-Kurulum-Win7-x64.exe) |
| Windows 7, 32 bit | [FotoBaski-Kurulum-Win7-x86.exe](https://github.com/CelebiSam99/biyometrik-foto-baski/releases/latest/download/FotoBaski-Kurulum-Win7-x86.exe) |
| Kurulumsuz exe'ler, HTML, SHA256 | [FotoBaski-Diger-Dosyalar.zip](https://github.com/CelebiSam99/biyometrik-foto-baski/releases/latest/download/FotoBaski-Diger-Dosyalar.zip) |

Kurulumlar dijital imzalı değildir; Windows "bilinmeyen yayıncı" uyarısı gösterebilir. Dosyaları `SHA256SUMS.txt` ile doğrulayabilirsin. Uygulama internetsiz çalışır (yalnız otomatik yüz/göz bulma modeli ilk kullanımda indirilir).

## Özellikler

- Biyometrik orana kilitli kırpma, hazır ölçüler ve özel ölçü; kılavuzlar: baş ovali, göz hizası, insan silueti, altın oran, üçler kuralı, hizalama ızgarası
- **Eğim düzeltme:** çubuk, 90° döndürme, "Gözleri hizala" aracı, otomatik düzeltme
- Yüzü otomatik ortalama
- Arka planı silme ve yeni renkle değiştirme (fırça ve büyüteçle düzeltme)
- Dik + yatay karışık yerleşim ile en az ölü alan; kâğıt boyutu, aralık, kenar, adet
- Fotoğraf çerçevesi (kalınlık, renk), noktalı kesim çizgisi ve makas simgesi
- Farklı kişilerin fotoğraflarını aynı sayfaya dizme
- Işık/renk ayarı, aynalama, fotoğraf altı yazı, uygunluk kontrolü
- Ayarları hatırlama
- PNG (DPI bilgili) ve PDF çıktısı, 200–600 DPI

## Kaynak ve derleme

- `docs/index.html`: tüm uygulama tek dosya (GitHub Pages bunu yayınlar)
- `kaynak/fotobaski-app`: Go ile Windows başlatıcı (Edge/Chrome `--app`)
- `kaynak/kurulum`: Go ile kurulum sihirbazı
- `kaynak/win7`: Windows 7 için C ile yazılmış başlatıcı ve kurulum

```bash
# Windows 10/11 uygulaması (Go 1.24, yalnız standart kütüphane)
cp docs/index.html kaynak/fotobaski-app/index.html
cd kaynak/fotobaski-app
GOOS=windows GOARCH=amd64 CGO_ENABLED=0 go build -trimpath -ldflags "-s -w -H=windowsgui" -o FotoBaski.exe .
```

---
Samed ÇELEBİ tarafından yapılmıştır.
