# Written by `homm4 clean` on the branch decomp-complete-3.0; changes made here are lost.

set(HEROES4_INCLUDES
  "${PROJECT_SOURCE_DIR}/include/game"
  "${PROJECT_SOURCE_DIR}/include"
  "${PROJECT_SOURCE_DIR}/vendor/zlib-1.1.3"
  "${PROJECT_SOURCE_DIR}/vendor/bink-1.0j/include"
  "${PROJECT_SOURCE_DIR}/vendor/miles-6.1c/include"
)

# zlib 1.1.3. The original was compiled with Service Pack 3, the game with Service Pack 5.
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
heroes4_compiler(zlib HOMM4_MSVC_SP3_DIR msvc6-sp3)

# SmartHeap 6.01, the memory manager. The game's makers got it compiled, by Visual C++ 5.0.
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
heroes4_compiler(haw32m HOMM4_MSVC5_DIR msvc5.0-rtm)

# The one function of the Miles Sound System that is not in its DLL. It stands in mss32.lib, behind the imports.
add_library(mss32 OBJECT)
heroes4_compile(mss32 FLAGS /O2 /MT
  SOURCES
    ../vendor/miles-6.1c/cleanup.c
)
heroes4_sign(mss32 48 9044)

add_subdirectory(game)
