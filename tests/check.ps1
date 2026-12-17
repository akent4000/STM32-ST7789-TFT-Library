$ErrorActionPreference = 'Stop'
Push-Location (Join-Path $PSScriptRoot '..')
try {
    New-Item -ItemType Directory -Force build | Out-Null
    $csc = "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
    & $csc /nologo /out:build\packet.exe tools\pc-monitor\MonitorData.cs tests\Packet.cs
    if ($LASTEXITCODE) { throw 'Packet build failed' }
    & .\build\packet.exe
    if ($LASTEXITCODE) { throw 'Packet generation failed' }
    gcc -std=c11 -IInc -Wall -Wextra -Werror tests/monitor.c Src/pc_monitor_protocol.c Src/monitor_view.c Src/tft_graphics.c Src/tft_text.c Src/tft_fonts.c -o build/check.exe
    if ($LASTEXITCODE) { throw 'Monitor test build failed' }
    & .\build\check.exe
    if ($LASTEXITCODE) { throw 'Monitor test failed' }
} finally {
    Pop-Location
}
