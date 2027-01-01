@echo off

if not exist bin mkdir bin

cl.exe src/main.c src/string8.c src/arena.c src/textfont.c src/textbuffer.c src/caret.c src/theme.c src/fileio.c src/ui.c src/utf8.c -Ivendor\include -W3 -WX -Zi -Od -FC -Febin\little_editor.exe -link vendor\lib\SDL3.lib vendor\lib\SDL3_ttf.lib

copy vendor\lib\SDL3.dll .\bin\SDL3.dll
copy vendor\lib\SDL3_ttf.dll .\bin\SDL3_ttf.dll

del /q *.obj
