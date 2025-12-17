
cmake --build build -j8

glslangValidator -V -S comp test.comp -o test.spv
spirv-dis test.spv -o test.spvasm

./build/main

spirv-dis test-rebound.spv -o test-rebound.spvasm
spirv-val test-rebound.spv
