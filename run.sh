#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
"${CXX:-c++}" -std=c++17 -Isrc src/cli/*.cpp src/core/*.cpp \
  src/storage/FileContactRepository.cpp -o build/phonebook
exec ./build/phonebook "$@"
