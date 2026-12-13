#!/bin/sh
# Windows 7 uyumlu başlatıcı ve kurulum programı (Go yok, yalnızca Windows'un kendi DLL'leri)
set -e
cd "$(dirname "$0")"
mkdir -p out obj
cp ../biyometrik-foto-baski.html index.html

# İçe aktarma kütüphaneleri
mkdef() { # $1=mimari(x86|x64) 
  for dll in kernel32 user32 shell32; do
    echo "LIBRARY $dll.dll" > obj/$dll.def; echo "EXPORTS" >> obj/$dll.def
  done
  if [ "$1" = x86 ]; then
    cat >> obj/kernel32.def <<'D'
GetModuleFileNameW@12
GetEnvironmentVariableW@12
ExpandEnvironmentStringsW@12
GetFileAttributesW@4
CreateFileW@28
WriteFile@20
CloseHandle@4
CreateDirectoryW@8
DeleteFileW@4
CopyFileW@12
FindResourceW@12
LoadResource@8
LockResource@4
SizeofResource@8
GetModuleHandleW@4
CreateProcessW@40
WaitForSingleObject@8
GetExitCodeProcess@8
ExitProcess@4
GetCommandLineW@0
WideCharToMultiByte@32
D
    echo "MessageBoxW@16" >> obj/user32.def
    echo "ShellExecuteW@24" >> obj/shell32.def
  else
    for f in GetModuleFileNameW GetEnvironmentVariableW ExpandEnvironmentStringsW GetFileAttributesW CreateFileW WriteFile CloseHandle CreateDirectoryW DeleteFileW CopyFileW FindResourceW LoadResource LockResource SizeofResource GetModuleHandleW CreateProcessW WaitForSingleObject GetExitCodeProcess ExitProcess GetCommandLineW WideCharToMultiByte; do echo $f >> obj/kernel32.def; done
    echo "MessageBoxW" >> obj/user32.def
    echo "ShellExecuteW" >> obj/shell32.def
  fi
}

build() { # $1=x86|x64
  A=$1
  if [ $A = x86 ]; then T=i686-pc-windows-msvc; M=i386; LM=x86; else T=x86_64-pc-windows-msvc; M=i386:x86-64; LM=x64; fi
  mkdef $A
  for dll in kernel32 user32 shell32; do
    llvm-dlltool -m $M -k -d obj/$dll.def -l obj/$dll-$A.lib
  done
  CF="--target=$T -Os -ffreestanding -fno-builtin -fno-stack-protector -fno-ident -fno-asynchronous-unwind-tables -fno-exceptions -Wall -Wno-unused-function"
  LF="/nodefaultlib /entry:Start /subsystem:windows,6.1 /machine:$LM /safeseh:no /opt:ref /opt:icf obj/kernel32-$A.lib obj/user32-$A.lib obj/shell32-$A.lib"
  clang $CF -c launcher.c -o obj/launcher-$A.obj
  clang $CF -c setup.c -o obj/setup-$A.obj
  # Başlatıcı
  cat > obj/launcher.rc <<RC
1 ICON "../app.ico"
1 24 "../app.manifest"
101 RCDATA "../index.html"
1 VERSIONINFO
FILEVERSION 1,0,0,0
PRODUCTVERSION 1,0,0,0
FILEOS 0x40004
FILETYPE 1
{
  BLOCK "StringFileInfo" { BLOCK "041F04B0" {
    VALUE "CompanyName", "Samed ÇELEBİ"
    VALUE "FileDescription", "Biyometrik Fotoğraf Baskı Düzenleyici"
    VALUE "FileVersion", "1.0.0.0"
    VALUE "InternalName", "FotoBaski"
    VALUE "OriginalFilename", "FotoBaski.exe"
    VALUE "ProductName", "Biyometrik Fotoğraf Baskı Düzenleyici"
    VALUE "ProductVersion", "1.0.0.0"
    VALUE "LegalCopyright", "Samed ÇELEBİ" } }
  BLOCK "VarFileInfo" { VALUE "Translation", 0x041F, 0x04B0 }
}
RC
  llvm-rc /C 65001 /FO obj/launcher-$A.res obj/launcher.rc
  llvm-cvtres /machine:$LM /out:obj/launcher-res-$A.obj obj/launcher-$A.res
  lld-link $LF /out:out/FotoBaski-Win7-$A.exe obj/launcher-$A.obj obj/launcher-res-$A.obj
  # Kurulum programı (başlatıcıyı kaynak olarak içerir)
  cp out/FotoBaski-Win7-$A.exe obj/payload-$A.exe
  sed 's/OriginalFilename", "FotoBaski.exe"/OriginalFilename", "FotoBaski-Kurulum.exe"/; s/Biyometrik Fotoğraf Baskı Düzenleyici"$/&/; s/"FileDescription", "Biyometrik Fotoğraf Baskı Düzenleyici"/"FileDescription", "Biyometrik Fotoğraf Baskı Düzenleyici Kurulumu"/; s|101 RCDATA "../index.html"|201 RCDATA "payload-'$A'.exe"|' obj/launcher.rc > obj/setup.rc
  llvm-rc /C 65001 /FO obj/setup-$A.res obj/setup.rc
  llvm-cvtres /machine:$LM /out:obj/setup-res-$A.obj obj/setup-$A.res
  lld-link $LF /out:out/FotoBaski-Kurulum-Win7-$A.exe obj/setup-$A.obj obj/setup-res-$A.obj
}
build x86
build x64
ls -la out
