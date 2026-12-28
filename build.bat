@echo off
rem R = folder that CONTAINS x86_64-w64-mingw32 and i686-w64-mingw32 (SDL3 mingw package)
set R=C:\SDL3
for /f "delims=" %%i in ('gcc -dumpmachine') do set M=%%i
if "%M:~0,6%"=="x86_64" (set A=x86_64) else (set A=i686)
set S=%R%\%A%-w64-mingw32
echo Compiler is %M%, using %S%
if not exist "%S%\lib" (
  echo SDL3 folder not found: %S%
  exit /b 1
)
set X=
where windres >nul 2>nul
if not errorlevel 1 (
  windres assets/icon.rc -O coff -o icon.o
  if not errorlevel 1 set X=icon.o
)
gcc src\game.c src\gdi_sdl3.c %X% -Iinclude -I"%S%\include" -L"%S%\lib" -o aether.exe -O2 -mwindows -lSDL3
if errorlevel 1 exit /b 1
copy /Y "%S%\bin\SDL3.dll" . >nul
echo Built OK. Starting game...
start aether.exe
