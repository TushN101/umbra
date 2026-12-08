param(
    [Parameter(Mandatory = $true)]
    [string]$BuildDir,

    [Parameter(Mandatory = $true)]
    [string]$OutputDir,

    [string]$Version = "1.0.0"
)

$ErrorActionPreference = "Stop"

$StageDir = Join-Path $OutputDir "Umbra"
if (Test-Path $StageDir) {
    Remove-Item -Path $StageDir -Recurse -Force
}
New-Item -ItemType Directory -Path $StageDir -Force | Out-Null

# Locate compiled Umbra.exe (supports both single-config Ninja and multi-config MSVC)
$ExeCandidates = @(
    (Join-Path $BuildDir "Umbra.exe"),
    (Join-Path $BuildDir "Release\Umbra.exe")
)
$ExePath = $ExeCandidates | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $ExePath) {
    throw "Umbra.exe not found in $BuildDir"
}

Copy-Item -Path $ExePath -Destination (Join-Path $StageDir "Umbra.exe") -Force
Copy-Item -Path "LICENSE" -Destination (Join-Path $StageDir "LICENSE.txt") -Force

# Locate windeployqt
$WinDeployQt = Get-Command windeployqt.exe -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Source
if (-not $WinDeployQt -and $env:Qt6_DIR) {
    $Candidate = Join-Path (Split-Path (Split-Path (Split-Path $env:Qt6_DIR))) "bin\windeployqt.exe"
    if (Test-Path $Candidate) { $WinDeployQt = $Candidate }
}
if (-not $WinDeployQt) {
    throw "windeployqt.exe not found in PATH or Qt6_DIR"
}

Write-Host "Running windeployqt (lean standalone deployment)..."
& $WinDeployQt `
    --release `
    --no-translations `
    --no-opengl-sw `
    --no-system-d3d-compiler `
    --no-quick-import `
    --no-compiler-runtime `
    --dir $StageDir `
    (Join-Path $StageDir "Umbra.exe")

if ($LASTEXITCODE -ne 0) {
    throw "windeployqt failed with exit code $LASTEXITCODE"
}

# Bundle ONLY the 3 tiny MSVC runtime DLLs (~700 KB) instead of the ~25 MB vc_redist installer
$RedistFound = $false
if ($env:VCToolsRedistDir) {
    $CrtDirs = Get-ChildItem -Path (Join-Path $env:VCToolsRedistDir "x64") -Directory -Filter "Microsoft.VC*.CRT" -ErrorAction SilentlyContinue
    foreach ($dir in $CrtDirs) {
        foreach ($dll in @("msvcp140.dll", "vcruntime140.dll", "vcruntime140_1.dll")) {
            $src = Join-Path $dir.FullName $dll
            if (Test-Path $src) {
                Copy-Item -Path $src -Destination $StageDir -Force
                $RedistFound = $true
            }
        }
    }
}
if (-not $RedistFound) {
    Write-Warning "VCToolsRedistDir not found; checking System32 fallback for CRT DLLs."
    foreach ($dll in @("msvcp140.dll", "vcruntime140.dll", "vcruntime140_1.dll")) {
        $src = Join-Path $env:SystemRoot "System32\$dll"
        if (Test-Path $src) {
            Copy-Item -Path $src -Destination $StageDir -Force
        }
    }
}

# Prune unused plugins and libraries to minimize final package size
# Umbra uses pure QtCore + QtGui + QtWidgets (PNG is built directly into Qt6Gui)
$PruneDirs = @(
    "iconengines",
    "imageformats",
    "networkinformation",
    "tls",
    "generic",
    "translations"
)
foreach ($d in $PruneDirs) {
    $p = Join-Path $StageDir $d
    if (Test-Path $p) {
        Remove-Item -Path $p -Recurse -Force
    }
}

$PruneFiles = @(
    "Qt6Svg.dll",
    "Qt6Network.dll",
    "Qt6Qml*.dll",
    "Qt6Quick*.dll",
    "D3Dcompiler_*.dll",
    "opengl32sw.dll",
    "*.pdb",
    "*.lib",
    "*.exp"
)
foreach ($pattern in $PruneFiles) {
    Get-ChildItem -Path $StageDir -Filter $pattern -Recurse -ErrorAction SilentlyContinue |
        Remove-Item -Force
}

# Ensure isolated plugin discovery via qt.conf
$QtConf = @"
[Paths]
Plugins = .
"@
Set-Content -Path (Join-Path $StageDir "qt.conf") -Value $QtConf -Encoding ASCII

# Verify the standalone package launches cleanly using bundled qwindows.dll
Write-Host "Running standalone smoke test..."
$env:QT_QPA_PLATFORM = "windows"
& (Join-Path $StageDir "Umbra.exe") --version
if ($LASTEXITCODE -ne 0) { throw "Umbra --version failed" }
& (Join-Path $StageDir "Umbra.exe") --smoke-test
if ($LASTEXITCODE -ne 0) { throw "Umbra --smoke-test failed" }

# Create compact ZIP archive
$ZipName = "Umbra-v$Version-windows-x64.zip"
$ZipPath = Join-Path $OutputDir $ZipName
if (Test-Path $ZipPath) { Remove-Item $ZipPath -Force }
Compress-Archive -Path $StageDir -DestinationPath $ZipPath -CompressionLevel Optimal

$UnpackedMB = [math]::Round(((Get-ChildItem -Path $StageDir -Recurse -File | Measure-Object -Property Length -Sum).Sum / 1MB), 2)
$ZipMB = [math]::Round(((Get-Item $ZipPath).Length / 1MB), 2)
Write-Host "Windows package ready: $ZipPath ($ZipMB MB zipped / $UnpackedMB MB unpacked)"
