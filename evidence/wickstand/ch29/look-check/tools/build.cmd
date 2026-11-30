@echo off
rem Chapter 29's look check: builds the copy's windows-release, with the
rem picture program, and its web preset's page, setting up Visual Studio's
rem and Emscripten's tools as the game's check.cmd does, never running
rem emsdk_env.bat, and never from a folder in C:\_tools. Run it as
rem   start /affinity 3F /wait /b cmd /c build.cmd
rem so that no more than 6 processors are used.
setlocal
set "here=%~dp0"
cd /d "%here%wickstand"
set CMAKE_BUILD_PARALLEL_LEVEL=6
set "vs=C:\Program Files\Microsoft Visual Studio\18\Community"
call "%vs%\Common7\Tools\VsDevCmd.bat" -arch=amd64 -host_arch=amd64 -no_logo
cd /d "%here%wickstand"

cmake --preset windows-release -D "LOOKSHOTS_SOURCE=%here%lookshots\lookshots.cpp" || goto failed
cmake --build --preset windows-release --target lookshots replay batch Wickstand -j 6 || goto failed

if "%1"=="noweb" goto done
set "emscripten=C:\_tools\emsdk"
set "upstream=%emscripten%\upstream\emscripten"
set "config=%emscripten%\.emscripten"
set "node="
set "python="
for /f "tokens=2 delims='" %%v in ('findstr /b NODE_JS "%config%"') do set "node=%%v"
for /f "tokens=2 delims='" %%v in ('findstr /b PYTHON "%config%"') do set "python=%%v"
call set "node=%%node:$CFGDIR=%emscripten%%%"
call set "python=%%python:$CFGDIR=%emscripten%%%"
set "node=%node:/=\%"
set "python=%python:/=\%"
set "EMSDK=%emscripten:\=/%"
set "EMSDK_NODE=%node%"
set "EMSDK_PYTHON=%python%"
for %%n in ("%node%") do set "node_folder=%%~dpn"
set "PATH=%emscripten%;%upstream%;%node_folder:~0,-1%;%PATH%"
echo node is %node%
cmake --preset web || goto failed
cmake --build --preset web --target Wickstand -j 6 || goto failed

:done
echo build: done
exit /b 0
:failed
echo build: failed
exit /b 1
