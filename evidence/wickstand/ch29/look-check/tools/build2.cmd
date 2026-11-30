@echo off
setlocal
set "here=%~dp0"
set CMAKE_BUILD_PARALLEL_LEVEL=6
call "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat" -arch=amd64 -host_arch=amd64 -no_logo
cd /d "%here%wickstand"
cmake --build --preset windows-release --target lookshots -j 6 || exit /b 1
echo build: done
