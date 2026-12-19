#ifndef BYC_SAVE_FILE_H
#define BYC_SAVE_FILE_H

#include "../core/save.h"

#ifndef SAVE_DIR
#define SAVE_DIR "sd:/apps/backyardcornhole/data"
#endif

bool load_save(SaveData *out);
bool write_save(const SaveData *s);

#endif
