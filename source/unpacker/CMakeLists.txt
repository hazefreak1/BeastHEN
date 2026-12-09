set(_lzma_root "${MAXHEN_THIRD_PARTY_DIR}/7zip_sdk/C")
set(_lzma_sources
  "${_lzma_root}/LzmaLib.c"
  "${_lzma_root}/Alloc.c"
  "${_lzma_root}/LzmaEnc.c"
  "${_lzma_root}/LzFind.c"
  "${_lzma_root}/LzFindMt.c"
  "${_lzma_root}/CpuArch.c"
  "${_lzma_root}/LzmaDec.c"
  "${_lzma_root}/Threads.c"
  "${_lzma_root}/LzFindOpt.c"
)

add_executable(BeastHEN
  source/main.c
  source/bootstrap_acquire.c
  source/bootstrap_payload.c
  source/bootstrap_cache.c
  ${_lzma_sources}
)
max_configure_executable(BeastHEN
  C_STANDARD 11
  CXX_STANDARD 20
  NO_GC_SECTIONS
  NO_CXX_PEDANTIC
  RELEASE_O3
  OUTPUT_NAME "BeastHEN.elf"
)
set_target_properties(BeastHEN PROPERTIES LINKER_LANGUAGE CXX)

set_source_files_properties(
  "${CMAKE_CURRENT_SOURCE_DIR}/source/bootstrap_payload.c"
  PROPERTIES OBJECT_DEPENDS
    "${MAXHEN_OUT_BIN}/bootstrapper.elf.lzma;${MAXHEN_OUT_BIN}/bootstrapper.elf.lzma.size;${MAXHEN_OUT_BIN}/bootstrapper.elf.sha1"
)
target_include_directories(BeastHEN PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  "${_lzma_root}"
)
target_compile_definitions(BeastHEN PRIVATE
  MAXHEN_BOOTSTRAPPER_LZMA="${MAXHEN_OUT_BIN}/bootstrapper.elf.lzma"
  MAXHEN_BOOTSTRAPPER_SIZE="${MAXHEN_OUT_BIN}/bootstrapper.elf.lzma.size"
  MAXHEN_BOOTSTRAPPER_SHA1="${MAXHEN_OUT_BIN}/bootstrapper.elf.sha1"
)
target_link_libraries(BeastHEN PRIVATE
  max_platform
  max_conflict
  max_elfldr_remote
)
add_dependencies(BeastHEN bootstrapper_packed)
