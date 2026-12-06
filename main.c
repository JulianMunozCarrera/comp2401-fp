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

    // Temporary, check the crew loaded
    for (int i = 0; i < building.hunter_count; i++) {
        building.hunters[i]->fear_limit = config.fear_max;
        rc = hunter_place(building.hunters[i], building.entry, i);
        if (rc != C_OK) {
            fprintf(stderr, "Could not place hunter %d: %s\n", i, c_strerror(rc));
            building_cleanup(&building);
            return 1;
        }
    }

    // TODO: run the drill: sequential, or threaded with --threaded.
    // TODO: print the results.

    building_cleanup(&building);

    return 0;
}