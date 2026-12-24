@echo off
setlocal
if not defined SENSUS_SDK (
    for /f "tokens=2,*" %%A in ('reg query HKCU\Environment /v SENSUS_SDK 2^>nul') do set "SENSUS_SDK=%%B"
)
if not defined QMAKE set "QMAKE=C:\Qt5.1\qt-toradex-ce7-arm-5.1.0\bin\qmake.exe"

call "%VS90COMNTOOLS%..\..\VC\vcvarsall.bat" x86
if errorlevel 1 exit /b 1

if not exist "%~dp0build" mkdir "%~dp0build"
pushd "%~dp0build" || exit /b 1
call :build
set "result=%errorlevel%"
popd
exit /b %result%

:build
py -B "%~dp0project\build_worker.py" || exit /b 1
rem The SDK declares this tile API but its supplied import library omits it.
"%VS90COMNTOOLS%..\..\VC\ce\bin\x86_arm\lib.exe" /nologo /machine:THUMB /def:..\project\TileDescription.def /out:TileDescription.lib || exit /b 1
"%QMAKE%" -spec wince70-toradex-armv4i-msvc2008 ..\project\SensusCapture.pro || exit /b 1
nmake /nologo || exit /b 1

set "package="
rem TYPE decodes the UTF-16LE manifest for FOR /F. XCOPY preserves its original bytes.
for /f "tokens=1,2 delims== " %%A in ('type ..\app\ManifestFile.ini') do if /i "%%A"=="PackageID" set "package=%%B"
if not defined package exit /b 1
xcopy /i /e /y ..\app "%package%\app" || exit /b 1
xcopy /i /e /y ..\data "%package%\data" || exit /b 1
echo Built %CD%\%package%
exit /b 0
