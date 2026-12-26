@echo off
pushd build
cl -FC -Zi ..\win32_handmade.cpp User32.lib Gdi32.lib
popd