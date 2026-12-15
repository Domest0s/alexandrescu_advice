@echo off
setlocal

:: this .bat file location
set work_dir=%~pd0
set work_dir=%work_dir:~0,-1%

call %work_dir%\setup_env.bat

cd /d %root_dir%

set command=cmake --build --preset=windows_%build_type%
echo ^> %command%
%command%

endlocal
