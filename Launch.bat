@echo off
setlocal
set "UE=%ProgramFiles%\Epic Games\UE_5.8"
for /f "tokens=2,*" %%A in ('reg query "HKLM\SOFTWARE\EpicGames\Unreal Engine\5.8" /v InstalledDirectory 2^>nul') do set "UE=%%B"
if not exist "%UE%\Engine\Build\BatchFiles\Build.bat" (
 echo Cannot find Unreal 5.8. See START.txt for manual launch.
 pause
 exit /b 1
)
call "%UE%\Engine\Build\BatchFiles\Build.bat" SlipringEditor Win64 Development -Project="%~dp0Slipring.uproject" -WaitMutex
if errorlevel 1 (
 echo Build failed. Check the first error above.
 pause
 exit /b 1
)
if not exist "%~dp0Content\M_Transit07.uasset" (
 "%UE%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%~dp0Slipring.uproject" -run=pythonscript -script="%~dp0BuildPearl.py" -unattended -nop4 -nosplash -stdout
 if not exist "%~dp0Content\M_Transit07.uasset" (
  echo Material build failed. See Saved\Logs\Slipring.log for the Python error.
  pause
  exit /b 1
 )
)
start "" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0Slipring.uproject" -game -windowed -ResX=1440 -ResY=810 -log
