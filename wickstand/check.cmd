@echo off
rem The one command to run before a job is called done. It builds every
rem preset in CMakePresets.json, and runs every check with each, by running
rem the preset's workflow, which configures, builds and runs CTest. It stops
rem at the first step that fails, and fails itself, so that a failed build
rem can't pass for a good one. Run it from this folder: in PowerShell as
rem .\check.cmd, or in a Command Prompt as check. It sets up Visual Studio's
rem tools for x64 itself, and Emscripten's for the web preset where it's
rem installed, unless the shell it's run from has them already. Last, once
rem every preset has passed, it makes the release with release.cmd, which
rem checks it, and checks that check on planted faults and on nothing.
rem
rem Every failure leaves by "goto failed". An "exit /b" inside brackets
rem doesn't stop what follows it there, which can undo its exit code, but a
rem goto does, so the only exits are at the end, outside any brackets.
setlocal
cd /d "%~dp0"

rem Visual Studio's tools for x64, and Emscripten's for the web preset
rem where it's installed, unless the shell it's run from has them already,
rem by tools\tools.cmd, which release.cmd shares. It sets web to "wanted"
rem where Emscripten is set up, and to "left out" where there's none at
rem all, and fails, saying why, where the tools can't be set up, as where
rem an Emscripten is there but broken, which mustn't pass for none.
call tools\tools.cmd check || goto failed

rem Each configure preset that CMake lists, in turn. CMake names each one
rem in quotes, which is how they're told from the lines around them. A
rem preset without a workflow of the same name fails, so none is left out.
rem A workflow fails by any exit code but 0, which the || after it catches.
rem "if errorlevel 1" would miss a negative code, such as a crash's
rem -1073741819, and go on to the next preset as if this one had passed.
set presets=0
for /f "tokens=1" %%p in ('cmake --list-presets') do (
    if not %%p==%%~p (
        set /a presets+=1
        if %%~p==web set "web=built"
        echo.
        echo check: building %%~p and running its checks
        cmake --workflow --preset %%~p || (
            echo.
            echo check: %%~p failed at the step above, so the job isn't done
            goto failed
        )
    )
)

rem Finding no preset at all would pass on nothing, so it fails instead,
rem and so does Emscripten set up with no web preset built, which would
rem leave the browser's build unchecked without a word
if %presets%==0 (
    echo check: CMake listed no presets, so nothing was built or checked
    goto failed
)
if "%web%"=="wanted" (
    echo check: Emscripten is set up, but CMake listed no web preset
    goto failed
)

rem The release, made from the builds just checked by release.cmd, which
rem checks it too: the Windows folder started away from the project
rem reaching its title, unseen and silent, and the web folder holding what
rem its page needs. Its check then runs on planted faults, where it must
rem find each one, and on folders that hold nothing, where it must fail.
rem With no web, there's no release to make, and the end says so
set "release=left out"
if not "%web%"=="built" goto release_known
echo.
echo check: making the release and checking it
call .\release.cmd || (
    echo check: the release failed at the step above, so the job isn't done
    goto failed
)
cmake -D TOP=. -D PLANTED=ON -P tests\release.cmake || (
    echo check: the release's check missed a planted fault, or found one
    echo that wasn't planted, so the job isn't done
    goto failed
)
cmake -D TOP=. -D WINDOWS=out\release\none -D WEB=out\release\none ^
    -P tests\release.cmake >nul 2>nul && (
    echo check: the release's check passed folders that hold nothing, so
    echo the job isn't done
    goto failed
)
echo check: the release's check failed on folders that hold nothing, as
echo it should
set "release=made and checked"
:release_known

echo.
if "%web%"=="left out" (
    echo check: the web was left out, with no Emscripten in %emscripten%,
    echo and so was the release
)
if "%release%"=="made and checked" (
    echo check: the release is made and checked, in out\release
)
echo check: all %presets% presets built, and every check passed with each
exit /b 0

:failed
exit /b 1
