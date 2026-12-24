# Run with pwsh -File tests/test-host.ps1. Dependencies are confined to build/.
$ErrorActionPreference = 'Stop'
Push-Location (Join-Path $PSScriptRoot '..')
try {
    New-Item -ItemType Directory -Force -Path .\build | Out-Null
    g++ -std=c++03 -Wall -Wextra -pedantic tests/test_catalog.cpp -o build/test_catalog.exe
    if ($LASTEXITCODE) { throw 'Catalog test build failed' }
    & .\build\test_catalog.exe
    if ($LASTEXITCODE) { throw 'Catalog tests failed' }

    $qt = Join-Path (Resolve-Path .\build).Path 'qt6-test'
    if (!(Test-Path -LiteralPath "$qt\PySide6\rcc.exe")) {
        py -m pip install --only-binary=:all: --target $qt PySide6-Essentials
        if ($LASTEXITCODE) { throw 'Install PySide6-Essentials for the QML tests' }
    }
    $env:PYTHONPATH = $qt + [IO.Path]::PathSeparator + (Resolve-Path .\build).Path
    $env:QT_QPA_PLATFORM = 'offscreen'
    $env:QT_QUICK_BACKEND = 'software'
    & "$qt\PySide6\rcc.exe" -g python project/SensusCapture.qrc -o build/capture_assets.py
    if ($LASTEXITCODE) { throw 'QML resources failed to compile' }
    py -B tests/test_layout.py
    if ($LASTEXITCODE) { throw 'QML tests failed' }
} finally {
    Pop-Location
}
