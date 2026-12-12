@echo off
set "source_dir=%~dp0gfx"
set "destination_dir=%~dp0src"
set "destination_dir2=%~dp0bin"

move "%source_dir%\*.c" "%destination_dir%\"
move "%source_dir%\*.8xv" "%destination_dir2%\"

echo Finished.
pause