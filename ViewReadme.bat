@echo off
cd /d "%~dp0"

where pandoc >nul 2>&1
if errorlevel 1 (
    echo Pandoc is not installed or is not in PATH.
    pause
    exit /b 1
)

pandoc README.md -f gfm -t html5 --standalone --metadata title="ManpWIN README" -o "%TEMP%\ManpWIN_README.html" --embed-resources

if errorlevel 1 (
    echo README conversion failed.
    pause
    exit /b 1
)

start "" "%TEMP%\ManpWIN_README.html"
