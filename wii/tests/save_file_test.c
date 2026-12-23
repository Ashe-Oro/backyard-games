/* Fail one I/O operation at a time against real files in a disposable directory. */
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum { OK, WRITE, FLUSH, CLOSE, BAD_TMP, READ, REMOVE, ROTATE, PROMOTE, BAD_DAT };
static int fault;
static int move_file(const char *from, const char *to) {
    int rotating = strstr(to, ".bak") != NULL;
    if (fault == (rotating ? ROTATE : PROMOTE)) return -1;
    int result = rename(from, to);
    if (!result && fault == BAD_DAT && !rotating) assert(truncate(to, 4) == 0);
    return result;
}

/* Interpose only on the platform implementation. Keep the codec and fixture I/O real. */
#define SAVE_DIR "."
#define fwrite(buf, size, n, f) (fault == WRITE ? 0u : fault == BAD_TMP ? fwrite(buf, size, n-1, f)+1 : fwrite(buf, size, n, f))
#define fflush(f) (fault == FLUSH ? EOF : fflush(f))
#define fclose(f) (fclose(f) || fault == CLOSE)
#define fopen(path, mode) (fault == READ && strstr(path, ".dat") ? (errno = EIO, (FILE *)NULL) : fopen(path, mode))
#define remove(path) (fault == REMOVE ? (errno = EIO, -1) : remove(path))
#define rename move_file
#include "../source/wii/save_file.c"
#undef fwrite
#undef fflush
#undef fclose
#undef fopen
#undef remove
#undef rename

int main(void) {
    char dir[] = "/tmp/byc-save.XXXXXX";
    if (!mkdtemp(dir) || chdir(dir) != 0) return 1;
    int cases = 0;
    for (int corrupt = 0; corrupt <= 1; corrupt++) {
        for (int fail = OK; fail <= BAD_DAT; fail++) {
            if (corrupt && fail == ROTATE) continue;  /* No rotation on recovery. */
            SaveData s, loaded;
            save_defaults(&s);
            s.career_fight = s.career_wins = 3;
            assert(write_save(&s));
            s.career_fight = s.career_wins = 4;
            assert(write_save(&s));
            if (corrupt) assert(truncate(SAVE_DAT, 4) == 0);
            int previous = corrupt ? 3 : 4;
            assert(load_save(&loaded) && loaded.career_fight == previous);
            s.career_fight = s.career_wins = 5;
            fault = fail;
            assert(write_save(&s) == (fail == OK));
            fault = OK;
            assert(load_save(&loaded) && loaded.career_fight == (fail == OK ? 5 : previous));
            if (corrupt || fail == OK)
                assert(read_save(SAVE_BAK, &loaded) == VALID && loaded.career_fight == previous);
            remove(SAVE_DAT); remove(SAVE_BAK); remove(SAVE_TMP);
            cases++;
        }
    }
    if (chdir("/") != 0 || rmdir(dir) != 0) return 1;
    printf("save file tests: %d cases passed\n", cases);
    return 0;
}
