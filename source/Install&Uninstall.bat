@echo off
setlocal EnableExtensions DisableDelayedExpansion
title Blunt HEVC Extension - Installer
color 0B

for %%I in ("%~dp0.") do set "SCRIPT_DIR=%%~fI"
set "SELF=%~f0"
set "INSTALL_DIR=%ProgramFiles%\Blunt HEVC Extension"
set "REGSVR=%SystemRoot%\System32\regsvr32.exe"
set "LOG_DIR=%ProgramData%\BluntHEVC"
set "LOG_FILE=%LOG_DIR%\Install-Uninstall.log"
set "WMP64=%ProgramFiles%\Windows Media Player\wmplayer.exe"
set "CLASSES=HKLM\SOFTWARE\Classes"
set "RESULT=0"
set "WAS_IN_USE="

set "ACTION="
if /i "%~1"=="/install" set "ACTION=/install"
if /i "%~1"=="/uninstall" set "ACTION=/uninstall"

if not exist "%LOG_DIR%" mkdir "%LOG_DIR%" >nul 2>&1
if not exist "%LOG_FILE%" type nul > "%LOG_FILE%" 2>nul

call :LOG "============================================================"
call :LOG "Blunt HEVC Extension utility opened."

REM Ask Windows for administrator rights if we do not have them yet.
fltmc >nul 2>&1
if not errorlevel 1 goto IS_ADMIN
if /i "%~2"=="/elevated" goto NO_ADMIN
echo.
echo  Administrator permission is required. Please accept the Windows prompt...
if not defined ACTION set "ACTION=/menu"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -Command "try { Start-Process -FilePath $env:ComSpec -ArgumentList ('/d /c \"\"' + $env:SELF + '\" ' + $env:ACTION + ' /elevated\"') -Verb RunAs -ErrorAction Stop } catch { exit 1 }"
if errorlevel 1 goto NO_ADMIN
exit /b 0

:NO_ADMIN
echo.
echo [!] Administrator permission was not granted.
echo     Right-click this BAT file and choose "Run as administrator".
call :LOG "ERROR: Missing administrator permissions."
echo.
pause
exit /b 1

:IS_ADMIN
REM Files sit beside this BAT, or in dist when run from the source folder.
set "PACKAGE_DIR=%SCRIPT_DIR%"
if not exist "%PACKAGE_DIR%\BluntHEVCDecoder.dll" for %%I in ("%SCRIPT_DIR%\..\dist\BluntHEVC-x64") do set "PACKAGE_DIR=%%~fI"
call :LOG "Package directory: %PACKAGE_DIR%"

if /i "%ACTION%"=="/install" goto INSTALL
if /i "%ACTION%"=="/uninstall" goto UNINSTALL

:MENU
cls
echo ============================================================
echo                  BLUNT HEVC EXTENSION
echo ============================================================
echo.
echo  Choose what you want to do:
echo.
echo    [1] Install / Repair Blunt HEVC Extension
echo    [2] Uninstall Blunt HEVC Extension
echo    [3] Open the log file
echo    [4] Exit
echo.
choice /c 1234 /n /m "  Select an option [1-4]: "
if errorlevel 4 goto END
if errorlevel 3 goto OPEN_LOG
if errorlevel 2 goto UNINSTALL
if errorlevel 1 goto INSTALL
goto END

:OPEN_LOG
start "" "%SystemRoot%\System32\notepad.exe" "%LOG_FILE%"
goto MENU

:INSTALL
echo.
echo [INSTALL] Starting installation...
call :LOG "Install / Repair selected."

for %%F in (BluntHEVCDecoder.dll avcodec-60.dll avutil-58.dll swresample-4.dll) do if not exist "%PACKAGE_DIR%\%%F" (
    echo   Missing: %%F
    call :LOG "ERROR: Missing package file: %%F"
    set "RESULT=1"
)
if not "%RESULT%"=="0" goto PACKAGE_MISSING

