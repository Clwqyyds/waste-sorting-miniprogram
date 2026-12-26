#ifndef COMMON_H
#define COMMON_H

#define NAME_LEN     32
#define GUIDE_LEN    128
#define LINE_LEN     256
#define HASH_SIZE    101
#define MAX_ID       20
#define MAX_PWD      32
#define FILE_GARBAGE "garbage.dat"

typedef enum {
    BIN_RECYCLABLE = 0,
    BIN_HAZARDOUS,
    BIN_KITCHEN,
    BIN_OTHER,
    BIN_TYPE_COUNT
} BinType;

typedef enum {
    ROLE_GUEST = -1,
    ROLE_STUDENT = 0,
    ROLE_ADMIN = 1
} UserRole;

void initConsole(void);
void clearInputBuffer(void);
int  readInt(const char *prompt, int *out);
void readStr(const char *prompt, char *buf, int size);
void getNowStr(char *buf, int size);
const char *binName(int bin);
int  pointsOfBin(int bin);

#endif
