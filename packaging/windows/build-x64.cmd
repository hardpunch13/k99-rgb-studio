@echo off
setlocal
rem Windows x64 native release pipeline for the Studio fork.
rem Prerequisites: VS 2022 C++ x64 toolchain, Qt 6.8.3 msvc2022_64, Python 3.
rem Run from a fresh checkout. No drivers, admin privileges or external uploads.
pushd "%~dp0..\.." || exit /b 1
if not exist OpenRGB.pro (
    echo ERROR: OpenRGB.pro must be in the project root.
    goto :fail
)
if not defined QT_ROOT_DIR (
    echo ERROR: set QT_ROOT_DIR to the Qt 6.8.3 msvc2022_64 directory.
    goto :fail
)
if not exist "%QT_ROOT_DIR%\bin\qmake.exe" (
    echo ERROR: qmake.exe missing in QT_ROOT_DIR.
    goto :fail
)
set "PATH=%QT_ROOT_DIR%\bin;%PATH%"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo ERROR: Visual Studio Installer or C++ tools not found.
    goto :fail
)
rem Run vswhere directly. FOR /F's nested cmd /c loses leading quotes
rem around paths such as "C:\Program Files (x86)\...".
set "VSROOT="
set "VSQUERY=%TEMP%\k99v3-vswhere-%RANDOM%-%RANDOM%.txt"
"%VSWHERE%" -latest -products * -version "[17.0,18.0)" -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath > "%VSQUERY%"
if errorlevel 1 goto :fail
for /f "usebackq delims=" %%I in ("%VSQUERY%") do set "VSROOT=%%I"
del /q "%VSQUERY%" >nul 2>nul
set "VSQUERY="
if not defined VSROOT (
    echo ERROR: Visual Studio 2022 C++ x64 installation not found.
    goto :fail
)
if not exist "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" goto :fail
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 goto :fail
if /I not "%VSCMD_ARG_TGT_ARCH%"=="x64" (
    echo ERROR: expected native x64 MSVC developer environment.
    goto :fail
)
qmake.exe -query QT_VERSION
if errorlevel 1 goto :fail
set "QTVER="
for /f "tokens=*" %%V in ('qmake.exe -query QT_VERSION') do set "QTVER=%%V"
if not "%QTVER%"=="6.8.3" (
    echo ERROR: expected Qt 6.8.3, got %QTVER%.
    goto :fail
)
if exist release\OpenRGB.exe (
    echo ERROR: stale release executable; use a fresh checkout.
    goto :fail
)
rem Upstream qmake uses release_1.1..HEAD for resource version metadata.
rem If imported as a fresh source snapshot, create a local lightweight tag only.
git rev-parse --verify HEAD >nul 2>nul
if errorlevel 1 (
    echo ERROR: source must be in a committed git checkout.
    goto :fail
)
git rev-parse --verify refs/tags/release_1.1 >nul 2>nul
if errorlevel 1 (
    git tag release_1.1 HEAD
    if errorlevel 1 goto :fail
)
rem Build the exact dual-licensed Mbed TLS LTS static libs before qmake.
python.exe packaging\windows\build-mbedtls.py
if errorlevel 1 goto :fail
set "K99_MBEDTLS_WIN_ROOT=%CD:\=/%/.build-windows/mbedtls-3.6.6/install"
if not exist "%K99_MBEDTLS_WIN_ROOT%\lib\mbedtls.lib" goto :fail
rem Rebuild PawnIOLib v2.0.0 from its official archived source, no driver.
python.exe packaging\windows\build-pawnio.py
if errorlevel 1 goto :fail
set "K99_PAWNIO_WIN_ROOT=%CD:\=/%/.build-windows/pawniolib-aef64eb/install"
if not exist "%K99_PAWNIO_WIN_ROOT%\bin\PawnIOLib.dll" goto :fail
qmake.exe OpenRGB.pro -spec win32-msvc CONFIG-=debug_and_release CONFIG+=release
if errorlevel 1 goto :fail
python.exe packaging\windows\build-mbedtls.py --verify-qmake
if errorlevel 1 goto :fail
where jom.exe >nul 2>nul
if errorlevel 1 (
    rem nmake is installed with the VS C++ workload; jom is optional acceleration.
    nmake.exe /NOLOGO
) else (
    jom.exe
)
if errorlevel 1 goto :fail
if not exist release\OpenRGB.exe goto :fail
rem Avoid optional third-party graphics fallbacks not needed by this Widgets app.
windeployqt.exe --release --no-translations --no-compiler-runtime --no-quick-import --no-opengl-sw --no-system-d3d-compiler --no-system-dxc-compiler release\OpenRGB.exe
if errorlevel 1 goto :fail
for %%F in (opengl32sw.dll d3dcompiler_47.dll dxcompiler.dll dxil.dll) do (
    if exist "release\%%F" (
        echo ERROR: unexpected optional graphics runtime %%F
        goto :fail
    )
)
python.exe packaging\windows\package.py
if errorlevel 1 goto :fail
popd
exit /b 0
:fail
if defined VSQUERY del /q "%VSQUERY%" >nul 2>nul
echo ERROR: Windows release build failed. Do not distribute.
popd
exit /b 1
