rm CMakeCache.txt

cmake -S . -B build \
  -D CMAKE_CXX_COMPILER=clang++ \
  -D CMAKE_CXX_STANDARD=23 \
  -D CMAKE_EXPORT_COMPILE_COMMANDS=ON \
  -D CMAKE_CXX_FLAGS="-stdlib=libc++" \
  -D CMAKE_BUILD_TYPE=Debug

cmake --build build
