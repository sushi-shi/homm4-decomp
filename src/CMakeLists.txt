# Clang reads a copy of Bink's header, in which the assembler is told the size of its counters.
set(HEROES4_BINK "${PROJECT_SOURCE_DIR}/vendor/bink-1.0j/include")
if(HOMM4_CXX17)
  set(HEROES4_BINK "${HOMM4_SDK}/bink")
endif()

set(HEROES4_INCLUDES
  "${PROJECT_SOURCE_DIR}/include/game"
  "${PROJECT_SOURCE_DIR}/include"
  "${PROJECT_SOURCE_DIR}/vendor/zlib-1.1.3"
  "${HEROES4_BINK}"
  "${PROJECT_SOURCE_DIR}/vendor/miles-6.1c/include"
)

# zlib 1.1.3.
add_library(zlib STATIC)
heroes4_compile(zlib FLAGS /O2 /MT /Gr /TC
  SOURCES
    ../vendor/zlib-1.1.3/deflate.c
    ../vendor/zlib-1.1.3/crc32.c
    ../vendor/zlib-1.1.3/inflate.c
    ../vendor/zlib-1.1.3/uncompr.c
    ../vendor/zlib-1.1.3/compress.c
    ../vendor/zlib-1.1.3/zutil.c
    ../vendor/zlib-1.1.3/adler32.c
    ../vendor/zlib-1.1.3/trees.c
    ../vendor/zlib-1.1.3/infblock.c
    ../vendor/zlib-1.1.3/infcodes.c
    ../vendor/zlib-1.1.3/inftrees.c
    ../vendor/zlib-1.1.3/infutil.c
    ../vendor/zlib-1.1.3/inffast.c
)
if(HOMM4_CXX17)
  # This unmodified C89 release uses K&R definitions throughout. Limit the
  # exception to the vendor target so new C code still gets a warning.
  target_compile_options(zlib PRIVATE /clang:-std=gnu89 /clang:-Wno-deprecated-non-prototype)
endif()

# SmartHeap 6.01, the memory manager.
add_library(haw32m STATIC)
heroes4_compile(haw32m FLAGS /Ox /Gy /MT
  SOURCES
    ../vendor/smartheap-6.01/shmaljmp.c
    ../vendor/smartheap-6.01/shnew.cpp
    ../vendor/smartheap-6.01/defpool.c
    ../vendor/smartheap-6.01/heap.c
    ../vendor/smartheap-6.01/info.c
    ../vendor/smartheap-6.01/shmalloc.c
    ../vendor/smartheap-6.01/shi_new.cpp
    ../vendor/smartheap-6.01/syswin32.c
    ../vendor/smartheap-6.01/pool.c
    ../vendor/smartheap-6.01/defsizfs.c
    ../vendor/smartheap-6.01/defpagsz.c
    ../vendor/smartheap-6.01/defflags.c
    ../vendor/smartheap-6.01/task.c
    ../vendor/smartheap-6.01/error.c
    ../vendor/smartheap-6.01/region.c
    ../vendor/smartheap-6.01/shnewhnd.cpp
    ../vendor/smartheap-6.01/check.c
    ../vendor/smartheap-6.01/iowinapi.c
)

# The one function of the Miles Sound System that is not in its DLL. It stands in mss32.lib, behind the imports.
add_library(mss32 OBJECT)
heroes4_compile(mss32 FLAGS /O2 /MT
  SOURCES
    ../vendor/miles-6.1c/cleanup.c
)

add_subdirectory(game)

if(HOMM4_CXX17)
  # Compile the layout checks without linking test objects into the game. They name private members.
  add_library(EngineTypeChecks OBJECT)
  heroes4_compile(EngineTypeChecks FLAGS /GR /MT /DNDEBUG /clang:-fno-access-control SOURCES ../tests/engine_types.cpp)
  add_dependencies(Heroes4 EngineTypeChecks)
endif()
