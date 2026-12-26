// The claims that tie our source to the executable. They compile to nothing;
// scripts/homm4/compile/claims.py reads them.
//
//     VA(0x00401450, 0x20b)      above a definition: its address and size
//     DATA_AT(0x00a49644)        above a variable: its address
//
// The comment of a definition stands above its claims: comment, claims, definition.
#ifndef VA_H
#define VA_H

#define VA(address, size)
#define DATA_AT(address)

#endif
