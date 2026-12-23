@echo off
rem Builds the browser demo (Emscripten). Needs the Emscripten SDK (emsdk 3.1.50 or newer).
rem   1. open "emsdk_env.bat" of your emsdk (or a terminal where emcc works)
rem   2. run project\web\build_web.bat            (build_web.bat debug  = unoptimized developer build)
rem Result: build\web\mcpe.js, mcpe.wasm, mcpe.data (also copied to server\gamespace\demo\).
rem The first build downloads libpng for Emscripten (internet needed once).
setlocal enabledelayedexpansion
cd /d "%~dp0"

where emcc >nul 2>nul
if errorlevel 1 (
	echo emcc not found. Run emsdk_env.bat of the Emscripten SDK first.
	exit /b 1
)

set "ROOT=%~dp0..\.."
if not exist "%ROOT%\build\web\obj" mkdir "%ROOT%\build\web\obj"
cd /d "%ROOT%\build\web"

set "OPT=-O2"
if /i "%~1"=="debug" set "OPT=-O0 -g1 -sASSERTIONS=1"

rem DEMO_MODE: demo version (no world saving)   NO_NETWORK: no multiplayer
rem MCPE_WEB + WIN32: desktop keyboard/mouse behaviour.   No _DEBUG / GLDEBUG: no debug features.
set "CFLAGS=%OPT% -std=gnu++98 -w -DMCPE_WEB -DWIN32 -DDEMO_MODE -DNO_NETWORK -DNDEBUG -D_CRT_SECURE_NO_WARNINGS -I../../src -sUSE_LIBPNG=1"

if exist objs.rsp del objs.rsp
echo Compiling...
for /f "usebackq eol=# tokens=* delims=" %%f in ("%~dp0sources.txt") do (
	set "n=%%f"
	set "n=!n:/=_!"
	echo   %%f
	call emcc !CFLAGS! -c "../../src/%%f" -o "obj/!n!.o"
	if errorlevel 1 goto :fail
	echo obj/!n!.o>>objs.rsp
)

echo Linking...
call emcc @objs.rsp %OPT% -o mcpe.js -sUSE_LIBPNG=1 -sLEGACY_GL_EMULATION=1 -sMIN_WEBGL_VERSION=1 -sMAX_WEBGL_VERSION=1 -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=134217728 -sSTACK_SIZE=5242880 -sFORCE_FILESYSTEM=1 -sENVIRONMENT=web -sERROR_ON_UNDEFINED_SYMBOLS=0 --preload-file ../../data@/data
if errorlevel 1 goto :fail

if exist "..\..\server\gamespace\demo\" (
	copy /y mcpe.js "..\..\server\gamespace\demo\" >nul
	copy /y mcpe.wasm "..\..\server\gamespace\demo\" >nul
	copy /y mcpe.data "..\..\server\gamespace\demo\" >nul
	echo Copied to server\gamespace\demo\
)
echo Done: build\web\mcpe.js mcpe.wasm mcpe.data
exit /b 0

:fail
echo.
echo BUILD FAILED
exit /b 1
