@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Kullanim:
rem   build            surum derlemesi    build\isin.exe
rem   build ciz ...    surumu derler, dusuk oncelikle calistirir; ... isin.exe'nin girdileri
rem   build final SAHNE  sarnic, kapadokya ya da domino; tam kalite: build\SAHNE.bmp.
rem                    Molalarla 8-9 dk surer; yarida kalirsa ayni komut surdurur
rem   build debug      gdb + UBSan + assert   build\isin_debug.exe
rem   build test       testleri derler ve calistirir
rem   build olcum      BVH hiz olcumu, 40 sn kadar surer
rem   build gurultu    path tracing gurultu ve sekme olcumu, 6 sn kadar surer
rem   build hizlanma   1-4 is parcacigi hiz olcumu, 15 sn kadar surer
rem   build veri       sitedeki 3B sahnelerin verisi, 2-3 dk; Python 3 ister
rem   build temizle    build klasorunu siler
rem
rem Bu dosya bilerek ASCII: cmd.exe Turkce karakterleri kod sayfasina gore bozuyor.

rem Betik hangi klasorden cagrilirsa cagrilsin goreli yollar calissin.
cd /d "%~dp0"

rem gcc PATH'te degil. Yalnizca bu betigin omru boyunca ekleniyor ki
rem gcc'nin cagirdigi as/ld de bulunsun ve sistem PATH'i degismesin.
set "MINGW=C:\Program Files\CodeBlocks\MinGW\bin"
set "CC=%MINGW%\gcc.exe"
set "PATH=%MINGW%;%PATH%"

if not exist "%CC%" (
    echo HATA: gcc bulunamadi: "%CC%"
    exit /b 1
)

rem -static: libgomp ve winpthread exe'nin icine girer. Yoksa exe, PATH'te olmayan
rem MinGW klasorundeki DLL'leri arar ve bu betigin disinda hic acilmazdi.
set "ORTAK=-std=c17 -Wall -Wextra -Wshadow -Wconversion -fopenmp -static"
set "SURUM=%ORTAK% -O2"
set "HATAAYIKLA=%ORTAK% -g -O0 -fsanitize=undefined -fsanitize-trap=undefined"

set "HEDEF=%~1"
if "%HEDEF%"=="" set "HEDEF=surum"

if /i "%HEDEF%"=="temizle" (
    if exist build rmdir /s /q build
    exit /b 0
)

if not exist build mkdir build

rem Yeni bir src\*.c eklendiginde betige dokunmak gerekmesin.
rem main.c ayri: testlerin kendi main'i var, iki main baglanamaz.
set "MODULLER="
for %%f in (src\*.c) do (
    if /i not "%%~nxf"=="main.c" set "MODULLER=!MODULLER! %%f"
)

if /i "%HEDEF%"=="surum" (
    "%CC%" %SURUM% src\main.c %MODULLER% -o build\isin.exe || exit /b 1
    echo Tamam: build\isin.exe
    exit /b 0
)

if /i "%HEDEF%"=="ciz" (
    "%CC%" %SURUM% src\main.c %MODULLER% -o build\isin.exe || exit /b 1
    start "" /b /wait /low build\isin.exe %2 %3 %4 %5 %6 %7 %8 %9
    exit /b !errorlevel!
)

if /i "%HEDEF%"=="debug" (
    "%CC%" %HATAAYIKLA% src\main.c %MODULLER% -o build\isin_debug.exe || exit /b 1
    echo Tamam: build\isin_debug.exe
    exit /b 0
)

if /i "%HEDEF%"=="olcum" (
    "%CC%" %SURUM% -Isrc test\olcum_bvh.c %MODULLER% -o build\olcum_bvh.exe || exit /b 1
    build\olcum_bvh.exe %~2
    exit /b !errorlevel!
)

if /i "%HEDEF%"=="gurultu" (
    "%CC%" %SURUM% -Isrc test\olcum_gurultu.c %MODULLER% -o build\olcum_gurultu.exe || exit /b 1
    build\olcum_gurultu.exe
    exit /b !errorlevel!
)

if /i "%HEDEF%"=="hizlanma" (
    "%CC%" %SURUM% -Isrc test\olcum_omp.c %MODULLER% -o build\olcum_omp.exe || exit /b 1
    build\olcum_omp.exe
    exit /b !errorlevel!
)

if /i "%HEDEF%"=="final" goto final
if /i "%HEDEF%"=="veri" goto veri
if /i "%HEDEF%"=="test" goto test

echo HATA: bilinmeyen hedef "%HEDEF%". Secenekler: ciz, final, debug, test, olcum, gurultu, hizlanma, veri, temizle.
exit /b 1

:final
set "SAHNE=%~2"
if "%SAHNE%"=="" (
    echo HATA: sahne adi eksik. Ornek: build final sarnic
    exit /b 1
)
"%CC%" %SURUM% src\main.c %MODULLER% -o build\isin.exe || exit /b 1
:final_parca
rem Her calismada 135 satir: 1080 satir 8 parcaya bolunuyor. Dizustu parcalar
rem arasinda soguyor, kapanirsa da en cok birkac saniyelik is kayboluyor.
start "" /b /wait /low build\isin.exe "build\%SAHNE%.bmp" 1920 1080 16 yol 4 "%SAHNE%" 135
if not "!errorlevel!"=="3" exit /b !errorlevel!
rem timeout komutu klavye bagli degilken calismiyor; ping 20 saniye bekletir.
ping -n 21 127.0.0.1 >nul
goto final_parca

:veri
rem site_verisi.c iki sahnenin kaynagini icine aliyor; ayni moduller bir daha baglanmasin.
set "MODULLER=!MODULLER: src\sarnic.c=!"
set "MODULLER=!MODULLER: src\kapadokya.c=!"
"%CC%" %SURUM% -Isrc araclar\site_verisi.c %MODULLER% -o build\site_verisi.exe || exit /b 1
rem Dort parca, aralarinda soguma molasi.
for %%s in ("sarnic" "domino pano" "kapadokya pano" "kapadokya") do (
    start "" /b /wait /low build\site_verisi.exe %%~s || exit /b 1
    ping -n 21 127.0.0.1 >nul
)
python araclar\veri_sikistir.py
exit /b !errorlevel!

:test
rem Moduller her test icin bastan degil, bir kez derleniyor; testler yalnizca baglaniyor.
if not exist build\test_nesne mkdir build\test_nesne
set "NESNELER="
for %%f in (%MODULLER%) do (
    "%CC%" %HATAAYIKLA% -c %%f -o build\test_nesne\%%~nf.o || exit /b 1
    set "NESNELER=!NESNELER! build\test_nesne\%%~nf.o"
)
rem Bir test duserse digerleri yine calissin: tek seferde tum tablo gorunsun.
set "DUSEN=0"
for %%t in (test\test_*.c) do (
    "%CC%" %HATAAYIKLA% -Isrc %%t !NESNELER! -o build\%%~nt.exe
    if errorlevel 1 (
        echo DERLENEMEDI: %%t
        set /a DUSEN+=1
    ) else (
        build\%%~nt.exe
        rem "if errorlevel 1" negatif kodlari kacirir; cokme kodlari negatiftir.
        if !errorlevel! neq 0 (
            echo DUSTU: %%~nt  cikis kodu !errorlevel!
            set /a DUSEN+=1
        )
    )
)
if not "%DUSEN%"=="0" (
    echo SONUC: %DUSEN% test dosyasi basarisiz.
    exit /b 1
)
echo SONUC: tum testler gecti.
exit /b 0
