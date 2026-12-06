// building.c, loading, printing and cleaning up the building and its crew
#include <stdio.h>
#include <string.h>
#include "defs.h"
#include <stdlib.h>

int building_load(struct Building* building, const char* path)
{

    // 0. start with no hunters (the crew is loaded seperately)
    building->hunters = NULL;
    building->hunter_count = 0;
    building->hunter_capacity = 0;

    // 1. first open the file
    FILE* file = fopen(path, "rb");
    if (file == NULL) {
        return C_ERR_IO;
    }

    // 2. Read the 16 byte header into the mold
    struct BldgHeader header;
    if (fread(&header, sizeof(header), 1, file) != 1) {
        fclose(file);
        return C_ERR_BAD_INPUT;
    }

    // 3. check the lable says BLDG
    if (strncmp(header.label, "BLDG", 4) != 0) {
        fclose(file);
        return C_ERR_BAD_INPUT;
    }

    // 4. reject a building with no rooms rooms
    if (header.room_count == 0) {
        fclose(file);
        return C_ERR_BAD_INPUT;
    }

    // 5. reject a building with too many rooms
    if (header.room_count > BLDG_MAX_ROOMS) {
        fclose(file);
        return C_ERR_BAD_INPUT;
    }

    // 6. reject a entry room that doesn't exist
    if (header.entry >= header.room_count) {
        fclose(file);
        return C_ERR_BAD_INPUT;
    }

    // 7. Read each room record and turn it into a Room
    building->room_count = header.room_count;

    for (int i = 0; i < building->room_count; i++) {
        struct RoomRecord record;
        if (fread(&record, sizeof(record), 1, file) != 1) {
            fclose(file);
            return C_ERR_BAD_INPUT;   // file ended too soon
        }

        struct Room* room = &building->rooms[i];   // arrow to the room we're filling

        strncpy(room->name, record.name, NAME_LEN);
        room->name[NAME_LEN - 1] = '\0';           // make sure the name ends properly
        room->index = i;
        room->is_entry = (i == header.entry);
        room->van = room->is_entry ? &building->van : NULL;
        room->neighbour_count = 0;
        room->has_ghost = false;
        room->hunter_count = 0;
        room->evidence = EV_NONE;

        // 8. Check each bit, is this room connected to room j?
        for (int j = 0; j < building->room_count; j++) {
            if ((record.connections >> j) & 1) {
                room->neighbours[room->neighbour_count] = &building->rooms[j];
                room->neighbour_count++;
            }
        }
    }

    // 9. Remember which room is the entry
    building->entry = &building->rooms[header.entry];
    for (int i = 0; i < EVIDENCE_TYPE_COUNT; i++) {
        sem_init(&building->van.devices[i], 0, header.devices[i]);
    }
    building->van.case_board = EV_NONE;
    pthread_mutex_init(&building->van.board_lock, NULL);

    // 10. Give every room its lock, only once the whole file has loaded
    for (int i = 0; i < building->room_count; i++) {
        pthread_mutex_init(&building->rooms[i].lock, NULL);
    }
    fclose(file);
    return C_OK;
}

void building_print(const struct Building* building)
{
    printf("Building: %d rooms, entry: %s\n", building->room_count, building->entry->name);

    for (int i = 0; i < building->room_count; i++) {
        const struct Room* room = &building->rooms[i];
        printf("[%d] %s ->", room->index, room->name);

        for (int k = 0; k < room->neighbour_count; k++) {
            if (k > 0) {
                printf(",");
            }
            printf(" %s", room->neighbours[k]->name);
        }
        printf("\n");
    }
}

void building_cleanup(struct Building* building)
{
    for (int i = 0; i < building->room_count; i++) {
        pthread_mutex_destroy(&building->rooms[i].lock);
    }
    for (int i = 0; i < EVIDENCE_TYPE_COUNT; i++) {
        sem_destroy(&building->van.devices[i]);
    }
    pthread_mutex_destroy(&building->van.board_lock);

    for (int i = 0; i < building->hunter_count; i++) {
        hunter_trail_clear(building->hunters[i]);
        recorder_close(&building->hunters[i]->recorder);
        free(building->hunters[i]);     // free each hunter, order matters (memory leaks)
    }
    free(building->hunters);            // then free the row of arrows

    building->hunters = NULL;
    building->hunter_count = 0;
    building->hunter_capacity = 0;
}

// allocates one hunter with the given name
int hunter_create(const char* name, struct Hunter** out)
{
    struct Hunter* hunter = malloc(sizeof(struct Hunter));
    if (hunter == NULL) {
        return C_ERR_ALLOC;
    }
    strncpy(hunter->name, name, NAME_LEN);
    hunter->name[NAME_LEN - 1] = '\0';
    hunter->current_room = NULL;
    hunter->device = EV_NONE;
    hunter->unreported_evidence = EV_NONE;
    hunter->fear = 0;
    hunter->fear_limit = DEFAULT_FEAR_MAX;
    hunter->turns_left = HUNTER_TURN_BUDGET;
    hunter->exit_reason = EXIT_NONE;
    hunter->trail = NULL;
    hunter->recorder = (struct Recorder){0};
    *out = hunter;     // hand the new hunter back to the caller
    return C_OK;
}

// adds a hunter to the building's growable array, growing it if it's full
int hunters_append(struct Building* building, struct Hunter* hunter)
{
    // Full therefore make a bigger row first
    if (building->hunter_count == building->hunter_capacity) {
        int new_capacity;
        if (building->hunter_capacity == 0) {
            new_capacity = HUNTERS_START_CAPACITY;
        } else {
            new_capacity = building->hunter_capacity * 2;
        }

        struct Hunter** bigger = malloc(new_capacity * sizeof(struct Hunter*));
        if (bigger == NULL) {
            return C_ERR_ALLOC;
        }

        for (int i = 0; i < building->hunter_count; i++) {
            bigger[i] = building->hunters[i];     // copy each arrow over
        }

        free(building->hunters);                  // throw away the old row
        building->hunters = bigger;
        building->hunter_capacity = new_capacity;
    }

    // Now there's space therefore put the hunter in the next free slot
    building->hunters[building->hunter_count] = hunter;
    building->hunter_count++;
    return C_OK;
}

// Reads every hunter name from a .crew file into the building's hunter array
int building_load_crew(struct Building* building, const char* path)
{
    FILE* file = fopen(path, "rb");
    if (file == NULL) {
        return C_ERR_IO;
    }

    char name[NAME_LEN];
    while (fread(name, NAME_LEN, 1, file) == 1) {     // keep going until the file runs out
        struct Hunter* hunter;
        int rc = hunter_create(name, &hunter);
        if (rc != C_OK) {
            fclose(file);
            return rc;
        }

        rc = hunters_append(building, hunter);
        if (rc != C_OK) {
            free(hunter);       // it never made it into the array, so free it here
            fclose(file);
            return rc;
        }
    }

    fclose(file);
    return C_OK;
}