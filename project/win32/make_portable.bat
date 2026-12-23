@echo off
rem Builds a self-contained folder "dist\Minecraft" that can be put into an installer
rem (Inno Setup / NSIS / zip) and unpacked into ONE folder:
rem
rem   Minecraft\MinecraftWin32.exe
rem   Minecraft\*.dll
rem   Minecraft\data\...         (images, lang, ...)
rem
rem options.txt, worlds (games\) and screenshots\ are created next to the exe at run time.
rem Usage: make_portable.bat [Release|Debug]
setlocal
set CONFIG=%1
if "%CONFIG%"=="" set CONFIG=Release
set OUT=%~dp0dist\Minecraft
set EXE=%~dp0%CONFIG%\MinecraftWin32.exe
if not exist "%EXE%" set EXE=%~dp0..\..\%CONFIG%\MinecraftWin32.exe
if not exist "%EXE%" (
  echo Build %CONFIG% first - MinecraftWin32.exe not found.
  exit /b 1
)
if exist "%OUT%" rmdir /s /q "%OUT%"
mkdir "%OUT%"
copy /y "%EXE%" "%OUT%\" >nul
for %%F in (zlib1.dll libpng12.dll libpng3.dll glew32.dll) do (
  if exist "%~dp0..\..\lib\bin\%%F" copy /y "%~dp0..\..\lib\bin\%%F" "%OUT%\" >nul
)
xcopy /e /i /y /q "%~dp0..\..\data" "%OUT%\data" >nul
echo Done: %OUT%
endlocal
