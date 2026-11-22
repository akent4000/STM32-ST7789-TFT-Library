$ErrorActionPreference = 'Stop'
$project = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../..')).Path
$output = Join-Path $project 'build/Monitor'
$compiler = Join-Path $env:WINDIR 'Microsoft.NET/Framework64/v4.0.30319/csc.exe'
if (-not (Test-Path -LiteralPath $compiler)) {
    $compiler = Join-Path $env:WINDIR 'Microsoft.NET/Framework/v4.0.30319/csc.exe'
}

New-Item -ItemType Directory -Path $output -Force | Out-Null
$fontSource = [IO.File]::ReadAllText((Join-Path $project 'Src/tft_fonts.c'))
$glyphs = [regex]::Matches($fontSource, '(?m)^\s*GLYPH\(.+\)\s*=\s*\{([0-9, ]+)\},')
if ($glyphs.Count -ne 95) { throw 'Expected the 95 printable ASCII glyphs from Src/tft_fonts.c.' }
$font = foreach ($glyph in $glyphs) {
    $rows = $glyph.Groups[1].Value -split ','
    if ($rows.Count -ne 7) { throw 'Expected seven rows per 5x7 glyph.' }
    foreach ($row in $rows) { [byte]$row }
}
$fontPath = Join-Path $output 'preview-font.bin'
[IO.File]::WriteAllBytes($fontPath, [byte[]]$font)

$executable = Join-Path $output 'PC-Monitor.exe'
$sources = @('MonitorWindow.cs', 'MonitorData.cs', 'MonitorLink.cs', 'DashboardPreview.cs') | ForEach-Object { Join-Path $PSScriptRoot $_ }
& $compiler /nologo /target:winexe /optimize+ /codepage:65001 /reference:System.Drawing.dll `
    /reference:System.Windows.Forms.dll "/resource:$fontPath,ST7789.Font5x7" "/out:$executable" $sources
if ($LASTEXITCODE -ne 0) { throw "PC Monitor build failed ($LASTEXITCODE)." }
Write-Output $executable
