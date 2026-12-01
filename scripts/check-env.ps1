<#
.SYNOPSIS
    构建环境自检：确认这台机器能把 tmv 建起来并跑起来。

.DESCRIPTION
    只读，不安装任何东西。逐项打印 OK / WARN / MISS，最后给结论。
    退出码：0 = 没有阻塞项；2 = 有 MISS（按提示补齐再回来）。

.EXAMPLE
    .\scripts\check-env.ps1
#>
[CmdletBinding()]
param()

$ErrorActionPreference = 'Continue'

$script:blocks = 0
$script:warns = 0

function Ok([string]$msg)   { Write-Host ("  {0,-5} {1}" -f 'OK', $msg) -ForegroundColor Green }
function Warn([string]$msg) { Write-Host ("  {0,-5} {1}" -f 'WARN', $msg) -ForegroundColor Yellow; $script:warns++ }
function Miss([string]$msg) { Write-Host ("  {0,-5} {1}" -f 'MISS', $msg) -ForegroundColor Red; $script:blocks++ }
function Info([string]$msg) { Write-Host ("  {0,-5} {1}" -f 'INFO', $msg) }

# 取一个控制台程序的版本串。输出重定向交给 cmd 做，避免把子进程的 stdout 接到管道上。
function Get-VersionText([string]$exe, [string]$argLine) {
    if (-not (Test-Path -LiteralPath $exe)) { return $null }
    $tmp = Join-Path ([System.IO.Path]::GetTempPath()) ('tmv-env-' + [guid]::NewGuid().ToString('N') + '.txt')
    try {
        $line = '"{0}" {1} > "{2}" 2>&1' -f $exe, $argLine, $tmp
        cmd /c $line
        if (Test-Path -LiteralPath $tmp) {
            return ((Get-Content -LiteralPath $tmp -Raw -ErrorAction SilentlyContinue) -as [string])
        }
    }
    catch { return $null }
    finally {
        if (Test-Path -LiteralPath $tmp) { Remove-Item -LiteralPath $tmp -Force -ErrorAction SilentlyContinue }
    }
    return $null
}

Write-Host ''
Write-Host '== 系统 ==' -ForegroundColor Cyan
$os = [System.Environment]::OSVersion
$is64 = [System.Environment]::Is64BitOperatingSystem
Write-Host ("  {0,-5} {1}（build {2}）" -f 'INFO', $os.VersionString, $os.Version.Build)
if (-not $is64) { Miss '需要 x64 Windows（SPEC §1）' } else { Ok 'x64' }
if ($os.Version.Build -ge 22000) { Ok 'Windows 11（目标终端 Windows Terminal）' }
elseif ($os.Version.Build -ge 19044) { Ok 'Windows 10 21H2+（最低要求，SPEC §1）' }
else { Miss '低于 Windows 10 21H2，SPEC §1 不支持' }

Write-Host ''
Write-Host '== Visual Studio / MSVC ==' -ForegroundColor Cyan
$vcvars = $null
$vsRoots = @()
if ($env:ProgramFiles) { $vsRoots += $env:ProgramFiles }
if (${env:ProgramFiles(x86)}) { $vsRoots += ${env:ProgramFiles(x86)} }
$vsRoots += 'D:\Software'
$vsRoots += 'C:\'
$hits = @()
foreach ($r in $vsRoots) {
    $vsDir = Join-Path $r 'Microsoft Visual Studio'
    if (-not (Test-Path -LiteralPath $vsDir)) { continue }
    foreach ($edition in Get-ChildItem -LiteralPath $vsDir -Directory -ErrorAction SilentlyContinue) {
        $c = Join-Path $edition.FullName 'VC\Auxiliary\Build\vcvars64.bat'
        if (Test-Path -LiteralPath $c) { $hits += $c }
    }
}
$hits = @($hits | Sort-Object -Descending | Select-Object -Unique)
if ($hits.Count -gt 0) {
    $vcvars = $hits[0]
    $vsInstall = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $vcvars)))
    Ok "vcvars64.bat : $vcvars"
    Ok "VS 安装位置  : $vsInstall"

    $msvcRoot = Join-Path $vsInstall 'VC\Tools\MSVC'
    $toolsets = @(Get-ChildItem -LiteralPath $msvcRoot -Directory -ErrorAction SilentlyContinue)
    if ($toolsets.Count -gt 0) {
        $latest = $toolsets | Sort-Object Name -Descending | Select-Object -First 1
        $cl = Join-Path $latest.FullName 'bin\Hostx64\x64\cl.exe'
        if (Test-Path -LiteralPath $cl) {
            $verText = Get-VersionText $cl ''
            if ($verText -and $verText -match 'Version\s+([0-9]+\.[0-9]+\.[0-9]+)') {
                Ok ("cl.exe $($Matches[1])（toolset $($latest.Name)）")
            } else {
                Ok "cl.exe 存在（toolset $($latest.Name)）"
            }
        } else {
            Miss "没找到 cl.exe（$cl）—— 装「使用 C++ 的桌面开发」工作负载"
        }
    } else {
        Miss "没有 MSVC 工具集（$msvcRoot）"
    }
} else {
    Miss '没找到 Visual Studio（需要 MSVC 19.3x+ 与 x64 工具链）'
}

