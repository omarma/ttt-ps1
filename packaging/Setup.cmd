@echo off
rem Opens the installer with the Python of the release (runtime\python), like "TTT-PS1 Setup.exe".
cd /d "%~dp0"
if not exist "runtime\python\pythonw.exe" (
    echo Extract the whole ZIP into a folder first, then open Setup.cmd there.
    pause & exit /b 1
)
rem Settings of another Python or Tcl on this computer.
for %%v in (PYTHONHOME PYTHONPATH PYTHONSTARTUP TCL_LIBRARY TK_LIBRARY) do set "%%v="
set PYTHONNOUSERSITE=1
start "" "runtime\python\pythonw.exe" installer\setup.py %*
