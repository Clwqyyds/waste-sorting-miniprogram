#ifndef USER_H
#define USER_H

#include "common.h"

#define FILE_USERS "users.dat"

typedef struct User {
    char id[MAX_ID];
    char password[MAX_PWD];
    int  points;
} User;

typedef struct UserList {
    User *data;
    int   count;
    int   capacity;
} UserList;

void   userListInit(UserList *list);
void   userListFree(UserList *list);
int    userLoad(UserList *list, const char *path);
int    userSave(const UserList *list, const char *path);
User  *userFind(UserList *list, const char *id);
int    userAppend(UserList *list, const char *id, const char *pwd, int points);
void   userAddPoints(UserList *list, const char *id, int delta);
void   userGetRanking(const UserList *list, User *out, int max);

#endif
