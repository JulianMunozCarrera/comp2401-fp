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

    // Temporary, print whats needed to check it matches the xxd
    printf("version %d, entry %d, rooms %d\n", header.version, header.entry, header.room_count);

    fclose(file);
    return C_OK;
}

void building_print(const struct Building* building) { (void)building; }
void building_cleanup(struct Building* building) { (void)building; }