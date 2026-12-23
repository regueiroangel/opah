# Installs the latest opah release for the current user. No administrator rights needed.
#   irm https://raw.githubusercontent.com/regueiroangel/opah/main/install.ps1 | iex
& {
    $ErrorActionPreference = 'Stop'
    $ProgressPreference = 'SilentlyContinue'
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    $base = 'https://github.com/regueiroangel/opah/releases/latest/download'
    $name = 'opah-windows-x86_64-setup.exe'
    $tmp = Join-Path $env:TEMP ([guid]::NewGuid())
    New-Item -ItemType Directory $tmp | Out-Null
    try {
        Write-Host "Downloading $name..."
        Invoke-WebRequest -UseBasicParsing "$base/$name" -OutFile "$tmp\$name"
        Invoke-WebRequest -UseBasicParsing "$base/SHA256SUMS.txt" -OutFile "$tmp\SHA256SUMS.txt"
        $line = Get-Content "$tmp\SHA256SUMS.txt" | Where-Object { $_.EndsWith("  $name") }
        if (-not $line -or (Get-FileHash "$tmp\$name" -Algorithm SHA256).Hash -ne $line.Split(' ')[0]) { throw "The checksum of $name does not match" }
        $setup = Start-Process "$tmp\$name" -ArgumentList '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART' -Wait -PassThru
        if ($setup.ExitCode -ne 0) { throw "The installer failed with code $($setup.ExitCode)" }
        Write-Host 'Opah is installed. Open it from the Start menu.'
    } finally {
        Remove-Item -Recurse -Force $tmp
    }
}
