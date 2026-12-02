#ifndef DEFS_H
#define DEFS_H

#include "common.h"
#include "tools.h"

/*
    Your definitions, structures and function declarations go in this file.

    test_bldg.c needs struct Building and the three declarations below, so keep
    them, with these names and parameters. Everything else is yours to design.
*/

#define NAME_LEN 24 // room and hunter names are 24 bytes in the files

struct BldgHeader {
    char label[4]; // spots 0-3, the letters BLDG
    uint8_t version; // spot 4, the version (1 byte)
    uint8_t entry; //spot 5, which room is the front door (1 byte) 
    uint16_t room_count; // spots 6-7, how many rooms (2 bytes, therefore 16 bits)
    uint8_t devices[EVIDENCE_TYPE_COUNT]; // spots 8-12, one byte per device type
    uint8_t reserved[3]; // spots 13-15, unused
};

struct RoomRecord {
    char name[NAME_LEN]; // the rooms name
    uint32_t connections; // one number, each bit says "connected to room #"
};


struct Building {
    // TODO: your fields
};

int  building_load(struct Building* building, const char* path);
void building_print(const struct Building* building);
void building_cleanup(struct Building* building);

#endif
