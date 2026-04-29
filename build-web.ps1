param(
    [string]$OutDir = "build/web"
)

$ErrorActionPreference = "Stop"

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

$outputFile = Join-Path $OutDir "index.html"

emcc main.cpp loadg.cpp DxLib.cpp `
    -std=c++17 `
    -O2 `
    --use-port=sdl2 `
    --use-port=sdl2_gfx `
    --use-port=sdl2_image:formats=png `
    --use-port=sdl2_mixer:formats=ogg `
    --use-port=sdl2_ttf `
    --preload-file res `
    --preload-file BGM `
    --preload-file SE `
    --shell-file web/shell.html `
    -sALLOW_MEMORY_GROWTH=1 `
    -sENVIRONMENT=web `
    -o $outputFile

if ($LASTEXITCODE -ne 0) {
    throw "emcc failed with exit code $LASTEXITCODE"
}

Write-Host "Built $outputFile"