Write-Host ''
Write-Host '== Windows SDK（WASAPI + 控制台）==' -ForegroundColor Cyan
$sdkRoots = @()
$reg = Get-ItemProperty 'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Microsoft SDKs\Windows\v10.0' -ErrorAction SilentlyContinue
if ($reg -and $reg.InstallationFolder) { $sdkRoots += $reg.InstallationFolder }
foreach ($c in @('D:\Windows Kits\10', 'C:\Program Files (x86)\Windows Kits\10', 'C:\Program Files\Windows Kits\10')) {
    if (Test-Path -LiteralPath $c) { $sdkRoots += $c }
}
$sdkRoots = $sdkRoots | Select-Object -Unique
$sdkOk = $false
foreach ($root in $sdkRoots) {
    $incRoot = Join-Path $root 'Include'
    $libRoot = Join-Path $root 'Lib'
    if (-not (Test-Path -LiteralPath $incRoot)) { continue }
    $versions = @(Get-ChildItem -LiteralPath $incRoot -Directory -ErrorAction SilentlyContinue | Sort-Object Name -Descending)
    foreach ($v in $versions) {
        $um = Join-Path $v.FullName 'um'
        $hasAudio = (Test-Path -LiteralPath (Join-Path $um 'audioclient.h')) -and
                    (Test-Path -LiteralPath (Join-Path $um 'mmdeviceapi.h'))
        $libDir = Join-Path (Join-Path $libRoot $v.Name) 'um\x64'
        $hasLibs = (Test-Path -LiteralPath (Join-Path $libDir 'ole32.lib')) -and
                   (Test-Path -LiteralPath (Join-Path $libDir 'avrt.lib')) -and
                   (Test-Path -LiteralPath (Join-Path $libDir 'uuid.lib'))
        if ($hasAudio -and $hasLibs) {
            Ok "Windows SDK $($v.Name)（$root）：audioclient.h / mmdeviceapi.h / ole32 / avrt 齐备"
            $sdkOk = $true
            break
        }
    }
    if ($sdkOk) { break }
}
if (-not $sdkOk) {
    Miss '没找到带 WASAPI 头/库的 Windows SDK 10（装 VS 时勾上「Windows 10/11 SDK」）'
}

Write-Host ''
Write-Host '== 构建工具 ==' -ForegroundColor Cyan
$cmake = (Get-Command cmake -ErrorAction SilentlyContinue)
if ($cmake) {
    $text = Get-VersionText $cmake.Source '--version'
    if ($text -and $text -match 'cmake version ([0-9]+\.[0-9]+\.[0-9]+)') {
        $v = [version]$Matches[1]
        if ($v -ge [version]'3.20') {
            Ok "cmake $v"
            if ($v -ge [version]'4.2') {
                Info '带 Visual Studio 18 2026 生成器：cmake --preset vs 可直接用（不依赖 vcvars）'
            } else {
                Info '低于 4.2：没有 VS 2026 生成器，只能用 Ninja 预设（不影响开发）'
            }
        } else {
            Miss "cmake $v 太低，需要 >= 3.20"
        }
    } else {
        Warn 'cmake 在，但版本读不出来'
    }
} else {
    Miss '没有 cmake（需要 >= 3.20）'
}

$ninja = Get-Command ninja -ErrorAction SilentlyContinue
if ($ninja) {
    $text = Get-VersionText $ninja.Source '--version'
    if ($text -and $text.Trim().Length -gt 0) { Ok "ninja $($text.Trim())" } else { Ok 'ninja 在' }
} else {
    Miss '没有 ninja（预设用 Ninja 生成器；装 VS 时自带，或 winget install Ninja-build.Ninja）'
}

Write-Host ''
Write-Host '== 可选 ==' -ForegroundColor Cyan
$py = Get-Command python -ErrorAction SilentlyContinue
if ($py) {
    $text = Get-VersionText $py.Source '--version'
    Ok "python $($text.Trim())（跑 tools\make_test_wav.py 造测试素材）"
} else {
    Warn '没有 python：测试素材要自己准备'
}

$git = Get-Command git -ErrorAction SilentlyContinue
if ($git) { Ok 'git' } else { Warn '没有 git' }

$clang = Get-Command clang -ErrorAction SilentlyContinue
if ($clang) {
    $text = Get-VersionText $clang.Source '--version'
    if ($text -and $text -match 'version ([0-9]+)\.') {
        $major = [int]$Matches[1]
        if ($major -lt 22) {
            Warn "clang $major 装上也用不了：本机 MSVC 14.5x 的 STL 要求 Clang >= 22，clang-cl 会 static_assert 失败 → 走 MSVC cl"
        } else {
            Ok "clang $major（可选：.\scripts\build.ps1 -Preset clang 做第二套编译器自检）"
        }
    } else {
        Info '有 clang，但版本读不出来'
    }
} else {
    Write-Host '  INFO  没有 clang（不需要）'
}

Write-Host ''
Write-Host '== 目标终端 / 音频设备 ==' -ForegroundColor Cyan
$wt = Get-Command wt -ErrorAction SilentlyContinue
if ($wt) { Ok "Windows Terminal 已安装（$($wt.Source)）" } else { Warn '没有 Windows Terminal：老控制台可能不支持部分 VT 序列' }
if ($env:WT_SESSION) { Ok '当前就在 Windows Terminal 里跑' } else { Write-Host '  INFO  当前会话不在 Windows Terminal 里（不影响构建）' }

$sound = Get-CimInstance Win32_SoundDevice -ErrorAction SilentlyContinue
if ($sound -and @($sound).Count -gt 0) {
    Ok "声音设备 $(@($sound).Count) 个（WASAPI 共享模式至少需要一个默认渲染端点）"
} else {
    Warn '没查到声音设备：只能 --no-audio 跑静音可视化'
}

Write-Host ''
if ($script:blocks -eq 0) {
    Write-Host "结论：环境就绪 —— .\scripts\build.ps1" -ForegroundColor Green
    exit 0
} else {
    Write-Host "结论：有 $($script:blocks) 个阻塞项，先按上面的提示补齐（WARN 不阻塞）" -ForegroundColor Red
    exit 2
}