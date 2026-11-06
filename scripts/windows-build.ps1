<#
.SYNOPSIS
    Builds R-Type on Windows in one command.

.DESCRIPTION
    Does everything that is easy to get wrong by hand:
      1. finds Visual Studio and loads the 64-bit (x64) compiler environment,
      2. finds Ninja and CMake (the ones shipped with Visual Studio are fine),
      3. finds or installs vcpkg (a full clone, not the one bundled with Visual Studio),
      4. removes a build folder that was configured with the wrong (32-bit) compiler,
      5. configures and builds with the windows-debug / windows-release preset.

    Run it from a normal PowerShell (not a 32-bit "Developer PowerShell"), or double-click
    scripts\windows-build.bat.

.PARAMETER Config
    Release (default) or Debug.

.PARAMETER Clean
    Deletes the build folder first (build\windows-release or build\windows-debug).

.PARAMETER VcpkgRoot
    Where vcpkg is, or where to install it. Default: your VCPKG_ROOT variable if it points to
    a full vcpkg clone, otherwise C:\vcpkg.

.EXAMPLE
    .\scripts\windows-build.ps1
.EXAMPLE
    .\scripts\windows-build.ps1 -Config Debug -Clean
#>
param(
    [ValidateSet('Release', 'Debug')]
    [string]$Config = 'Release',
    [switch]$Clean,
    [string]$VcpkgRoot = ''
)

$ErrorActionPreference = 'Stop'

function Write-Step([string]$message) { Write-Host "`n==> $message" -ForegroundColor Cyan }
function Write-Ok([string]$message) { Write-Host "    $message" -ForegroundColor Green }
function Stop-WithError([string]$message) {
    Write-Host "`nERROR: $message" -ForegroundColor Red
    exit 1
}

$repoRoot = Split-Path -Parent $PSScriptRoot
$preset = "windows-$($Config.ToLower())"
$buildDir = Join-Path $repoRoot "build\$preset"

# The Developer Shell overwrites VCPKG_ROOT with the copy bundled in Visual Studio, which
# refuses our vcpkg.json (it asks for a "builtin-baseline"). Read the user's value first.
function Test-FullVcpkg([string]$path) {
    return $path -and (Test-Path (Join-Path $path '.git')) -and
        (Test-Path (Join-Path $path 'scripts\buildsystems\vcpkg.cmake'))
}
if (-not $VcpkgRoot) {
    foreach ($candidate in @(
            [Environment]::GetEnvironmentVariable('VCPKG_ROOT', 'User'),
            [Environment]::GetEnvironmentVariable('VCPKG_ROOT', 'Machine'),
            $env:VCPKG_ROOT)) {
        if (Test-FullVcpkg $candidate) { $VcpkgRoot = $candidate; break }
    }
    if (-not $VcpkgRoot) { $VcpkgRoot = 'C:\vcpkg' }
}

# ---- 1. Visual Studio, 64-bit environment ----

Write-Step 'Visual Studio (64-bit compiler)'

if ($env:VSCMD_ARG_TGT_ARCH -and $env:VSCMD_ARG_TGT_ARCH -ne 'x64') {
    Stop-WithError ("This terminal is a $($env:VSCMD_ARG_TGT_ARCH) (32-bit) Developer Shell. " +
        'Open a normal PowerShell (or double-click scripts\windows-build.bat) and run the script again.')
}

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path $vswhere)) {
    Stop-WithError ('Visual Studio is not installed. Install Visual Studio 2022 (Community is free) ' +
        'with the "Desktop development with C++" workload.')
}
$vsPath = & $vswhere -latest -products * `
    -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vsPath) {
    Stop-WithError ('Visual Studio is installed without the C++ compiler. Open "Visual Studio Installer", ' +
        'click "Modify" and tick the "Desktop development with C++" workload.')
}

if ($env:VSCMD_ARG_TGT_ARCH -ne 'x64') {
    Import-Module (Join-Path $vsPath 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
    Enter-VsDevShell -VsInstallPath $vsPath -SkipAutomaticLocation `
        -DevCmdArguments '-arch=x64 -host_arch=x64' | Out-Null
}
if (-not (Get-Command cl -ErrorAction SilentlyContinue)) {
    Stop-WithError 'cl (the MSVC compiler) is still not found after loading Visual Studio.'
}
Write-Ok "Visual Studio: $vsPath (x64)"

# ---- 2. CMake and Ninja ----

Write-Step 'CMake and Ninja'

