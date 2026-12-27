@echo off
cd ../build
cl -FC -Zi ..\win32_handmade.cpp User32.lib Gdi32.lib
cd ../scripts