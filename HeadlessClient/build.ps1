param(
    [string]$Out = "build\datanro",
    [switch]$DebugBuild
)

$ErrorActionPreference = "Stop"

Push-Location $PSScriptRoot
try {
    $zigCommand = if ($env:ZIG) { $env:ZIG } else { "zig" }
    $zigInfo = Get-Command $zigCommand -ErrorAction SilentlyContinue
    if (-not $zigInfo) {
        throw "Zig not found in PATH: $zigCommand"
    }
    $zig = $zigInfo.Source

    $sources = Get-ChildItem -Path @("src", "libs") -Filter "*.cpp" -Recurse | ForEach-Object { $_.FullName }
    if (-not $sources -or $sources.Count -eq 0) {
        throw "No .cpp files found under src/ or libs/"
    }

    $outDir = Split-Path -Parent $Out
    if ($outDir -and -not (Test-Path $outDir)) {
        New-Item -ItemType Directory -Force -Path $outDir | Out-Null
    }

    $flags = @(
        "c++",
        "-target", "mips-linux-musleabi",
        "-mcpu=mips32r2",
        "-msoft-float",
        "-static",
        "-std=c++17",
        "-Wall",
        "-Wextra",
        "-I", "src",
        "-I", "libs"
    )

    if ($DebugBuild) {
        $flags += @("-O0", "-g")
    } else {
        $flags += @("-Os", "-s")
    }

    $flags += $sources
    $flags += @("-o", $Out)

    Write-Host "Building $Out ($($sources.Count) source file(s))..."
    & $zig @flags
    if ($LASTEXITCODE -ne 0) {
        throw "Build failed (exit code $LASTEXITCODE)"
    }

    $item = Get-Item $Out
    Write-Host "OK: $($item.FullName) ($($item.Length) bytes)"
} finally {
    Pop-Location
}
