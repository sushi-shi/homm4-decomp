/* zlib 1.1.3 takes every Mac for Mac OS 9 and leaves this name to Apple's
   MacTypes.h, which defines it the same way. Every source that uses zlib
   includes this file first (platform.cmake). */
#ifndef HOMM4_PLATFORM_MAC_ZLIB_BYTE_H
#define HOMM4_PLATFORM_MAC_ZLIB_BYTE_H

typedef unsigned char Byte;

#endif
