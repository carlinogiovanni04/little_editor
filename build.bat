@echo off
setlocal

if not exist bin mkdir bin

cl.exe src/main.c src/string8.c src/arena.c src/textfont.c src/textbuffer.c src/caret.c src/theme.c src/fileio.c src/ui.c src/utf8.c src/platform.c -Ivendor\include -W3 -WX -Zi -Od -FC -Febin\little_editor.exe -link vendor\lib\SDL3.lib vendor\lib\SDL3_ttf.lib
if errorlevel 1 exit /b 1

copy /y vendor\lib\SDL3.dll .\bin\SDL3.dll >nul
copy /y vendor\lib\SDL3_ttf.dll .\bin\SDL3_ttf.dll >nul

del /q *.obj 2>nul

echo Running WSL Makefile...
wsl --cd "%CD%" -- make -j
if errorlevel 1 exit /b 1

endlocal
