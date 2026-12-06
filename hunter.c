// manages the trail hunters use to retrace their steps 
#include "defs.h"
#include <stdlib.h>

struct TrailNode {
    struct Room* room;
    struct TrailNode* next;
};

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

void hunter_trail_clear(struct Hunter* hunter)
{
    while (hunter->trail != NULL) {
        hunter_trail_pop(hunter);
    }
}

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