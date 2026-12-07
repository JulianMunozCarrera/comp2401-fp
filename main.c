// main.c, sets up the drill, runs it, and cleans up
#include <stdio.h>
#include <stdlib.h>

#include "defs.h"

// Part A, the ghost then each hunter in crew order, until everyone has left
static int run_sequential(struct Ghost* ghost, struct Building* building)
{
    for (;;) {
        if (!ghost->exited) {
            ghost_turn(ghost);
        }
        bool anyone_active = !ghost->exited;

        for (int i = 0; i < building->hunter_count; i++) {
            struct Hunter* hunter = building->hunters[i];
            if (hunter->exit_reason != EXIT_NONE) {
                continue;
            }
            int rc = hunter_turn(hunter);
            if (rc != C_OK) {
                return rc;
            }
            if (hunter->exit_reason == EXIT_NONE) {
                anyone_active = true;
            }
        }

        if (!anyone_active) {
            return C_OK;
        }
    }
}

// Part B, one thread for the ghost and one per hunter, then wait for them all
static int run_threaded(struct Ghost* ghost, struct Building* building)
{
    pthread_t* hunter_tids = malloc(building->hunter_count * sizeof(pthread_t));
    if (hunter_tids == NULL && building->hunter_count > 0) {
        return C_ERR_ALLOC;
    }

    pthread_t ghost_tid;
    if (pthread_create(&ghost_tid, NULL, ghost_thread, ghost) != 0) {
        free(hunter_tids);
        return C_ERR_ALLOC;
    }
    int started = 0;
    for (; started < building->hunter_count; started++) {
        if (pthread_create(&hunter_tids[started], NULL, hunter_thread,
                        building->hunters[started]) != 0) {
            break;
        }
    }

    pthread_join(ghost_tid, NULL);
    for (int i = 0; i < started; i++) {
        pthread_join(hunter_tids[i], NULL);
    }

    free(hunter_tids);

    if (started != building->hunter_count) {
        return C_ERR_ALLOC;
    }
    return C_OK;
    }

int main(int argc, char* argv[])
{
    struct Config config;
    if (tools_parse_args(argc, argv, &config) != C_OK) return 1;

    struct Building building;
    int rc = building_load(&building, config.building);
    if (rc != C_OK) {
        printf("Could not load building: %s\n", c_strerror(rc));
        return 1;
    }

    rc = building_load_crew(&building, config.crew);
    if (rc != C_OK) {
        printf("Could not load crew: %s\n", c_strerror(rc));
        building_cleanup(&building);
        return 1;
    }

    struct Ghost ghost = {0};
    rc = ghost_place(&ghost, &building);
    if (rc != C_OK) {
        fprintf(stderr, "Could not place ghost: %s\n", c_strerror(rc));
        building_cleanup(&building);
        return 1;
    }
    for (int i = 0; i < building.hunter_count; i++) {
        building.hunters[i]->fear_limit = config.fear_max;
        rc = hunter_place(building.hunters[i], building.entry, i);
        if (rc != C_OK) {
            fprintf(stderr, "Could not place hunter %d: %s\n", i, c_strerror(rc));
            recorder_close(&ghost.rec);
            building_cleanup(&building);
            return 1;
        }
    }

    // run the drill, sequential, or threaded with --threaded
    if (config.threaded) {
        rc = run_threaded(&ghost, &building);
    } else {
        rc = run_sequential(&ghost, &building);
    }
    if (rc != C_OK) {
        fprintf(stderr, "The drill failed: %s\n", c_strerror(rc));
        recorder_close(&ghost.rec);
        building_cleanup(&building);
        return 1;
    }

    recorder_close(&ghost.rec);

    // Results, each hunter's exit reason, the board's verdict, and the actual ghost
    printf("\n=== Results ===\n");
    for (int i = 0; i < building.hunter_count; i++) {
        struct Hunter* hunter = building.hunters[i];
        printf("%s: %s\n", hunter->name, exit_reason_to_string(hunter->exit_reason));
    }

    enum GhostType identified;
    if (van_identify_ghost(&building.van, &identified)) {
        printf("Case board identifies: %s\n", ghost_to_string(identified));
    } else {
        printf("Case board: not enough evidence to identify the ghost\n");
    }
    printf("Actual ghost: %s\n", ghost_to_string(ghost.type));

    building_cleanup(&building);
    return 0;
}