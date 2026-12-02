#include <stdio.h>
#include <string.h>
#include "defs.h"

int building_load(struct Building* building, const char* path)
{
    (void)building; 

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

    // Temporary, print whats needed to check it matches the xxd
    printf("version %d, entry %d, rooms %d\n", header.version, header.entry, header.room_count);

    fclose(file);
    return C_OK;
}

void building_print(const struct Building* building) { (void)building; }
void building_cleanup(struct Building* building) { (void)building; }