$vsCMakeDir = Join-Path $vsPath 'Common7\IDE\CommonExtensions\Microsoft\CMake'
foreach ($dir in @((Join-Path $vsCMakeDir 'CMake\bin'), (Join-Path $vsCMakeDir 'Ninja'))) {
    if ((Test-Path $dir) -and ($env:PATH -notlike "*$dir*")) { $env:PATH = "$dir;$env:PATH" }
}

if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    Stop-WithError ('CMake is not found. In "Visual Studio Installer" > Modify, tick ' +
        '"C++ CMake tools for Windows" (in French: "Outils C++ CMake pour Windows").')
}
if (-not (Get-Command ninja -ErrorAction SilentlyContinue)) {
    Stop-WithError ('Ninja is not found. Tick "C++ CMake tools for Windows" in Visual Studio Installer, ' +
        'or run: winget install Ninja-build.Ninja (then open a new terminal).')
}
$cmakeVersion = [version]'0.0'
if ((cmake --version | Select-Object -First 1) -match '(\d+\.\d+\.\d+)') { $cmakeVersion = [version]$Matches[1] }
if ($cmakeVersion -lt [version]'3.25') {
    Stop-WithError "CMake $cmakeVersion is too old, CMakePresets.json needs 3.25 or newer. Update Visual Studio."
}
Write-Ok "CMake $cmakeVersion, Ninja $(ninja --version)"

# ---- 3. vcpkg ----

Write-Step 'vcpkg'

if (-not (Test-FullVcpkg $VcpkgRoot)) {
    if (Test-Path $VcpkgRoot) {
        Stop-WithError "$VcpkgRoot exists but is not a vcpkg clone. Delete it or pass -VcpkgRoot <another folder>."
    }
    if (-not (Get-Command git -ErrorAction SilentlyContinue)) {
        Stop-WithError 'git is needed to install vcpkg. Install "Git for Windows" and open a new terminal.'
    }
    Write-Ok "Installing vcpkg in $VcpkgRoot (only the first time)..."
    git clone https://github.com/microsoft/vcpkg.git $VcpkgRoot
    if ($LASTEXITCODE -ne 0) { Stop-WithError "git clone of vcpkg into $VcpkgRoot failed." }
}
if (-not (Test-Path (Join-Path $VcpkgRoot 'vcpkg.exe'))) {
    & (Join-Path $VcpkgRoot 'bootstrap-vcpkg.bat') -disableMetrics
    if ($LASTEXITCODE -ne 0) { Stop-WithError 'bootstrap-vcpkg.bat failed.' }
}
$env:VCPKG_ROOT = $VcpkgRoot

# Remember it for next time, so a manual build finds the same vcpkg.
if ([Environment]::GetEnvironmentVariable('VCPKG_ROOT', 'User') -ne $VcpkgRoot) {
    [Environment]::SetEnvironmentVariable('VCPKG_ROOT', $VcpkgRoot, 'User')
}
Write-Ok "vcpkg: $VcpkgRoot"

# ---- 4. Build folder ----

Write-Step "Build folder: build\$preset"

$cache = Join-Path $buildDir 'CMakeCache.txt'
if (-not $Clean -and (Test-Path $cache)) {
    $compilerLine = Select-String -Path $cache -Pattern '^CMAKE_CXX_COMPILER:' | Select-Object -First 1
    if ($compilerLine -and $compilerLine.Line -match 'Hostx86|\\x86\\') {
        Write-Ok 'It was configured with the 32-bit compiler: deleting it.'
        $Clean = $true
    }
}
if ($Clean -and (Test-Path $buildDir)) {
    Remove-Item -Recurse -Force $buildDir
    Write-Ok 'Deleted.'
}

# ---- 5. Configure and build ----

Push-Location $repoRoot
try {
    Write-Step "Configure ($preset). The first time, vcpkg builds SFML: 10 to 20 minutes."
    cmake --preset $preset
    if ($LASTEXITCODE -ne 0) {
        Stop-WithError ("Configure failed. Read the first error above. If it talks about vcpkg, see " +
            "build\$preset\vcpkg-manifest-install.log. If you changed a preset, run again with -Clean.")
    }

    Write-Step "Build ($preset)"
    cmake --build --preset $preset
    if ($LASTEXITCODE -ne 0) { Stop-WithError 'Build failed. Read the first "error" line above.' }
} finally {
    Pop-Location
}

$outDir = Join-Path $buildDir 'R-type'
Write-Step 'Done'
Get-ChildItem -Path $outDir -Filter '*.exe' | ForEach-Object { Write-Ok $_.FullName }
Write-Host "`nRun the server, then the client (from that folder or by double-clicking them)." -ForegroundColor Green
Write-Host 'Allow r-type_server.exe in the Windows firewall prompt, or nobody can connect.' -ForegroundColor Green
