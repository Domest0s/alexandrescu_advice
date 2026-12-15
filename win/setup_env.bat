@echo off
:: run this script to modify environment

:: this .bat file location
set work_dir=%~pd0
set work_dir=%work_dir:~0,-1%

@REM derive repo root from the script's own location, independent of cwd
for %%I in ("%work_dir%\..") do set root_dir=%%~fI

set source_dir=%root_dir%
set build_dir=%root_dir%\build
set install_dir=%root_dir%\install

@REM build type [debug, release], used as preset name suffix
set build_type=debug