REM Running the installed copy: nothing to copy, just register again.
if /i "%PACKAGE_DIR%"=="%INSTALL_DIR%" goto REGISTER

if not exist "%INSTALL_DIR%\" mkdir "%INSTALL_DIR%" >>"%LOG_FILE%" 2>&1
if not exist "%INSTALL_DIR%\" goto COPY_FAILED

REM Left over from an update made while the decoder was in use.
del /f /q "%INSTALL_DIR%\*.old" >nul 2>&1

echo Copying files...
for %%F in (BluntHEVCDecoder.dll avcodec-60.dll avutil-58.dll swresample-4.dll "Install&Uninstall.bat") do (
    call :COPY_FILE "%%~F"
    if errorlevel 1 goto COPY_FAILED
)
REM Documents are nice to have; a missing one does not stop the install.
for %%F in (README.md THIRD-PARTY-NOTICES.md Blunt-Source-LICENSE.txt FFmpeg-LICENSE.txt) do if exist "%PACKAGE_DIR%\%%F" call :COPY_FILE "%%F"

:REGISTER
echo Registering decoder with Windows...
call :LOG "Registering decoder."
"%REGSVR%" /s "%INSTALL_DIR%\BluntHEVCDecoder.dll"
set "CODE=%errorlevel%"
if not "%CODE%"=="0" goto REGISTER_FAILED

call :ADD_MENU

echo.
echo SUCCESS: Blunt HEVC Extension is installed.
echo.
echo To play a video: right-click it and choose "Play with Blunt HEVC".
echo That opens the 64-bit Windows Media Player. The normal "Open with" entry opens
echo the 32-bit player, which gives sound but no picture. Close it first if it is open.
echo.
echo The Movies ^& TV app and the newer Media Player app cannot use this decoder.
echo They only load Microsoft Store codecs and will still ask for one.
if defined WAS_IN_USE echo.
if defined WAS_IN_USE echo NOTE: The old version was in use. Restart apps that play video to use the new one.
call :LOG "SUCCESS: Installation completed."
goto FINISH

:UNINSTALL
echo.
echo [UNINSTALL] Starting removal...
call :LOG "Uninstall selected."

if not exist "%INSTALL_DIR%\BluntHEVCDecoder.dll" goto NOT_INSTALLED

echo Unregistering decoder...
"%REGSVR%" /u /s "%INSTALL_DIR%\BluntHEVCDecoder.dll"
set "CODE=%errorlevel%"
if not "%CODE%"=="0" goto UNREGISTER_FAILED
call :LOG "Decoder unregistered."
call :REMOVE_MENU

echo Removing installation folder...
cd /d "%SystemRoot%"
if /i "%SCRIPT_DIR%"=="%INSTALL_DIR%" goto REMOVE_SELF
rmdir /s /q "%INSTALL_DIR%" >>"%LOG_FILE%" 2>&1
if exist "%INSTALL_DIR%\" goto REMOVE_FAILED

echo.
echo SUCCESS: Blunt HEVC Extension has been uninstalled.
call :LOG "SUCCESS: Uninstallation completed."
goto FINISH

:REMOVE_SELF
REM This BAT is inside the folder being deleted. cmd reads a whole ( ) block
REM before running it, so everything after rmdir must stay in this block.
(
    rmdir /s /q "%INSTALL_DIR%" >>"%LOG_FILE%" 2>&1
    echo.
    if exist "%INSTALL_DIR%\BluntHEVCDecoder.dll" (
        echo The decoder is turned off, but an app still has its files open.
        echo Close that app or restart the PC, then delete "%INSTALL_DIR%".
        >>"%LOG_FILE%" echo ERROR: Installation directory could not be removed.
        pause
        exit 1
    )
    echo SUCCESS: Blunt HEVC Extension has been uninstalled.
    >>"%LOG_FILE%" echo SUCCESS: Uninstallation completed.
    pause
    exit 0
)

:PACKAGE_MISSING
echo.
echo ERROR: Required files were not found.
echo Extract the whole ZIP first and keep all files next to this BAT file.
goto FINISH_ERROR

