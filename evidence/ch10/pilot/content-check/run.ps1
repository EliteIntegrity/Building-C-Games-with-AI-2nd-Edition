# Builds both checks and compares what they write. Run it in the pilot
# folder, from a PowerShell with Visual Studio's x64 tools started, as
# AGENTS.md shows. Pass Debug or Release; the old output is made once for
# each, and made again with -Fresh.
param([string]$Type = "Release", [switch]$Fresh)
$here = "out\content-check"
$build = "$here\build-$Type"
cmake -S $here -B $build -G Ninja "-DCMAKE_BUILD_TYPE=$Type" `
    -DCMAKE_CXX_COMPILER=cl.exe 2>&1 | Out-String | Out-Null
cmake --build $build 2>&1 | Select-String -Pattern "error|warning" |
    Select-Object -First 30
if ($LASTEXITCODE -ne 0) { "The build failed"; return }
if ($Fresh -or -not (Test-Path "$here\old-$Type.txt")) {
    & "$build\check_old.exe" data "$here\work_old" "$here\old-$Type.txt" `
        "$here\old_whats-$Type.txt"
}
& "$build\check_new.exe" data "$here\work_new" "$here\new-$Type.txt" `
    "$here\new_whats-$Type.txt"
$old = (Get-FileHash "$here\old-$Type.txt").Hash
$new = (Get-FileHash "$here\new-$Type.txt").Hash
if ($old -eq $new) { "SAME: $old" } else { "DIFFERENT: $old $new" }
