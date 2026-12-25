@echo off
title MOONACID on M-VAVE FM-1 Emulator (fm1-live)
cd /d "%~dp0"
if not exist "build\moonacid.fwsc" (
    echo [ERRO] Firmware build\moonacid.fwsc nao encontrado!
    pause
    exit /b 1
)
echo Iniciando fm1-live com MOONACID Firmware (build\moonacid.fwsc)...
start "" "out\fm1-emu\bin\fm1-emu-0.6.0-windows-x86_64\fm1-live.exe" --fwsc "build\moonacid.fwsc"
