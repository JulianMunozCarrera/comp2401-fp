#ifndef DEFS_H
#define DEFS_H

#include <pthread.h> // part b
#include <semaphore.h> // part b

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
#define HUNTER_TURN_BUDGET 200 // turns before a hunter leaves at dawn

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

struct Van {
    sem_t devices[EVIDENCE_TYPE_COUNT]; // free devices of each type, one counting semaphore per type
    EvidenceByte case_board;            // evidence reported so far
    pthread_mutex_t board_lock;         // protects case_board
};

struct Room {
    char name[NAME_LEN]; // the rooms name
    int index; //its position in the file (0, 1, 2...)
    bool is_entry;
    struct Van* van;
    struct Room* neighbours[BLDG_MAX_ROOMS]; // arrows to connected arrows
    int neighbour_count; // how many arrows are used
    bool has_ghost; // is the ghost in this room right now?
    int hunter_count; // how many hunters are in this room
    EvidenceByte evidence; // evidence the ghost left here (bits)
    pthread_mutex_t lock; // protects has_ghost, hunter_count and evidence
};

struct TrailNode;

struct Hunter {
    char name[NAME_LEN]; // the hunter's name
    struct Room* current_room;
    enum EvidenceType device;
    EvidenceByte unreported_evidence;
    int fear;
    int fear_limit;
    int turns_left;
    enum ExitReason exit_reason;
    struct TrailNode* trail; 
    struct Recorder recorder;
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
    struct Van van; 
    struct Hunter** hunters; // growable/dynamic row of arrows to hunters
    int hunter_count; // how many hunters are in it
    int hunter_capacity; // how many slots the row has right now
};

int  building_load(struct Building* building, const char* path); // loads rooms and connections from a .bldg file
void building_print(const struct Building* building); // prints the building and each room's connections
void building_cleanup(struct Building* building); // frees everything the building owns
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


EvidenceByte room_search(struct Room* room, struct Recorder* recorder, enum EvidenceType device); // searches the room with one device and returns any matching evidence //

int hunter_trail_push(struct Hunter* hunter, struct Room* room); // saves the room the hunter is leaving //
struct Room* hunter_trail_pop(struct Hunter* hunter); // removes and returns the newest saved room, or NULL if the trail is empty //
void hunter_trail_clear(struct Hunter* hunter); // frees all breadcrumbs in the hunter's trail //
int hunter_place(struct Hunter* hunter, struct Room* entry, int crew_index); // opens the hunter's recorder and places the hunter at the entry //
int hunter_move_outward(struct Hunter* hunter, int neighbour_index); // moves the hunter through a connection in its current room //
int hunter_move_back(struct Hunter* hunter); // moves the hunter to the room at the top of its trail //

bool hunter_search(struct Hunter* hunter); // searches the hunter's current room and saves any matching evidence //
int hunter_turn(struct Hunter* hunter); // runs one turn for an active hunter //
bool van_checkout(struct Van* van, struct Hunter* hunter, enum EvidenceType device); // tries to give the hunter one requested device from the van //
bool van_return(struct Van* van, struct Hunter* hunter); // returns the device the hunter is holding to the van //
bool van_report(struct Van* van, struct Hunter* hunter); // adds a hunter's unreported evidence to the shared board at the van //
bool van_identify_ghost(struct Van* van, enum GhostType* ghost); // checks the case board and writes the identified ghost type if solved //

// Part b
void* ghost_thread(void* arg);          // thread body, runs ghost turns until it exits
void* hunter_thread(void* arg);         // thread body, runs hunter turns until it exits
bool room_has_ghost(struct Room* room); // checks, under the room's lock, if the ghost is here

#endif 