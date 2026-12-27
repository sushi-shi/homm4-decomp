# zlib 1.1.3, with which saved games and maps are written. This unchanged C89 release has K&R definitions throughout.
add_library(zlib STATIC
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
  ../vendor/zlib-1.1.3/inffast.c)
target_compile_options(zlib PRIVATE -std=gnu89 -w)
target_include_directories(zlib PUBLIC ../vendor/zlib-1.1.3)

add_subdirectory(platform)
add_subdirectory(game)
