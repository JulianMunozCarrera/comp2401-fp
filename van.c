/* Manages the van's equipment inventory. */
#include "defs.h"

bool van_checkout(struct Van* van, struct Hunter* hunter,
                  enum EvidenceType device)
{
    const struct Room* room = hunter->current_room;
    int index = evidence_index(device);

    if (room == NULL || !room->is_entry || hunter->device != EV_NONE ||
        index < 0 || van->available[index] <= 0) {
        return false;
    }

    van->available[index]--;
    hunter->device = device;
    record_event(&hunter->recorder, REC_CHECKOUT, room->index, device);

    return true;
}

bool van_return(struct Van* van, struct Hunter* hunter)
{
    const struct Room* room = hunter->current_room;
    int index = evidence_index(hunter->device);

    if (room == NULL || !room->is_entry || index < 0) {
        return false;
    }

    record_event(&hunter->recorder, REC_RETURN, room->index, hunter->device);
    van->available[index]++;
    hunter->device = EV_NONE;

    return true;
}

bool van_report(struct Van* van, struct Hunter* hunter)
{
    const struct Room* room = hunter->current_room;
    EvidenceByte reported = hunter->unreported_evidence;

    if (room == NULL || !room->is_entry || reported == EV_NONE) {
        return false;
    }

    van->case_board |= reported;
    record_event(&hunter->recorder, REC_REPORT, room->index, reported);
    hunter->unreported_evidence = EV_NONE;

    return true;
}

bool van_identify_ghost(const struct Van* van, enum GhostType* ghost)
{
    return evidence_identifies_ghost(van->case_board, ghost);
}