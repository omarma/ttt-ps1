/* Common header of the data units (src/data/game/SEGMENT_ADDRESS.c): the types of the game and of its data, and the
   macros that tools/data_objects.py replaces when the program is built:
   - T x = FROM_ROM(address, size);   x is defined with the `size` bytes that the arcade program has at `address`; the
                                      words of a u32, pointer or structure that point into the program are relocated;
   - PATCH8(address, value);          this byte of a FROM_ROM object takes another value;
   - PATCH32(address, symbol);        this word of a FROM_ROM object becomes the address of a symbol.
   Here they are only defined for editors and analysis tools. */
#ifndef DATA_H
#define DATA_H

#include "ttt_types.h"
#include "ttt_data.h"

#define FROM_ROM(address, size) {0}
#define PATCH8(address, value) struct rom_patch
#define PATCH32(address, symbol) struct rom_patch

#endif
