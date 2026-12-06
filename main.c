// main.c, sets up the drill, runs it, and cleans up
#include <stdio.h>

#include "defs.h"

/* A starting point: change this file however you like. */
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

    struct Ghost ghost;
    rc = ghost_place(&ghost, &building);
    if (rc != C_OK) {
        printf("Could not place ghost: %s\n", c_strerror(rc));
        building_cleanup(&building);
        return 1;
    }

    while (!ghost.exited) {
        ghost_turn(&ghost);
    }
    recorder_close(&ghost.rec);

    // TODO: run the drill: sequential, or threaded with --threaded.
    // TODO: print the results.

    building_cleanup(&building);

    return 0;
}
