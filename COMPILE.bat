//  cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -Dvst3sdk_SOURCE_DIR=C:/SDKs/vst3sdk
//  cmake --build build --config Release

cd C:\Users\theto\Desktop\SimpleDetune
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -Dvst3sdk_SOURCE_DIR=C:/SDKs/vst3sdk
cmake --build build --config Release

echo wait