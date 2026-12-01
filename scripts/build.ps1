<#
.SYNOPSIS
    构建 tmv（Windows / MSVC / Ninja）。

.DESCRIPTION
    1. 找到 vcvars64.bat（Visual Studio 的 MSVC 环境）
    2. 在它的环境里执行 cmake --preset <preset> + cmake --build --preset <preset>
    3. 打印产物路径

    产物固定是 build\tmv.exe（release）或 build-debug\tmv.exe（debug）。
    默认 /W4 /WX：任何警告都会让构建失败（SPEC §2 的零警告要求）。

.EXAMPLE
    .\scripts\build.ps1
    .\scripts\build.ps1 -Preset debug
    .\scripts\build.ps1 -Fresh
#>
[CmdletBinding()]
param(
    [ValidateSet('release', 'debug', 'clang')]
    [string]$Preset = 'release',

    # 删掉构建目录再配一次
    [switch]$Fresh,

    # 手动指定 vcvars64.bat（自动探测失败时用）
    [string]$Vcvars
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Push-Location $root
try {
    if (-not $Vcvars) {
        $roots = @()
        if ($env:ProgramFiles) { $roots += $env:ProgramFiles }
        if (${env:ProgramFiles(x86)}) { $roots += ${env:ProgramFiles(x86)} }
        $roots += 'D:\Software'
        $roots += 'C:\'

        $found = @()
        foreach ($r in $roots) {
            $vsDir = Join-Path $r 'Microsoft Visual Studio'
            if (-not (Test-Path -LiteralPath $vsDir)) { continue }
            foreach ($edition in Get-ChildItem -LiteralPath $vsDir -Directory -ErrorAction SilentlyContinue) {
                $candidate = Join-Path $edition.FullName 'VC\Auxiliary\Build\vcvars64.bat'
                if (Test-Path -LiteralPath $candidate) { $found += $candidate }
            }
        }
        $found = @($found | Sort-Object -Descending | Select-Object -Unique)
        if ($found.Count -gt 0) { $Vcvars = $found[0] }
    }

    if (-not $Vcvars -or -not (Test-Path -LiteralPath $Vcvars)) {
        Write-Host 'MISS  找不到 vcvars64.bat：没装 Visual Studio 的 C++ 桌面开发工作负载？' -ForegroundColor Red
        Write-Host '      装好之后重跑，或者 .\scripts\build.ps1 -Vcvars "C:\...\vcvars64.bat"' -ForegroundColor Red
        exit 2
    }

    $buildDir = switch ($Preset) {
        'debug' { 'build-debug' }
        'clang' { 'build-clang' }
        default { 'build' }
    }
    if ($Fresh -and (Test-Path -LiteralPath $buildDir)) {
        Remove-Item -LiteralPath $buildDir -Recurse -Force
    }

    Write-Host "==> vcvars : $Vcvars"
    Write-Host "==> preset  : $Preset   (输出 $buildDir\tmv.exe)"
    Write-Host ''

    # 行内一次完成：vcvars 的横幅丢掉，失败立刻停（&& 短路）
    $script = 'call "{0}" >nul 2>&1 && cmake --preset {1} && cmake --build --preset {1}' -f $Vcvars, $Preset
    cmd /c $script
    $code = $LASTEXITCODE

    Write-Host ''
    if ($code -ne 0) {
        Write-Host "构建失败（退出码 $code）" -ForegroundColor Red
        exit $code
    }

    $exe = Join-Path $root (Join-Path $buildDir 'tmv.exe')
    if (Test-Path -LiteralPath $exe) {
        Write-Host "OK  $exe" -ForegroundColor Green
        Write-Host "    试一下： & '$exe' --help"
    } else {
        Write-Host "怪了：构建成功但没找到 $exe" -ForegroundColor Yellow
        exit 1
    }
}
finally {
    Pop-Location
}