@echo off
rem Sets up the tools the one command and the release build with, in the
rem shell that calls it: Visual Studio's tools for x64, and Emscripten's for
rem the web preset where it's installed, unless the shell has them already.
rem It sets web to "wanted" where Emscripten is set up, and to "left out"
rem where there's none, and ends with 1, saying why, where the tools can't
rem be set up. check.cmd and release.cmd call it, naming themselves first,
rem as in: call tools\tools.cmd check
rem
rem It has no setlocal, since what it sets is for the shell that calls it,
rem and every failure leaves by "goto failed", for the reason check.cmd's
rem comment gives.
set "who=%~1"
if not defined who set "who=tools"

rem Visual Studio's tools for x64, as the lines in AGENTS.md set them up
set "vs=C:\Program Files\Microsoft Visual Studio\18\Community"
if /i "%VSCMD_ARG_TGT_ARCH%"=="x64" goto tools_ready
if not exist "%vs%\Common7\Tools\VsDevCmd.bat" (
    echo %who%: there's no Visual Studio in %vs%, so nothing can build
    goto failed
)
set "here=%cd%"
call "%vs%\Common7\Tools\VsDevCmd.bat" -arch=amd64 -host_arch=amd64 -no_logo
cd /d "%here%"
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x64" (
    echo %who%: Visual Studio's tools for x64 couldn't be set up
    goto failed
)
:tools_ready

rem Emscripten's tools, for the web preset, which CMake lists only once
rem they're set up. A shell that has them already, as after emsdk_env.bat,
rem keeps its own. Otherwise they're set up here from the folder that
rem WICKSTAND_EMSDK names, or else C:\_tools\emsdk, as emsdk_env.bat would
rem set them, with the Node and Python its config file, .emscripten, names,
rem but without running it, since it writes a file into that folder, which
rem is shared and never changed. With no Emscripten there at all, the web
rem is left out, saying so. But an Emscripten that's there, by any of
rem emsdk.bat, .emscripten or upstream\emscripten, and lacks what the web
rem needs, as an update gone wrong can leave it, fails, naming what it
rem lacks, since it mustn't pass for no Emscripten at all. The shell's
rem names are the same in any case, so the folder's name here, emscripten,
rem can't be EMSDK's.
set "web=left out"
if defined EMSDK goto web_ready
if not defined WICKSTAND_EMSDK set "WICKSTAND_EMSDK=C:\_tools\emsdk"
set "emscripten=%WICKSTAND_EMSDK%"
set "upstream=%emscripten%\upstream\emscripten"
set "config=%emscripten%\.emscripten"
if exist "%emscripten%\emsdk.bat" goto web_there
if exist "%config%" goto web_there
if exist "%upstream%" goto web_there
goto no_web
:web_there
set "lacking=%upstream%\emcc.exe"
if not exist "%lacking%" goto web_broken
set "lacking=%config%"
if not exist "%lacking%" goto web_broken
set "node="
set "python="
for /f "tokens=2 delims='" %%v in ('findstr /b NODE_JS "%config%"') do (
    set "node=%%v"
)
for /f "tokens=2 delims='" %%v in ('findstr /b PYTHON "%config%"') do (
    set "python=%%v"
)
set "lacking=a NODE_JS line naming Node in %config%"
if not defined node goto web_broken
set "lacking=a PYTHON line naming Python in %config%"
if not defined python goto web_broken
call set "node=%%node:$CFGDIR=%emscripten%%%"
call set "python=%%python:$CFGDIR=%emscripten%%%"
set "node=%node:/=\%"
set "python=%python:/=\%"
set "lacking=%node%, the Node that %config% names"
if not exist "%node%" goto web_broken
set "lacking=%python%, the Python that %config% names"
if not exist "%python%" goto web_broken
set "EMSDK=%emscripten:\=/%"
set "EMSDK_NODE=%node%"
set "EMSDK_PYTHON=%python%"
for %%n in ("%node%") do set "node_folder=%%~dpn"
set "PATH=%emscripten%;%upstream%;%node_folder:~0,-1%;%PATH%"
:web_ready
set "web=wanted"
echo %who%: the web is built too, with Emscripten from %EMSDK%
goto done
:web_broken
echo %who%: the Emscripten in %emscripten% lacks %lacking%, so the web
echo can't be built. Mend or reinstall it, or name another with
echo WICKSTAND_EMSDK
goto failed
:no_web
echo %who%: there's no Emscripten in %emscripten%, so the web is left out

:done
exit /b 0

:failed
exit /b 1
