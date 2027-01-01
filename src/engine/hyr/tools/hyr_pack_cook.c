#include "hyr/hyr_pack.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INPUT_CAPACITY HYR_PACK_MAX_ASSETS

typedef struct OwnedInput {
    char *name;
    uint8_t *bytes;
    size_t size;
} OwnedInput;

static int read_file(const char *path, uint8_t **out_bytes, size_t *out_size) {
    FILE *file;
    long length;
    uint8_t *bytes;
    size_t read_count;
    file = fopen(path, "rb");
    if (file == NULL) return 0;
    if (fseek(file, 0L, SEEK_END) != 0 || (length = ftell(file)) < 0L ||
        fseek(file, 0L, SEEK_SET) != 0) {
        fclose(file);
        return 0;
    }
    if ((uint64_t)length > (uint64_t)SIZE_MAX) {
        fclose(file);
        return 0;
    }
    bytes = (uint8_t *)malloc((size_t)length == 0u ? 1u : (size_t)length);
    if (bytes == NULL) {
        fclose(file);
        return 0;
    }
    read_count = fread(bytes, 1u, (size_t)length, file);
    if (read_count != (size_t)length || ferror(file) != 0) {
        free(bytes);
        fclose(file);
        return 0;
    }
    if (fclose(file) != 0) {
        free(bytes);
        return 0;
    }
    *out_bytes = bytes;
    *out_size = (size_t)length;
    return 1;
}

static void cleanup(OwnedInput *inputs, size_t count) {
    size_t i;
    for (i = 0u; i < count; ++i) {
        free(inputs[i].name);
        free(inputs[i].bytes);
    }
}

int main(int argc, char **argv) {
    OwnedInput owned[INPUT_CAPACITY];
    HyrPackSource sources[INPUT_CAPACITY];
    size_t count, i, required = 0u, written = 0u;
    uint8_t *pack = NULL;
    char *temporary = NULL;
    FILE *output = NULL;
    int result = EXIT_FAILURE;
    memset(owned, 0, sizeof(owned));
    if (argc < 3 || (size_t)(argc - 2) > INPUT_CAPACITY) {
        (void)fprintf(stderr, "usage: %s OUTPUT.pack ASSET_NAME=INPUT_FILE [... ]\n", argv[0]);
        return EXIT_FAILURE;
    }
    count = (size_t)(argc - 2);
    for (i = 0u; i < count; ++i) {
        char *separator = strchr(argv[i + 2], '=');
        size_t name_length;
        if (separator == NULL || separator == argv[i + 2] || separator[1] == '\0') {
            (void)fprintf(stderr, "invalid asset mapping: %s\n", argv[i + 2]);
            goto done;
        }
        name_length = (size_t)(separator - argv[i + 2]);
        owned[i].name = (char *)malloc(name_length + 1u);
        if (owned[i].name == NULL) goto done;
        memcpy(owned[i].name, argv[i + 2], name_length);
        owned[i].name[name_length] = '\0';
        if (!read_file(separator + 1, &owned[i].bytes, &owned[i].size)) {
            (void)fprintf(stderr, "cannot read %s: %s\n", separator + 1, strerror(errno));
            goto done;
        }
        sources[i].name = owned[i].name;
        sources[i].bytes = owned[i].bytes;
        sources[i].size = owned[i].size;
    }
    if (hyr_pack_measure(sources, count, &required) != HYR_PACK_OK) {
        (void)fprintf(stderr, "asset list is invalid or exceeds pack limits\n");
        goto done;
    }
    pack = (uint8_t *)malloc(required == 0u ? 1u : required);
    if (pack == NULL) goto done;
    if (hyr_pack_build(sources, count, pack, required, &written) != HYR_PACK_OK || written != required) {
        (void)fprintf(stderr, "pack generation failed\n");
        goto done;
    }
    temporary = (char *)malloc(strlen(argv[1]) + 5u);
    if (temporary == NULL) goto done;
    (void)sprintf(temporary, "%s.tmp", argv[1]);
    output = fopen(temporary, "wb");
    if (output == NULL) {
        (void)fprintf(stderr, "cannot create %s: %s\n", temporary, strerror(errno));
        goto done;
    }
    if (fwrite(pack, 1u, required, output) != required || fflush(output) != 0) {
        (void)fprintf(stderr, "failed writing temporary pack\n");
        goto done;
    }
    if (fclose(output) != 0) {
        output = NULL;
        goto done;
    }
    output = NULL;
    if (rename(temporary, argv[1]) != 0) {
        (void)fprintf(stderr, "cannot publish %s: %s (temporary file retained)\n", argv[1], strerror(errno));
        goto done;
    }
    (void)printf("cooked %zu assets into %s (%zu bytes)\n", count, argv[1], required);
    result = EXIT_SUCCESS;

done:
    if (output != NULL) (void)fclose(output);
    free(temporary);
    free(pack);
    cleanup(owned, count);
    return result;
}
