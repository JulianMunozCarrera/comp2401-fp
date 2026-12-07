// ghost.c, placing the ghost and its turn (haunt, move or idle, then leave at dawn)
#include "defs.h"

// Picks the ghost's type and a random starting room other than the entry
int ghost_place(struct Ghost* ghost, struct Building* building)
{
    if (building->room_count < 2) {
        return C_ERR_BAD_INPUT;
    }
    ghost->type = ghost_random();
    ghost->turns_left = GHOST_TURN_BUDGET;
    ghost->exited = false;

    int index;
    do {
        index = tools_rand_int(0, building->room_count);
    } while (index == building->entry->index);       // re roll if it's the entry
    ghost->room = &building->rooms[index];

    int rc = recorder_open(&ghost->rec, ENTITY_GHOST, 0);
    if (rc != C_OK) {
        return rc;
    }
    room_place(ghost->room, ENTITY_GHOST, &ghost->rec, ghost->type);
    return C_OK;
}

// leaves one of the ghost's own evidence types in its room.
static void ghost_haunt(struct Ghost* ghost)
{
    enum EvidenceType options[EVIDENCE_TYPE_COUNT];
    int count = 0;
    for (int i = 0; i < EVIDENCE_TYPE_COUNT; i++) {
        enum EvidenceType ev = evidence_from_index(i);
        if (ghost->type & ev) {           // is this evidence one of the ghost's?
            options[count] = ev;
            count++;
        }
    }
    room_haunt(ghost->room, &ghost->rec, options[tools_rand_int(0, count)]);
}

// Moves to a random connected room, unless a hunter is in this one
static void ghost_move(struct Ghost* ghost)
{
    struct Room* here = ghost->room;
    if (here->neighbour_count == 0) {
        return;
    }
    struct Room* next = here->neighbours[tools_rand_int(0, here->neighbour_count)];

    if (!room_ghost_try_leave(here, &ghost->rec)) {
        return;                            // a hunter is here, so stay put
    }
    room_enter(next, ENTITY_GHOST, &ghost->rec, 0);
    ghost->room = next;
}

// Runs one ghost turn, leave at dawn, otherwise haunt, move or idle
void ghost_turn(struct Ghost* ghost)
{
    if (ghost->turns_left <= 0) {
        room_exit(ghost->room, ENTITY_GHOST, &ghost->rec, 0);
        ghost->exited = true;
        return;                            // exiting turns don't end with record_end_turn
    }
    ghost->turns_left--;

    int roll = tools_rand_int(0, PERCENT);
    if (roll < GHOST_HAUNT_CHANCE) {
        ghost_haunt(ghost);
    } else if (roll < GHOST_HAUNT_CHANCE + GHOST_MOVE_CHANCE) {
        ghost_move(ghost);
    }                                      // otherwise: idle

    record_end_turn(&ghost->rec);
}

// Part b, runs the ghost's turns on its own thread until it leaves at dawn
void* ghost_thread(void* arg)
{
    struct Ghost* ghost = arg;
    while (!ghost->exited) {
        ghost_turn(ghost);
    }
    return NULL;
}