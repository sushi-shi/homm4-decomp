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
heroes4_compiler(zlib HOMM4_MSVC_SP3_DIR)

add_subdirectory(game)
