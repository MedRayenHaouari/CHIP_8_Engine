#!/bin/bash
set -e
trap 'rm -f test_bin' EXIT

echo "Beginning the test ..."

echo "- Default mode:"
gcc -o test_bin "$PWD/test/test.c"
./test_bin

echo "- Legacy mode:"
gcc -o test_bin -DCHIP8_LEGACY "$PWD/test/test.c"
./test_bin

echo "- ARGB mode:"
gcc -o test_bin -DCHIP8_ARGB "$PWD/test/test.c"
./test_bin

echo "- 1BPP mode:"
gcc -o test_bin -DCHIP8_1BPP "$PWD/test/test.c"
./test_bin

echo "- Forced Alignment mode:"
gcc -o test_bin -DCHIP8_FORCE_ALIGNEMENT "$PWD/test/test.c"
./test_bin

echo "- No Division mode:"
gcc -o test_bin -DCHIP8_NO_DIVISION "$PWD/test/test.c"
./test_bin

echo "Testing Finished !"
