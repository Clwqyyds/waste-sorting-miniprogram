#include "user.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INIT_CAP 8

static void copyStr(char *dst, const char *src, int size)
{
    strncpy(dst, src, size - 1);
    dst[size - 1] = '\0';
}

static int userReserve(UserList *list, int need)
{
    User *tmp;
    int cap;
    if (need <= list->capacity) {
        return 1;
    }
    cap = list->capacity > 0 ? list->capacity : INIT_CAP;
    while (cap < need) {
        cap *= 2;
    }
    tmp = (User *)realloc(list->data, (size_t)cap * sizeof(User));
    if (tmp == NULL) {
        return 0;
    }
    list->data = tmp;
    list->capacity = cap;
    return 1;
}

/* 排行榜比较：积分降序，同分按学号升序 */
static int userCmp(const User *a, const User *b)
{
    if (a->points != b->points) {
        return (a->points > b->points) ? -1 : 1;
    }
    return strcmp(a->id, b->id);
}

static void rankQuickSort(User *a, int left, int right)
{
    int i = left;
    int j = right;
    User key;
    if (left >= right) {
        return;
    }
    key = a[left];
    while (i < j) {
        while (i < j && userCmp(&a[j], &key) >= 0) {
            j--;
        }
        if (i < j) {
            a[i++] = a[j];
        }
        while (i < j && userCmp(&a[i], &key) <= 0) {
            i++;
        }
        if (i < j) {
            a[j--] = a[i];
        }
    }
    a[i] = key;
    rankQuickSort(a, left, i - 1);
    rankQuickSort(a, i + 1, right);
}

void userListInit(UserList *list)
{
    list->data = NULL;
    list->count = 0;
    list->capacity = 0;
}

void userListFree(UserList *list)
{
    free(list->data);
    list->data = NULL;
    list->count = 0;
    list->capacity = 0;
}

int userLoad(UserList *list, const char *path)
{
    FILE *fp = fopen(path, "r");
    char line[LINE_LEN];

    if (fp == NULL) {
        fp = fopen(path, "w");
        if (fp == NULL) {
            return -1;
        }
        fclose(fp);
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        char *id, *pwd, *pts;
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') {
            line[len - 1] = '\0';
        }
        id = strtok(line, "|");
        pwd = strtok(NULL, "|");
        pts = strtok(NULL, "|");
        if (id == NULL || pwd == NULL || pts == NULL) {
            continue;
        }
        if (!userReserve(list, list->count + 1)) {
            fclose(fp);
            return -1;
        }
        copyStr(list->data[list->count].id, id, MAX_ID);
        copyStr(list->data[list->count].password, pwd, MAX_PWD);
        list->data[list->count].points = atoi(pts);
        list->count++;
    }
    fclose(fp);
    return 0;
}

int userSave(const UserList *list, const char *path)
{
    FILE *fp = fopen(path, "w");
    int i;
    if (fp == NULL) {
        return -1;
    }
    for (i = 0; i < list->count; i++) {
        fprintf(fp, "%s|%s|%d\n",
                list->data[i].id, list->data[i].password, list->data[i].points);
    }
    fclose(fp);
    return 0;
}

User *userFind(UserList *list, const char *id)
{
    int i;
    for (i = 0; i < list->count; i++) {
        if (strcmp(list->data[i].id, id) == 0) {
            return &list->data[i];
        }
    }
    return NULL;
}

/* 追加新用户，返回 1 成功，0 内存不足 */
int userAppend(UserList *list, const char *id, const char *pwd, int points)
{
    User *u;
    if (!userReserve(list, list->count + 1)) {
        return 0;
    }
    u = &list->data[list->count];
    copyStr(u->id, id, MAX_ID);
    copyStr(u->password, pwd, MAX_PWD);
    u->points = points;
    list->count++;
    return 1;
}

void userAddPoints(UserList *list, const char *id, int delta)
{
    User *u = userFind(list, id);
    if (u == NULL) {
        return;
    }
    u->points += delta;
    if (u->points < 0) {
        u->points = 0;
    }
    userSave(list, FILE_USERS);
}

/* 复制用户数组并按积分降序快排，输出前 max 名 */
void userGetRanking(const UserList *list, User *out, int max)
{
    int i;
    if (list->count <= 0 || max <= 0) {
        return;
    }
    for (i = 0; i < list->count; i++) {
        out[i] = list->data[i];
    }
    rankQuickSort(out, 0, list->count - 1);
}
