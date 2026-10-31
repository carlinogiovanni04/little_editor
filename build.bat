@echo off

del bin/*.rdi
del *.exe
del *.pdb
del *.obj

if not exist bin mkdir bin

cl.exe src/main.c src/string8.c src/arena.c src/textfont.c -ID:\libraries\include -W3 -WX -Zi -Od -FC -Febin/little_editor.exe -link D:\libraries\lib\x64\SDL3.lib D:\libraries\lib\x64\SDL3_ttf.lib user32.lib

copy D:\libraries\lib\x64\SDL3.dll .\bin\SDL3.dll
copy D:\libraries\lib\x64\SDL3_ttf.dll .\bin\SDL3_ttf.dll
