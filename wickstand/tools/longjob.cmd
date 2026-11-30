@echo off
rem Runs Wickstand's long job, the batches docs/LONGJOB.md says, with no
rem window, no sound and at low priority, by running longjob.ps1 beside it,
rem which Windows lets run from here without being told it may.
rem
rem     tools\longjob.cmd
rem     tools\longjob.cmd -Seeds 20 -Out %TEMP%\wickstand-trial
rem
rem It passes on every word it's given, and exits as the job does: with 0
rem once every check passed, and 1 otherwise.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0longjob.ps1" %*
exit /b %errorlevel%
