/* room.c, every change to a room (placing, entering, leaving, exiting, haunting),
   each recorded as it happens and its shared by the ghost and the hunters */
#include "defs.h"

// puts an entity in its starting room and records REC_INIT
void room_place(struct Room* room, enum EntityKind kind, struct Recorder* rec, int arg)
{
    pthread_mutex_lock(&room->lock);
    if (kind == ENTITY_GHOST) {
        room->has_ghost = true;
    } else {
        room->hunter_count++;
    }
    record_event(rec, REC_INIT, room->index, arg);
    pthread_mutex_unlock(&room->lock);
}

// Adds an entity to a room and records REC_ENTER. arg is 1 if following the trail back
void room_enter(struct Room* room, enum EntityKind kind, struct Recorder* rec, int arg)
{
    pthread_mutex_lock(&room->lock);
    if (kind == ENTITY_GHOST) {
        room->has_ghost = true;
    } else {
        room->hunter_count++;
    }
    record_event(rec, REC_ENTER, room->index, arg);
    pthread_mutex_unlock(&room->lock);
}

// Removes an entity from a room and records REC_LEAVE
void room_leave(struct Room* room, enum EntityKind kind, struct Recorder* rec)
{
    pthread_mutex_lock(&room->lock);
    if (kind == ENTITY_GHOST) {
        room->has_ghost = false;
    } else {
        room->hunter_count--;
    }
    record_event(rec, REC_LEAVE, room->index, 0);
    pthread_mutex_unlock(&room->lock);
}

// removes an entity from its room for the last time and records REC_EXIT
void room_exit(struct Room* room, enum EntityKind kind, struct Recorder* rec, int reason)
{
    pthread_mutex_lock(&room->lock);
    if (kind == ENTITY_GHOST) {
        room->has_ghost = false;
    } else {
        room->hunter_count--;
    }
    record_event(rec, REC_EXIT, room->index, reason);
    pthread_mutex_unlock(&room->lock);
}

// The ghost leaves one piece of evidence in the room and records REC_HAUNT
void room_haunt(struct Room* room, struct Recorder* rec, enum EvidenceType evidence)
{
    pthread_mutex_lock(&room->lock);
    room->evidence |= evidence;
    record_event(rec, REC_HAUNT, room->index, evidence);
    pthread_mutex_unlock(&room->lock);
}

bool room_ghost_try_leave(struct Room* room, struct Recorder* rec)
{
    pthread_mutex_lock(&room->lock);
    if (room->hunter_count > 0) {
        pthread_mutex_unlock(&room->lock);   // Give the key back before returning
        return false;
    }
    room->has_ghost = false;
    record_event(rec, REC_LEAVE, room->index, 0);
    pthread_mutex_unlock(&room->lock);
    return true;
}

EvidenceByte room_search(struct Room* room, struct Recorder* recorder,
                         enum EvidenceType device)
{
    if (evidence_index(device) < 0) {
        return EV_NONE;
    }

    pthread_mutex_lock(&room->lock);
    record_event(recorder, REC_READ, room->index, device);

    EvidenceByte found = room->evidence & device;
    if (found != EV_NONE) {
        record_event(recorder, REC_FOUND, room->index, found);
    }
    pthread_mutex_unlock(&room->lock);

    return found;
}

// Part b, checks, under the room's lock, whether the ghost is in the room
bool room_has_ghost(struct Room* room)
{
    pthread_mutex_lock(&room->lock);
    bool here = room->has_ghost;
    pthread_mutex_unlock(&room->lock);
    return here;
}