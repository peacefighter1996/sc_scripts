# Run from the script directory to ensure correct source path
Set-Location $PSScriptRoot

cmake -S . -B build_app -G "Visual Studio 17 2022" -A x64 
cmake --build build_app --config Release
.\build_app\Release\scout_engine.exe