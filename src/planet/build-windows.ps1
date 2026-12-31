#requires -Version 5.1
[CmdletBinding()]
param(
    [string]$ToolRoot = 'D:\ObserverEnv',
    [string]$BuildDir = 'build-planet',
    [string]$CacheDir,
    [switch]$Offline,
    [switch]$SetupOnly
)
$ErrorActionPreference = 'Stop'
if ($env:OS -ne 'Windows_NT' -or -not [Environment]::Is64BitProcess) {
    throw 'Run in x64 Windows PowerShell or PowerShell 7.'
}
$repo = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..')).Path
$ToolRoot = [IO.Path]::GetFullPath($ToolRoot)
if (!$CacheDir) { $CacheDir = Join-Path $ToolRoot 'downloads' }
if (![IO.Path]::IsPathRooted($BuildDir)) { $BuildDir = Join-Path $repo $BuildDir }
$BuildDir = [IO.Path]::GetFullPath($BuildDir)
$tools = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'windows-tools.json') -Raw | ConvertFrom-Json
$oldPath,$oldCxx,$oldTemp,$oldTmp = $env:Path,$env:CXX,$env:TEMP,$env:TMP
function Invoke-CheckedCommand([string]$File,[string[]]$Options) {
    & $File @Options
    if ($LASTEXITCODE -ne 0) { throw "$File exited with code $LASTEXITCODE" }
}
function Install-ObserverTool($Spec) {
    $dir = Join-Path $ToolRoot $Spec.folder
    $exe = Join-Path $dir $Spec.exe
    if (!(Test-Path -LiteralPath $exe -PathType Leaf)) {
        if (Test-Path -LiteralPath $dir) { throw "Incomplete existing tool directory, not overwritten: $dir" }
        $zip = Join-Path $CacheDir ($Spec.key + '.zip')
        if (!(Test-Path -LiteralPath $zip -PathType Leaf)) {
            if ($Offline) { throw "Offline package missing: $zip" }
            $part = "$zip.$([guid]::NewGuid()).part"
            Write-Host "Downloading $($Spec.url)"
            Invoke-WebRequest -UseBasicParsing -Uri $Spec.url -OutFile $part
            if ((Get-FileHash -LiteralPath $part -Algorithm SHA256).Hash -ne $Spec.sha256) {
                throw "Downloaded file checksum mismatch: $part"
            }
            Move-Item -LiteralPath $part -Destination $zip
        }
        if ((Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash -ne $Spec.sha256) {
            throw "Cached file checksum mismatch: $zip"
        }
        $staging = Join-Path $ToolRoot ('.install-' + [guid]::NewGuid())
        [void][IO.Directory]::CreateDirectory($staging)
        Invoke-CheckedCommand "$env:SystemRoot\System32\tar.exe" @('-xf',$zip,'-C',$staging)
        $source = $staging
        if ($Spec.prefix) { $source = Join-Path $staging $Spec.prefix }
        if (!(Test-Path -LiteralPath (Join-Path $source $Spec.exe) -PathType Leaf)) {
            throw "Unexpected archive layout: $zip"
        }
        [IO.Directory]::Move($source,$dir)
        if ($Spec.prefix) { [IO.Directory]::Delete($staging,$false) }
        Write-Host "Installed $($Spec.key) from SHA256-verified package"
    }
    $out = & $exe --version
    if ($LASTEXITCODE -ne 0 -or !(($out -join ' ').Contains($Spec.version))) {
        throw "Tool version mismatch: $exe expected $($Spec.version). Choose a separate -ToolRoot."
    }
    Write-Host "$exe -> $(@($out)[0])"
}
try {
    [void][IO.Directory]::CreateDirectory($CacheDir)
    $env:TEMP = Join-Path $ToolRoot 'temp'
    [void][IO.Directory]::CreateDirectory($env:TEMP)
    $env:TMP = $env:TEMP
    foreach ($spec in $tools) { Install-ObserverTool $spec }
    $env:Path = "$ToolRoot\llvm\bin;$ToolRoot\cmake\bin;$ToolRoot\ninja;$ToolRoot\git\cmd;$oldPath"
    $env:CXX = Join-Path $ToolRoot 'llvm\bin\clang++.exe'
    $bin = Join-Path $ToolRoot 'cmake\bin'
    Invoke-CheckedCommand "$bin\ctest.exe" @('--version')
    if (!$SetupOnly) {
        $cache = Join-Path $BuildDir 'CMakeCache.txt'
        if (Test-Path -LiteralPath $cache) {
            $compiler = Select-String -LiteralPath $cache -Pattern '^CMAKE_CXX_COMPILER:[^=]+=(.*)$'
            if (!$compiler -or [IO.Path]::GetFullPath($compiler.Matches[0].Groups[1].Value) -ne $env:CXX) {
                throw 'Existing build uses another compiler. Select a new -BuildDir.'
            }
        }
        Invoke-CheckedCommand "$bin\cmake.exe" @('-S',$repo,'-B',$BuildDir,'-G','Ninja','-DCMAKE_BUILD_TYPE=Release',"-DCMAKE_MAKE_PROGRAM=$ToolRoot\ninja\ninja.exe")
        Invoke-CheckedCommand "$bin\cmake.exe" @('--build',$BuildDir,'-j','3')
        Invoke-CheckedCommand "$bin\ctest.exe" @('--test-dir',$BuildDir,'--output-on-failure')
        Invoke-CheckedCommand "$BuildDir\src\planet\observer_planet.exe" @('dry','--n','8')
    }
} finally {
    $env:Path,$env:CXX,$env:TEMP,$env:TMP = $oldPath,$oldCxx,$oldTemp,$oldTmp
}
