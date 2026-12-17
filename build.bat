@echo off
setlocal enableextensions

if not exist dist mkdir dist

where cl.exe >nul 2>&1
if errorlevel 1 call :init_vs
if errorlevel 1 exit /b 1

rc.exe /nologo /i assets /fo dist\agent_watchdog.res src\agent_watchdog.rc
if errorlevel 1 exit /b 1

cl.exe /nologo /c /utf-8 /O1 /Os /GL /GS- /Gy /Gw /W4 /WX /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /Fodist\agent_watchdog.obj src\agent_watchdog.c
if errorlevel 1 exit /b 1

link.exe /nologo /NODEFAULTLIB /SUBSYSTEM:WINDOWS /ENTRY:WinMainCRTStartup /LTCG /OPT:REF /OPT:ICF /MERGE:.rdata=.text /DYNAMICBASE /NXCOMPAT /DEBUG:NONE /OUT:dist\AgentWatchdog.exe dist\agent_watchdog.obj dist\agent_watchdog.res kernel32.lib user32.lib gdi32.lib shell32.lib advapi32.lib
if errorlevel 1 exit /b 1

where pwsh >nul 2>&1
if errorlevel 1 goto :pack_ps5
pwsh -NoProfile -Command "Add-Type -AssemblyName System.IO.Compression.FileSystem; $z='dist\AgentWatchdog_v1.1.1.zip'; if(Test-Path $z){Remove-Item $z -Force}; $zip=[System.IO.Compression.ZipFile]::Open($z,[System.IO.Compression.ZipArchiveMode]::Create); [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,'dist\AgentWatchdog.exe','AgentWatchdog.exe',[System.IO.Compression.CompressionLevel]::SmallestSize)|Out-Null; $zip.Dispose()"
goto :pack_done
:pack_ps5
powershell -NoProfile -Command "Compress-Archive -Path 'dist\AgentWatchdog.exe' -DestinationPath 'dist\AgentWatchdog_v1.1.1.zip' -CompressionLevel Optimal -Force"
:pack_done
if errorlevel 1 exit /b 1

for %%F in (dist\AgentWatchdog.exe dist\AgentWatchdog_v1.1.1.zip) do echo Built %%F : %%~zF bytes
exit /b 0

:init_vs
set "VSDIR="
if not exist "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" goto :vs_fallback
pushd "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
for /f "usebackq delims=" %%I in (`vswhere.exe -latest -prerelease -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%I"
popd
:vs_fallback
if defined VSDIR goto :vs_check
if exist "%ProgramFiles%\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" set "VSDIR=%ProgramFiles%\Microsoft Visual Studio\18\Community"
if exist "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" set "VSDIR=%ProgramFiles%\Microsoft Visual Studio\2022\Community"
if exist "%ProgramFiles%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" set "VSDIR=%ProgramFiles%\Microsoft Visual Studio\2022\BuildTools"
:vs_check
if not exist "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" (
    echo ERROR: vcvars64.bat not found under "%VSDIR%".
    exit /b 1
)
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul
exit /b 0