:COPY_FAILED
echo.
echo ERROR: Copying the extension failed.
echo Close any app that may be using the decoder, such as a video player, and retry.
call :LOG "ERROR: Copy or installation-folder creation failed."
goto FINISH_ERROR

:REGISTER_FAILED
echo.
echo ERROR: Windows could not register the decoder. regsvr32 code: %CODE%
call :LOG "ERROR: Decoder registration failed. regsvr32 code: %CODE%"
goto FINISH_ERROR

:NOT_INSTALLED
echo.
echo Blunt HEVC Extension is not installed.
call :LOG "NOTICE: Uninstall requested, but the extension was not installed."
goto FINISH

:UNREGISTER_FAILED
echo.
echo ERROR: Windows could not unregister the decoder. regsvr32 code: %CODE%
echo The installed files were left in place.
call :LOG "ERROR: Decoder unregistration failed. regsvr32 code: %CODE%"
goto FINISH_ERROR

:REMOVE_FAILED
echo.
echo The decoder is turned off, but an app still has its files open.
echo Apps using it now:
tasklist /m BluntHEVCDecoder.dll /nh 2>nul
echo.
echo Close that app or restart the PC, then choose Uninstall again to delete the files.
call :LOG "ERROR: Installation directory could not be removed."
goto FINISH_ERROR

:FINISH_ERROR
set "RESULT=1"

:FINISH
echo.
echo Log file: "%LOG_FILE%"
echo.
pause
exit /b %RESULT%

:END
call :LOG "Exit selected."
exit /b 0

REM Right-click entry that opens the 64-bit player. Windows itself starts the 32-bit
REM Windows Media Player, which cannot load this 64-bit decoder.
:ADD_MENU
if not exist "%WMP64%" (
    call :LOG "NOTICE: 64-bit Windows Media Player not found; no right-click entry added."
    exit /b 0
)
for %%E in (.mp4 .m4v .mov .mkv) do (
    reg add "%CLASSES%\SystemFileAssociations\%%E\shell\BluntHEVC" /ve /d "Play with Blunt HEVC" /f >>"%LOG_FILE%" 2>&1
    reg add "%CLASSES%\SystemFileAssociations\%%E\shell\BluntHEVC" /v Icon /d "%WMP64%" /f >>"%LOG_FILE%" 2>&1
    reg add "%CLASSES%\SystemFileAssociations\%%E\shell\BluntHEVC\command" /ve /d "\"%WMP64%\" /Play \"%%1\"" /f >>"%LOG_FILE%" 2>&1
)
exit /b 0

:REMOVE_MENU
for %%E in (.mp4 .m4v .mov .mkv) do reg delete "%CLASSES%\SystemFileAssociations\%%E\shell\BluntHEVC" /f >nul 2>&1
exit /b 0

REM Names are printed through delayed expansion because of the ampersand in
REM this file's own name; a plain echo would run the text after it.
:COPY_FILE
set "NAME=%~1"
setlocal EnableDelayedExpansion
echo   - !NAME!
endlocal
call :LOG "Copying file: %~1"
copy /y "%PACKAGE_DIR%\%~1" "%INSTALL_DIR%\" >>"%LOG_FILE%" 2>&1
if not errorlevel 1 exit /b 0
REM A loaded DLL cannot be overwritten, but Windows allows renaming it.
call :LOG "File is in use; moving the old copy aside: %~1"
ren "%INSTALL_DIR%\%~1" "%~1.%RANDOM%.old" >>"%LOG_FILE%" 2>&1
if errorlevel 1 exit /b 1
copy /y "%PACKAGE_DIR%\%~1" "%INSTALL_DIR%\" >>"%LOG_FILE%" 2>&1
if errorlevel 1 exit /b 1
set "WAS_IN_USE=1"
exit /b 0

:LOG
set "MSG=%~1"
setlocal EnableDelayedExpansion
>>"%LOG_FILE%" echo [!date! !time!] !MSG!
endlocal
exit /b 0
