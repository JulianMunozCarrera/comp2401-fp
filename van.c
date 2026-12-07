// van.c, the van's devices (one counting semaphore per type) and the case board (with its lock)
#include "defs.h"

// Tries to give the hunter one requested device from the van
bool van_checkout(struct Van* van, struct Hunter* hunter,
                  enum EvidenceType device)
{
    const struct Room* room = hunter->current_room;
    int index = evidence_index(device);

    if (room == NULL || !room->is_entry || hunter->device != EV_NONE ||
        index < 0) {
        return false;
    }
    if (sem_trywait(&van->devices[index]) != 0) {
        return false;                      // none of this device free right now
    }

    hunter->device = device;
    record_event(&hunter->recorder, REC_CHECKOUT, room->index, device);

    return true;
}

// Returns the device the hunter is holding to the van
bool van_return(struct Van* van, struct Hunter* hunter)
{
    const struct Room* room = hunter->current_room;
    int index = evidence_index(hunter->device);

    if (room == NULL || !room->is_entry || index < 0) {
        return false;
    }

    record_event(&hunter->recorder, REC_RETURN, room->index, hunter->device);
    hunter->device = EV_NONE;
    sem_post(&van->devices[index]);        // put the device back, counter + 1

    return true;
}

// Adds a hunter's unreported evidence to the case board at the van
bool van_report(struct Van* van, struct Hunter* hunter)
{
    const struct Room* room = hunter->current_room;
    EvidenceByte reported = hunter->unreported_evidence;

    if (room == NULL || !room->is_entry || reported == EV_NONE) {
        return false;
    }

    pthread_mutex_lock(&van->board_lock);
    van->case_board |= reported;
    record_event(&hunter->recorder, REC_REPORT, room->index, reported);
    pthread_mutex_unlock(&van->board_lock);
    hunter->unreported_evidence = EV_NONE;

    return true;
}

// Checks the case board and writes the identified ghost type if solved
bool van_identify_ghost(struct Van* van, enum GhostType* ghost)
{
    pthread_mutex_lock(&van->board_lock);
    bool solved = evidence_identifies_ghost(van->case_board, ghost);
    pthread_mutex_unlock(&van->board_lock);
    return solved;
}