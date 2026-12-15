@echo off
setlocal

:: this .bat file location
set work_dir=%~pd0
set work_dir=%work_dir:~0,-1%

@REM echo setting up environment with %work_dir%\setup_env.bat
call %work_dir%\setup_env.bat

cd /d %root_dir%

set command=cmake --preset=windows_%build_type%
echo ^> %command%
%command%

endlocal
