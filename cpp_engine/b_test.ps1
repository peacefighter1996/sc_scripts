# Run from the script directory to ensure correct source path
Set-Location $PSScriptRoot

cmake . -B build_test -G "Visual Studio 17 2022" -DSCOUT_BUILD_TESTS=ON -DSCOUT_BUILD_APP=OFF
cmake --build build_test --config Release --target test_local_hasher unit_tests
ctest --test-dir build_test -C Release --output-on-failure --verbose