@echo off
set "GAME_EXE=FroggerBeyond"
cd /d "%~dp0"
rem the version names the zip, as launchers pick a download by it: release.bat 0.1.0
set "VERSION=%~1"
if not defined VERSION (echo Usage: release.bat ^<version^>, for example release.bat 0.1.0 & exit /b 1)
set "ZIP=%GAME_EXE%-v%VERSION%-Windows-x64.zip"
set "OUT=out\build\release"
if not exist "%OUT%\%GAME_EXE%.exe" call build.bat || exit /b 1
rem the configure step writes where the SDK is
if not exist "%OUT%\sdk_dir.txt" cmake --preset release >nul || exit /b 1
if not exist "%OUT%\sdk_dir.txt" echo %OUT%\sdk_dir.txt was not written, update the SDK. && exit /b 1
set /p SDK=<out\build\release\sdk_dir.txt
del /q "%ZIP%" 2>nul
rem an empty assets folder beside the exe, where the game (files or .iso) goes
rd /s /q "%OUT%\release" 2>nul
mkdir "%OUT%\release\assets"
rem recomplauncher.json at the top of the zip, beside the executable: RecompLauncher reads it from the release
7z a "%ZIP%" .\recomplauncher.json ".\%OUT%\%GAME_EXE%.exe" ".\%OUT%\release\assets" .\README.md "%SDK%\THIRD_PARTY.txt"
rem the port's own menu label art, kept under textures\replace as the game looks for it
7z a "%ZIP%" textures\replace
