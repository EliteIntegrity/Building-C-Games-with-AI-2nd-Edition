@echo off
rem The release: builds the Windows release and the web, makes a folder of
rem each in out\release, named by the game's version, as
rem Wickstand-0.6.0-windows and Wickstand-0.6.0-web, each with the game, a
rem LICENSES.txt of every notice its parts ask for and a short README.txt
rem for players, and then checks them. Run it from this folder: in
rem PowerShell as .\release.cmd, or in a Command Prompt as release. The one
rem command, check.cmd, runs it last, once every preset has passed, so a
rem release that has passed check.cmd is one whose builds were checked.
rem
rem It sets up Visual Studio's tools and Emscripten's as check.cmd does,
rem by tools\tools.cmd, and needs both, since the release is both. What
rem goes in each folder is tools\release\release.cmake's, and the check is
rem tests\release.cmake. Every failure leaves by "goto failed", for the
rem reason check.cmd's comment gives.
setlocal
cd /d "%~dp0"
call tools\tools.cmd release || goto failed
if not "%web%"=="wanted" (
    echo release: the release is the web's too, and with no Emscripten
    echo the web can't be built
    goto failed
)

rem Each build, configured and built, though not tested, which check.cmd
rem does. A build that's up to date takes a moment
for %%p in (windows-release web) do (
    echo.
    echo release: building %%p
    cmake --preset %%p >nul || goto failed
    cmake --build --preset %%p || goto failed
)

echo.
echo release: making the folders
cmake -D TOP=. -P tools\release\release.cmake || goto failed
echo.
echo release: checking them
cmake -D TOP=. -P tests\release.cmake || goto failed
echo.
echo release: made and checked, in %cd%\out\release
exit /b 0

:failed
echo release: the step above failed, so there's no release
exit /b 1
