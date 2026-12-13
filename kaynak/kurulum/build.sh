#!/bin/sh
set -e
cd "$(dirname "$0")"
mkdir -p out
for a in amd64 386; do
  gzip -9 -c ../fotobaski-app/out/FotoBaski_$a.exe > payload/FotoBaski.exe.gz
  GOOS=windows GOARCH=$a CGO_ENABLED=0 go build -trimpath -ldflags "-s -w -H=windowsgui" -o out/FotoBaski-Kurulum-$( [ $a = amd64 ] && echo x64 || echo x86 ).exe .
done
