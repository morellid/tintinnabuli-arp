# The core as a standalone WebAssembly module (no imports, no Emscripten JS glue)
# for the site's playable arpeggiator. Configure with emcmake.
add_executable(tinti_web src/bindings.cpp)
target_link_libraries(tinti_web PRIVATE tinti_core)
set_target_properties(tinti_web PROPERTIES OUTPUT_NAME tinti SUFFIX ".wasm")
target_compile_options(tinti_web PRIVATE -fno-exceptions)
target_link_options(tinti_web PRIVATE
  --no-entry
  -sSTANDALONE_WASM=1
  -sFILESYSTEM=0
  -sALLOW_MEMORY_GROWTH=0
  -sINITIAL_MEMORY=2MB
  -sSTACK_SIZE=128KB
  -sERROR_ON_UNDEFINED_SYMBOLS=1)
