param([switch]$Verify)

$ErrorActionPreference = 'Stop'
$dist = Join-Path $PSScriptRoot 'dist'
New-Item -ItemType Directory -Force -Path $dist | Out-Null

Push-Location $PSScriptRoot
try {
    if ($Verify) {
        foreach ($file in 'extension.js', 'compiler.js', 'media/preview.js') {
            node --check $file
            if ($LASTEXITCODE) { throw "Syntax check failed for $file" }
        }
        node --test tests/preview.test.js
        if ($LASTEXITCODE) { throw 'Preview verification failed.' }
    }
    npx --yes --package '@vscode/vsce@3.6.0' vsce package --target win32-x64 --no-dependencies `
        --allow-missing-repository --out $dist
    if ($LASTEXITCODE) { throw 'Packaging the VSIX failed.' }
} finally {
    Pop-Location
}
