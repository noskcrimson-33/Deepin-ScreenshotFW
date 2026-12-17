param(
    [string]$QtPrefix = 'C:\msys64\ucrt64',
    [string]$BuildDirectory = 'build-windows'
)

$ErrorActionPreference = 'Stop'
$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$buildPath = Join-Path $repoRoot $BuildDirectory
$distPath = Join-Path $repoRoot 'dist'
$stagePath = Join-Path $distPath 'windows'
$stageExe = Join-Path $stagePath 'deepin-screenshot.exe'
$cmake = Join-Path $QtPrefix 'bin\cmake.exe'
$windeployqt = Join-Path $QtPrefix 'bin\windeployqt-qt5.exe'
$compilerRuntime = Join-Path $QtPrefix 'bin'
$bash = 'C:\msys64\usr\bin\bash.exe'
$innoCompiler = Join-Path $env:LOCALAPPDATA 'Programs\Inno Setup 6\ISCC.exe'

foreach ($required in @($cmake, $windeployqt, $innoCompiler)) {
    if (-not (Test-Path -LiteralPath $required)) {
        throw "No se encontró la herramienta requerida: $required"
    }
}
$env:PATH = "$compilerRuntime;$env:PATH"

& $cmake -S $repoRoot -B $buildPath -G Ninja `
    "-DCMAKE_PREFIX_PATH=$QtPrefix" -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE -ne 0) { throw 'Falló la configuración de CMake.' }

& $cmake --build $buildPath --parallel
if ($LASTEXITCODE -ne 0) { throw 'Falló la compilación.' }

$null = New-Item -ItemType Directory -Path $distPath -Force
if (Test-Path -LiteralPath $stagePath) {
    $fullDistPath = [System.IO.Path]::GetFullPath($distPath).TrimEnd('\') + '\'
    $fullStagePath = [System.IO.Path]::GetFullPath($stagePath)
    if (-not $fullStagePath.StartsWith($fullDistPath, [System.StringComparison]::OrdinalIgnoreCase)) {
        throw "La carpeta de preparación sale de dist/: $fullStagePath"
    }
    Remove-Item -LiteralPath $fullStagePath -Recurse -Force
}

& $cmake --install $buildPath --prefix $stagePath
if ($LASTEXITCODE -ne 0) { throw 'Falló la preparación de los archivos instalables.' }

$generatedIcon = Join-Path $buildPath 'deepin-screenshot.ico'
if (-not (Test-Path -LiteralPath $generatedIcon)) {
    throw "No se generó el icono de Windows desde deepin-screenshot.svg: $generatedIcon"
}
Copy-Item -LiteralPath $generatedIcon -Destination (Join-Path $stagePath 'deepin-screenshot.ico') -Force

& $windeployqt --release --compiler-runtime --no-translations --no-angle --no-opengl-sw `
    --dir $stagePath $stageExe
if ($LASTEXITCODE -ne 0) { throw 'windeployqt no pudo copiar las bibliotecas de Qt.' }

# Qt en MSYS2 depende de DLL adicionales que windeployqt no detecta.
# Resolverlas recursivamente para que el instalador funcione sin MSYS2 instalado.
if (-not (Test-Path -LiteralPath $bash)) {
    throw "No se encontró MSYS2 bash para resolver dependencias: $bash"
}
$unixExe = $stageExe.Replace('\', '/').Replace('C:', '/c')
$dependencyLines = & $bash -lc "export PATH=/ucrt64/bin:/usr/bin:`$PATH; ldd '$unixExe'" 2>$null
foreach ($line in $dependencyLines) {
    if ($line -match '=>\s+(/ucrt64/bin/[^ ]+\.dll)\s') {
        $dependencyName = [System.IO.Path]::GetFileName($Matches[1])
        $stagedDependency = Join-Path $stagePath $dependencyName
        if (-not (Test-Path -LiteralPath $stagedDependency)) {
            $sourceDependency = Join-Path $compilerRuntime $dependencyName
            if (-not (Test-Path -LiteralPath $sourceDependency)) {
                throw "No se encontró la dependencia $dependencyName requerida por $stageExe"
            }
            Copy-Item -LiteralPath $sourceDependency -Destination $stagedDependency
        }
    }
}

& $innoCompiler "/DStageDir=$stagePath" "/O$distPath" `
    "/FDeepinScreenshot-Setup-4.0.0" (Join-Path $PSScriptRoot 'installer.iss')
if ($LASTEXITCODE -ne 0) { throw 'Inno Setup no pudo crear el instalador.' }

Write-Host "Instalador creado: $(Join-Path $distPath 'DeepinScreenshot-Setup-4.0.0.exe')"
