<#
.SYNOPSIS
    Formats every tracked .cpp/.hpp file with the exact clang-format version used by the CI.

.DESCRIPTION
    Windows version of scripts/format.sh. The first run installs clang-format in .tools\
    (ignored by git). It needs Python 3 (https://www.python.org, tick "Add python.exe to PATH").

.PARAMETER Check
    Only check, like the CI. Prints nothing when everything is formatted.

.EXAMPLE
    .\scripts\format.ps1
.EXAMPLE
    .\scripts\format.ps1 -Check
#>
param([switch]$Check)

$ErrorActionPreference = 'Stop'

# Keep this version in sync with scripts/format.sh.
$Version = '18.1.3'

$root = (git rev-parse --show-toplevel).Trim()
$tools = Join-Path $root ".tools\clang-format-$Version"
$clangFormat = Join-Path $tools 'Scripts\clang-format.exe'

if (-not (Test-Path $clangFormat)) {
    Write-Host "Installing clang-format $Version in .tools\ (only the first time)..."
    if (Get-Command py -ErrorAction SilentlyContinue) { $pythonArgs = @('-3', '-m', 'venv', $tools); $python = 'py' }
    elseif (Get-Command python -ErrorAction SilentlyContinue) { $pythonArgs = @('-m', 'venv', $tools); $python = 'python' }
    else {
        Write-Host 'ERROR: Python 3 is needed. Install it from https://www.python.org and tick "Add python.exe to PATH".' -ForegroundColor Red
        exit 1
    }
    & $python @pythonArgs
    if ($LASTEXITCODE -eq 0) { & (Join-Path $tools 'Scripts\pip.exe') install --quiet "clang-format==$Version" }
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path $clangFormat)) {
        Remove-Item -Recurse -Force $tools -ErrorAction SilentlyContinue
        Write-Host "ERROR: could not install clang-format $Version." -ForegroundColor Red
        exit 1
    }
}

Push-Location $root
try {
    $files = @(git ls-files '*.cpp' '*.hpp')
    $failed = $false
    # Small batches, to stay under the Windows command line length limit.
    for ($i = 0; $i -lt $files.Count; $i += 40) {
        $batch = $files[$i..([Math]::Min($i + 39, $files.Count - 1))]
        if ($Check) { & $clangFormat --dry-run --Werror @batch } else { & $clangFormat -i @batch }
        if ($LASTEXITCODE -ne 0) { $failed = $true }
    }
} finally {
    Pop-Location
}

if ($failed) { exit 1 }
if (-not $Check) { Write-Host "Formatted with clang-format $Version. Review with 'git diff', then commit." }
