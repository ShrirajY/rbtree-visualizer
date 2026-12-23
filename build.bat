@echo off
rem Run from "x64 Native Tools Command Prompt for VS". Override path: set FREEGLUT=...
if "%FREEGLUT%"=="" set FREEGLUT=D:\freeglut
if not exist third_party\imgui git clone --depth 1 --branch v1.91.9 https://github.com/ocornut/imgui.git third_party\imgui
if not exist build mkdir build
set IM=third_party\imgui
cl /nologo /EHsc /O2 /std:c++17 /I%IM% /I%IM%\backends /I"%FREEGLUT%\include" main.cpp %IM%\imgui.cpp %IM%\imgui_draw.cpp %IM%\imgui_tables.cpp %IM%\imgui_widgets.cpp %IM%\backends\imgui_impl_glut.cpp %IM%\backends\imgui_impl_opengl2.cpp /Fobuild\ /Febuild\rbtree.exe /link /LIBPATH:"%FREEGLUT%\lib\x64" freeglut.lib opengl32.lib glu32.lib
if errorlevel 1 exit /b 1
copy /Y "%FREEGLUT%\bin\x64\freeglut.dll" build\ >nul
build\rbtree.exe
