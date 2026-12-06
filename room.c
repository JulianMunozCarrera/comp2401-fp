/* room.c, every change to a room (placing, entering, leaving, exiting, haunting),
   each recorded as it happens and its shared by the ghost and the hunters */
#include "defs.h"

// puts an entity in its starting room and records REC_INIT
void room_place(struct Room* room, enum EntityKind kind, struct Recorder* rec, int arg)
{
    if (kind == ENTITY_GHOST) {
        room->has_ghost = true;
    } else {
        room->hunter_count++;
    }
    record_event(rec, REC_INIT, room->index, arg);
}

// Adds an entity to a room and records REC_ENTER. arg is 1 if following the trail back
void room_enter(struct Room* room, enum EntityKind kind, struct Recorder* rec, int arg)
{
    if (kind == ENTITY_GHOST) {
        room->has_ghost = true;
    } else {
        room->hunter_count++;
    }
    record_event(rec, REC_ENTER, room->index, arg);
}

// Removes an entity from a room and records REC_LEAVE
void room_leave(struct Room* room, enum EntityKind kind, struct Recorder* rec)
{
    if (kind == ENTITY_GHOST) {
        room->has_ghost = false;
    } else {
        room->hunter_count--;
    }
    record_event(rec, REC_LEAVE, room->index, 0);
}

// removes an entity from its room for the last time and records REC_EXIT
void room_exit(struct Room* room, enum EntityKind kind, struct Recorder* rec, int reason)
{
    if (kind == ENTITY_GHOST) {
        room->has_ghost = false;
    } else {
        room->hunter_count--;
    }
    record_event(rec, REC_EXIT, room->index, reason);
}

// The ghost leaves one piece of evidence in the room and records REC_HAUNT
void room_haunt(struct Room* room, struct Recorder* rec, enum EvidenceType evidence)
{
    room->evidence |= evidence;
    record_event(rec, REC_HAUNT, room->index, evidence);
}

// The ghost leaves only if no hunter is here and returns true if it left
bool room_ghost_try_leave(struct Room* room, struct Recorder* rec)
{
    if (room->hunter_count > 0) {
        return false;
    }
    room->has_ghost = false;
    record_event(rec, REC_LEAVE, room->index, 0);
    return true;
}

EvidenceByte room_search(struct Room* room, struct Recorder* recorder,
                         enum EvidenceType device)
{
    if (evidence_index(device) < 0) {
        return EV_NONE;
    }

    record_event(recorder, REC_READ, room->index, device);

    EvidenceByte found = room->evidence & device;
    if (found != EV_NONE) {
        record_event(recorder, REC_FOUND, room->index, found);
    }

    return found;
}