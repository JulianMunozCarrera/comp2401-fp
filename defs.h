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
#define HUNTERS_START_CAPACITY 4 // the hunters array starts with room for 4
#define GHOST_TURN_BUDGET  200  // turns before the ghost leaves at dawn
#define GHOST_HAUNT_CHANCE 30   // % chance to haunt on a turn
#define GHOST_MOVE_CHANCE  40   // % chance to move on a turn
#define PERCENT            100  // random rolls are out of 100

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

struct Room {
    char name[NAME_LEN]; // the rooms name
    int index; //its position in the file (0, 1, 2...)
    struct Room* neighbours[BLDG_MAX_ROOMS]; // arrows to connected arrows
    int neighbour_count; // how many arrows are used
    bool has_ghost; // is the ghost in this room right now?
    int hunter_count; // how many hunters are in this room
    EvidenceByte evidence; // evidence the ghost left here (bits)
};

struct Hunter {
    char name[NAME_LEN]; // the hunter's name
};

struct Ghost {
    enum GhostType  type;        // which ghost (its 3 evidence bits)
    struct Room*    room;        // the room  in
    int             turns_left;  // turns until dawn
    bool            exited;      // has it left the building?
    struct Recorder rec;         // its diary
};

struct Building {
    struct Room rooms[BLDG_MAX_ROOMS]; // all the rooms in file order
    int room_count; // how many are actually used
    struct Room* entry; // pointer to the entry room
    struct Hunter** hunters; // growable/dynamic row of arrows to hunters
    int hunter_count; // how many hunters are in it
    int hunter_capacity; // how many slots the row has right now
};

int  building_load(struct Building* building, const char* path);
void building_print(const struct Building* building);
void building_cleanup(struct Building* building);
int hunter_create(const char* name, struct Hunter** out);        // allocates one hunter
int hunters_append(struct Building* building, struct Hunter* hunter); // adds to the array
int building_load_crew(struct Building* building, const char* path); // loads hunters from a .crew file
void room_place(struct Room* room, enum EntityKind kind, struct Recorder* rec, int arg);  // starts an entity in a room
void room_enter(struct Room* room, enum EntityKind kind, struct Recorder* rec, int arg);  // entity enters a room
void room_leave(struct Room* room, enum EntityKind kind, struct Recorder* rec);           // entity leaves a room
void room_exit(struct Room* room, enum EntityKind kind, struct Recorder* rec, int reason); // entity leaves for good
void room_haunt(struct Room* room, struct Recorder* rec, enum EvidenceType evidence);     // ghost leaves evidence
bool room_ghost_try_leave(struct Room* room, struct Recorder* rec); // ghost leaves only if no hunters
int  ghost_place(struct Ghost* ghost, struct Building* building);  // picks type and starting room
void ghost_turn(struct Ghost* ghost);                              // runs one ghost turn

#endif