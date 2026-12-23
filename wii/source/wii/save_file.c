/* The card must be mounted and SAVE_DIR created by the caller. */
#include "save_file.h"
#include <errno.h>
#include <stdio.h>

#define SAVE_DAT SAVE_DIR "/save.dat"
#define SAVE_BAK SAVE_DIR "/save.bak"
#define SAVE_TMP SAVE_DIR "/save.tmp"

typedef enum { VALID, MISSING, CORRUPT, IO_ERROR } FileStatus;

static FileStatus read_save(const char *path, SaveData *out) {
    FILE *f = fopen(path, "rb");
    if (!f) return errno == ENOENT ? MISSING : IO_ERROR;
    uint8_t buf[SAVE_MAX_BYTES + 1];
    size_t n = fread(buf, 1, sizeof buf, f);
    bool error = ferror(f);
    if (fclose(f) != 0 || error) return IO_ERROR;
    return n <= SAVE_MAX_BYTES && save_decode(out, buf, n) ? VALID : CORRUPT;
}

bool load_save(SaveData *out) {
    if (read_save(SAVE_DAT, out) == VALID || read_save(SAVE_BAK, out) == VALID) return true;
    save_defaults(out);
    return false;
}

bool write_save(const SaveData *s) {
    uint8_t buf[SAVE_MAX_BYTES];
    size_t n = save_encode(s, buf, sizeof buf);
    if (!n) return false;
    FILE *f = fopen(SAVE_TMP, "wb");
    if (!f) return false;
    bool ok = fwrite(buf, 1, n, f) == n;
    ok = fflush(f) == 0 && ok;
    ok = fclose(f) == 0 && ok;
    SaveData check;
    if (!ok || read_save(SAVE_TMP, &check) != VALID) return false;

    /* libfat rename needs a free destination. Only a validated primary may replace
     * the backup. On read errors leave both files alone until the next save. */
    switch (read_save(SAVE_DAT, &check)) {
    case VALID:
        if (remove(SAVE_BAK) != 0 && errno != ENOENT) return false;
        if (rename(SAVE_DAT, SAVE_BAK) != 0) return false;
        break;
    case CORRUPT:
        if (remove(SAVE_DAT) != 0) return false;
        break;
    case IO_ERROR: return false;
    case MISSING: break;
    }
    return rename(SAVE_TMP, SAVE_DAT) == 0 && read_save(SAVE_DAT, &check) == VALID;
}
