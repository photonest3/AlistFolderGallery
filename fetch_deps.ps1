# 获取 httpd 依赖：cpp-httplib 单头文件
# 在“有网络”的机器上运行（开发机 / CI），沙箱环境无网络。
# 用法：在仓库根目录执行  .\fetch_deps.ps1
$ErrorActionPreference = "Stop"

$ver = "v0.15.3"
$url = "https://github.com/yhirose/cpp-httplib/raw/$ver/httplib.h"
$dest = "httpd/thirdparty/httplib.h"

New-Item -ItemType Directory -Force -Path (Split-Path $dest) | Out-Null

Write-Host "Downloading cpp-httplib $ver -> $dest"
Invoke-WebRequest -Uri $url -OutFile $dest -UseBasicParsing

if (Test-Path $dest) {
    Write-Host "OK: $((Get-Item $dest).Length) bytes"
} else {
    Write-Error "下载失败，请手动下载 $url 并保存到 $dest"
}
