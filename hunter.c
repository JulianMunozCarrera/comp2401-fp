// hunter.c, hunter placement, movement, the breadcrumb trail, searching, and its turn
#include "defs.h"
#include <stdlib.h>

struct TrailNode {
    struct Room* room;
    struct TrailNode* next;
};

// Saves the room the hunter is leaving on top of its trail
int hunter_trail_push(struct Hunter* hunter, struct Room* room)
{
    struct TrailNode* node = malloc(sizeof(*node));
    if (node == NULL) {
        return C_ERR_ALLOC;
    }

    node->room = room;
    node->next = hunter->trail;
    hunter->trail = node;

    return C_OK;
}

// Removes and returns the newest room on the trail, or NULL if it's empty
struct Room* hunter_trail_pop(struct Hunter* hunter)
{
    struct TrailNode* node = hunter->trail;
    if (node == NULL) {
        return NULL;
    }

    struct Room* room = node->room;
    hunter->trail = node->next;
    free(node);

    return room;
}

// Frees every breadcrumb in the hunter's trail
void hunter_trail_clear(struct Hunter* hunter)
{
    while (hunter->trail != NULL) {
        hunter_trail_pop(hunter);
    }
}

// Opens the hunter's recorder and places the hunter at the entry
int hunter_place(struct Hunter* hunter, struct Room* entry, int crew_index)
{
    int status = recorder_open(&hunter->recorder, ENTITY_HUNTER, crew_index);
    if (status != C_OK) {
        return status;
    }

    hunter->current_room = entry;
    room_place(entry, ENTITY_HUNTER, &hunter->recorder, 0);
    return C_OK;
}

// Moves the hunter from its room to another, clearing the trail at the entry
static void hunter_change_room(struct Hunter* hunter, struct Room* to,
                               int following_trail)
{
    room_leave(hunter->current_room, ENTITY_HUNTER, &hunter->recorder);
    hunter->current_room = to;
    room_enter(to, ENTITY_HUNTER, &hunter->recorder, following_trail);

    if (to->is_entry) {
        hunter_trail_clear(hunter);
    }
}

// Moves the hunter through a connection, pushing the room it leaves onto the trail
int hunter_move_outward(struct Hunter* hunter, int neighbour_index)
{
    struct Room* from = hunter->current_room;
    if (from == NULL ||
        neighbour_index < 0 ||
        neighbour_index >= from->neighbour_count) {
        return C_ERR_BAD_ARG;
    }

    struct Room* to = from->neighbours[neighbour_index];

    int status = hunter_trail_push(hunter, from);
    if (status != C_OK) {
        return status;
    }

    hunter_change_room(hunter, to, 0);

    return C_OK;
}

// Moves the hunter back to the room on top of its trail
int hunter_move_back(struct Hunter* hunter)
{
    struct Room* from = hunter->current_room;
    if (from == NULL) {
        return C_ERR_BAD_ARG;
    }

    struct Room* to = hunter_trail_pop(hunter);
    if (to == NULL) {
        return C_ERR_BAD_ARG;
    }

    hunter_change_room(hunter, to, 1);

    return C_OK;
}

// Searches the hunter's room with its device and saves any evidence found
bool hunter_search(struct Hunter* hunter)
{
    if (hunter->current_room == NULL) {
        return false;
    }

    EvidenceByte found = room_search(hunter->current_room, &hunter->recorder,
                                     hunter->device);
    hunter->unreported_evidence |= found;

    return found != EV_NONE;
}

// Reports, checks for a solved case, then swaps the hunter's device at the van
static bool hunter_visit_van(struct Hunter* hunter)
{
    struct Van* van = hunter->current_room->van;

    van_report(van, hunter);
    if (van_identify_ghost(van, NULL)) {
        return true;
    }

    van_return(van, hunter);

    int start = tools_rand_int(0, EVIDENCE_TYPE_COUNT);
    for (int offset = 0; offset < EVIDENCE_TYPE_COUNT; offset++) {
        int index = (start + offset) % EVIDENCE_TYPE_COUNT;
        if (van_checkout(van, hunter, evidence_from_index(index))) {
            break;
        }
    }

    return false;
}

// Removes the hunter from the building for good with the given reason
static void hunter_exit(struct Hunter* hunter, enum ExitReason reason)
{
    room_exit(hunter->current_room, ENTITY_HUNTER, &hunter->recorder, reason);
    hunter->current_room = NULL;
    hunter->exit_reason = reason;
    hunter->unreported_evidence = EV_NONE;
    hunter_trail_clear(hunter);
}

// Runs one hunter turn: fear, leaving, the van, searching, then moving
int hunter_turn(struct Hunter* hunter)
{
    struct Room* room = hunter->current_room;
    if (room == NULL) {
        return C_ERR_BAD_ARG;
    }
    if (room_has_ghost(room)) {
        hunter->fear++;
    }
    if (hunter->fear >= hunter->fear_limit) {
        hunter_exit(hunter, EXIT_AFRAID);
        return C_OK;
    }
    if (hunter->turns_left <= 0) {
        hunter_exit(hunter, EXIT_DAWN);
        return C_OK;
    }
    bool needs_van = hunter->device == EV_NONE ||
                     hunter->unreported_evidence != EV_NONE;

    if (room->van != NULL && needs_van && hunter_visit_van(hunter)) {
        hunter_exit(hunter, EXIT_EVIDENCE);
        return C_OK;
    }

    int status = C_OK;

    if (hunter->device != EV_NONE) {
        hunter_search(hunter);

        if (hunter->unreported_evidence != EV_NONE) {
            if (hunter->trail != NULL) {
                status = hunter_move_back(hunter);
            }
        } else if (room->neighbour_count > 0) {
            int next = tools_rand_int(0, room->neighbour_count);
            status = hunter_move_outward(hunter, next);
        }
    }
    hunter->turns_left--;
    record_end_turn(&hunter->recorder);
    return status;
}

// Part b, runs the hunter's turns on its own thread until it leaves
void* hunter_thread(void* arg)
{
    struct Hunter* hunter = arg;
    while (hunter->exit_reason == EXIT_NONE) {
        if (hunter_turn(hunter) != C_OK) {
            break;
        }
    }
    return NULL;
}