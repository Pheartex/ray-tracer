@echo off
title Isin izleyici
cd /d "%~dp0"
where node >nul 2>nul
if errorlevel 1 (
  echo Node.js bulunamadi: https://nodejs.org
  echo Site simdilik yalnizca metin ve goruntulerle aciliyor.
  start "" "site\index.html"
  pause
  exit /b
)
node web\araclar\sun.mjs
if errorlevel 1 pause
