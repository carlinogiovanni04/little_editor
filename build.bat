@echo off

if not exist bin mkdir bin

cl.exe src/main.c -fsanitize=address -ID:\libraries\include -Zi -Od -FC -Febin/little_editor.exe -link D:\libraries\lib\x64\SDL3.lib D:\libraries\lib\x64\SDL3_ttf.lib

copy D:\libraries\lib\x64\SDL3.dll .\bin\SDL3.dll
copy D:\libraries\lib\x64\SDL3_ttf.dll .\bin\SDL3_ttf.dll
