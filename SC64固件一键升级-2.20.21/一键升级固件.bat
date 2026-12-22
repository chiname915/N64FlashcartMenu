@echo off
setlocal EnableExtensions
chcp 936 >nul
title SC64 固件一键升级 2.20.21

set "SELF=%~f0"
fltmc >nul 2>&1
if errorlevel 1 (
    echo 正在请求管理员权限，请在弹出的窗口点击“是”……
    powershell -NoProfile -ExecutionPolicy Bypass -Command "Start-Process -FilePath $env:SELF -Verb RunAs"
    exit /b
)

cd /d "%~dp0"
set "FIRMWARE=sc64-firmware-2.20.21.bin"
set "DEPLOYER=sc64deployer.exe"
set "DRIVER_DIR=driver\CDM-v2.12.36.20-WHQL-Certified"
set "BACKUP_DIR=backup"

echo ============================================================
echo   SC64 固件一键升级 2.20.21
echo   本版更新：新增关闭 RTC 功能
echo ============================================================
echo.
echo 请确认以下事项：
echo   1. SC64 卡带已经从 N64 主机上拔出
echo   2. 使用 USB-C 数据线把 SC64 直接连接到电脑
echo   3. 不需要插 microSD 卡，也不需要打开 N64
echo   4. 升级过程中不要拔掉 USB 线
echo.

if not exist "%DEPLOYER%" goto missing
if not exist "%FIRMWARE%" goto missing

echo 正在校验固件文件……
"%DEPLOYER%" firmware info "%FIRMWARE%" >nul 2>&1
if errorlevel 1 (
    echo.
    echo [错误] 固件文件校验失败，文件可能损坏。
    pause
    exit /b 1
)

if not exist "%BACKUP_DIR%" mkdir "%BACKUP_DIR%"

echo 正在安装 FTDI USB 驱动……
if exist "%DRIVER_DIR%\ftdibus.inf" (
    pnputil /add-driver "%DRIVER_DIR%\ftdibus.inf" /install >>"%BACKUP_DIR%\driver-install.log" 2>&1
    if errorlevel 1 pnputil -i -a "%DRIVER_DIR%\ftdibus.inf" >>"%BACKUP_DIR%\driver-install.log" 2>&1
)
if exist "%DRIVER_DIR%\ftdiport.inf" (
    pnputil /add-driver "%DRIVER_DIR%\ftdiport.inf" /install >>"%BACKUP_DIR%\driver-install.log" 2>&1
    if errorlevel 1 pnputil -i -a "%DRIVER_DIR%\ftdiport.inf" >>"%BACKUP_DIR%\driver-install.log" 2>&1
)
echo 驱动安装完成。

echo.
echo 正在等待检测 SC64 设备……
echo 如果长时间没有反应，请检查 USB-C 线是否支持数据传输。
:wait_device
"%DEPLOYER%" list >nul 2>&1
if errorlevel 1 (
    timeout /t 2 /nobreak >nul
    goto wait_device
)

echo 已检测到 SC64！
for /f "delims=" %%T in ('powershell -NoProfile -Command "Get-Date -Format yyyyMMdd-HHmmss"') do set "STAMP=%%T"
if not defined STAMP set "STAMP=manual"
set "BACKUP_FILE=%BACKUP_DIR%\firmware-backup-%STAMP%.bin"

echo.
echo [1/2] 正在备份当前固件……
"%DEPLOYER%" firmware backup "%BACKUP_FILE%"
if errorlevel 1 goto backup_fail
if not exist "%BACKUP_FILE%" goto backup_fail
echo 备份完成：%BACKUP_FILE%

echo.
echo [2/2] 正在写入新固件，请勿拔掉 USB 线……
echo y| "%DEPLOYER%" firmware update "%FIRMWARE%"
if errorlevel 1 goto update_fail

echo.
echo 升级命令已完成，正在等待设备重新连接……
timeout /t 3 /nobreak >nul
for /l %%I in (1,1,15) do (
    "%DEPLOYER%" info >"%BACKUP_DIR%\device-info.txt" 2>&1
    if not errorlevel 1 goto success
    timeout /t 1 /nobreak >nul
)
goto success_unknown

:success
echo.
echo ============================================================
echo   升级成功！当前设备信息：
echo ============================================================
type "%BACKUP_DIR%\device-info.txt"
echo.
echo 现在可以拔掉 USB 线，把 SC64 插回 N64 使用。
pause
exit /b 0

:success_unknown
echo.
echo 固件写入已完成，但暂时没有读取到设备信息。
echo 请拔插一次 USB 线后重新运行本程序查看版本。
pause
exit /b 0

:missing
echo.
echo [错误] 缺少必要文件：sc64deployer.exe 或 %FIRMWARE%
echo 请确认整个文件夹完整解压，不要只复制 bat 文件。
pause
exit /b 1

:backup_fail
echo.
echo [错误] 备份当前固件失败，已停止升级，没有写入新固件。
echo 请确认 USB 线和 SC64 连接正常后重试。
pause
exit /b 1

:update_fail
echo.
echo [错误] 固件写入失败。
echo 请保持 SC64 连接，尝试重新运行本程序；如果仍然失败，请换一根支持数据传输的 USB-C 线。
pause
exit /b 1
