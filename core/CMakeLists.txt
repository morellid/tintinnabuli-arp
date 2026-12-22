add_library(tinti_core STATIC
  src/arp.cpp
  src/loop.cpp
  src/params.cpp
  src/theory.cpp
)
target_include_directories(tinti_core PUBLIC include)
target_compile_features(tinti_core PUBLIC cxx_std_17)
if(MSVC)
  target_compile_options(tinti_core PRIVATE /W4)
else()
  target_compile_options(tinti_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()
