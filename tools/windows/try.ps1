# Runs the commands of the Windows program on files of its own and stops at the first wrong answer. usage: try.ps1 PROGRAM
param([Parameter(Mandatory)][string]$Program)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
$opah = (Resolve-Path $Program).Path
$work = Join-Path ([IO.Path]::GetTempPath()) "opah-try-$PID"
New-Item -ItemType Directory -Force "$work/a/sub", "$work/b ñ", "$work/out" | Out-Null
[IO.File]::WriteAllText("$work/a/one.txt", 'one')
[IO.File]::WriteAllText("$work/a/sub/日本.txt", 'two')
(Get-Item "$work/a/one.txt").LastWriteTimeUtc = '2020-02-03T04:05:06Z'
Set-Location $work
function Run { & $opah @args 2>$null; if ($LASTEXITCODE -ne 0) { throw "failed: $args" } }
function Expect($what, $is) { if (-not $is) { throw "WRONG $what" }; "ok    $what" }

Run copy a 'b ñ' out
Expect 'a copy keeps names, contents and dates' ((Get-Content 'out/a/sub/日本.txt') -eq 'two' -and (Get-Item out/a/one.txt).LastWriteTimeUtc.Year -eq 2020)
Run copy a out
Expect 'a taken name gets a number' (Test-Path 'out/a (2)/one.txt')
Run move 'out/a (2)' 'b ñ'
Expect 'move' ((Test-Path 'b ñ/a (2)/one.txt') -and -not (Test-Path 'out/a (2)'))
foreach ($kind in 'zip', '7z') {
    Run pack "p.$kind" a | Out-Null
    Run extract "p.$kind" "x-$kind" | Out-Null
    Expect "$kind there and back" ((Get-ChildItem -Recurse "x-$kind" -Filter '日本.txt' | Get-Content) -eq 'two')
}
Expect 'hash' ((Run hash a/one.txt | Select-String '7692c3ad3540bb803c020b3aee66cd8887123234ea0c6e7143c0add73ff431ed').Count -eq 1)
Run trash 'out/a'
Expect 'the recycle bin takes it' (-not (Test-Path out/a) -and ((Run trash-list) -match 'out/a').Count -ge 1)
Run restore "$work/out/a".Replace('/', '\')
Expect 'and gives it back' (Test-Path 'out/a/sub/日本.txt')
Run delete a
Expect 'delete' (-not (Test-Path a))
Set-Location ([IO.Path]::GetTempPath()); Remove-Item -Recurse $work
