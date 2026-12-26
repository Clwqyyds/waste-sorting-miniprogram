#include "quiz.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void copyStr(char *dst, const char *src, int size)
{
    strncpy(dst, src, size - 1);
    dst[size - 1] = '\0';
}

/* 解析 quiz.dat 的一行：学号|物品名|所选桶|标准桶|是否答对|得分|时间 */
static int parseRecordLine(char *line, QuizRecord *r)
{
    char *f[7];
    int i;
    size_t len = strlen(line);
    if (len > 0 && line[len - 1] == '\n') {
        line[len - 1] = '\0';
    }
    for (i = 0; i < 7; i++) {
        f[i] = strtok(i == 0 ? line : NULL, "|");
        if (f[i] == NULL) {
            return 0;
        }
    }
    copyStr(r->user_id, f[0], MAX_ID);
    copyStr(r->item, f[1], NAME_LEN);
    r->chosen_bin = atoi(f[2]);
    r->correct_bin = atoi(f[3]);
    r->is_correct = atoi(f[4]);
    r->points = atoi(f[5]);
    copyStr(r->time, f[6], (int)sizeof(r->time));
    return 1;
}

static QuizRecord *quizLoadRecords(const char *path, const char *userId, int *total)
{
    FILE *fp = fopen(path, "r");
    QuizRecord *head = NULL;
    char line[LINE_LEN];
    *total = 0;

    if (fp == NULL) {
        fp = fopen(path, "w");
        if (fp == NULL) {
            return NULL;
        }
        fclose(fp);
        return NULL;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        QuizRecord tmp;
        QuizRecord *node;
        if (!parseRecordLine(line, &tmp)) {
            continue;
        }
        if (userId != NULL && strcmp(tmp.user_id, userId) != 0) {
            continue;
        }
        node = (QuizRecord *)malloc(sizeof(QuizRecord));
        if (node == NULL) {
            break;
        }
        *node = tmp;
        node->next = head;
        head = node;
        (*total)++;
    }
    fclose(fp);
    return head;
}

static void quizFreeRecords(QuizRecord *head)
{
    while (head != NULL) {
        QuizRecord *next = head->next;
        free(head);
        head = next;
    }
}

int quizGetTodayPoints(const char *path, const char *userId, const char *today)
{
    FILE *fp = fopen(path, "r");
    char line[LINE_LEN];
    int sum = 0;

    if (fp == NULL) {
        fp = fopen(path, "w");
        if (fp == NULL) {
            return 0;
        }
        fclose(fp);
        return 0;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        QuizRecord r;
        if (!parseRecordLine(line, &r)) {
            continue;
        }
        if (strcmp(r.user_id, userId) == 0 && strncmp(r.time, today, 10) == 0) {
            sum += r.points;
        }
    }
    fclose(fp);
    return sum;
}

/* 防刷分：按别名归一比较当天是否已得分 */
int quizItemScoredToday(const char *path, const char *userId, const char *item, const char *today)
{
    FILE *fp = fopen(path, "r");
    char line[LINE_LEN];

    if (fp == NULL) {
        fp = fopen(path, "w");
        if (fp == NULL) {
            return 0;
        }
        fclose(fp);
        return 0;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        QuizRecord r;
        if (!parseRecordLine(line, &r)) {
            continue;
        }
        if (strcmp(r.user_id, userId) == 0 &&
            strcmp(garbageAliasOf(r.item), garbageAliasOf(item)) == 0 &&
            r.is_correct == 1 && r.points > 0 &&
            strncmp(r.time, today, 10) == 0) {
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

int quizAppendRecord(const char *userId, const char *item, int chosen,
                     int correct, int isCorrect, int points, const char *time)
{
    FILE *fp = fopen(FILE_QUIZ, "a");
    if (fp == NULL) {
        return 0;
    }
    fprintf(fp, "%s|%s|%d|%d|%d|%d|%s\n",
            userId, item, chosen, correct, isCorrect, points, time);
    fclose(fp);
    return 1;
}

/* 取哈希表中第 index 个垃圾条目 */
static Garbage *quizNthItem(const GarbageTable *t, int index)
{
    int i, n = 0;
    for (i = 0; i < HASH_SIZE; i++) {
        Garbage *p = t->buckets[i];
        while (p != NULL) {
            if (n == index) {
                return p;
            }
            n++;
            p = p->next;
        }
    }
    return NULL;
}

/* 随机抽一题，尽量不与上一题重复 */
Garbage *quizPickRandom(const GarbageTable *t, const char *avoidItem)
{
    int attempt;
    Garbage *g;
    if (t->count <= 0) {
        return NULL;
    }
    for (attempt = 0; attempt < 5 && t->count > 1; attempt++) {
        g = quizNthItem(t, rand() % t->count);
        if (g != NULL && (avoidItem == NULL || strcmp(g->name, avoidItem) != 0)) {
            return g;
        }
    }
    return quizNthItem(t, rand() % t->count);
}

/* 格式化个人答题明细，返回条数 */
int quizFormatMyRecords(const char *path, const char *userId,
                        char *outRows, int maxRows, int rowSize,
                        int *attempts, int *correct, int *earned)
{
    QuizRecord *head, *p;
    int total = 0, right = 0, pts = 0;
    int n = 0;

    *attempts = 0;
    *correct = 0;
    *earned = 0;
    head = quizLoadRecords(path, userId, &total);
    for (p = head; p != NULL; p = p->next) {
        if (p->is_correct) {
            right++;
        }
        pts += p->points;
        if (n < maxRows) {
            snprintf(outRows + (size_t)n * rowSize, (size_t)rowSize,
                     "%s | 选%s | 标%s | %s | %d分 | %s",
                     p->item, binName(p->chosen_bin), binName(p->correct_bin),
                     p->is_correct ? "对" : "错", p->points, p->time);
            n++;
        }
    }
    *attempts = total;
    *correct = right;
    *earned = pts;
    quizFreeRecords(head);
    return n;
}

/* 格式化全部答题流水，返回条数 */
int quizFormatAllRecords(const char *path, char *outRows, int maxRows, int rowSize)
{
    QuizRecord *head, *p;
    int total = 0, n = 0;

    head = quizLoadRecords(path, NULL, &total);
    for (p = head; p != NULL && n < maxRows; p = p->next) {
        snprintf(outRows + (size_t)n * rowSize, (size_t)rowSize,
                 "答题 | %s | %s | 选%s 标%s | %s | %d分 | %s",
                 p->user_id, p->item, binName(p->chosen_bin), binName(p->correct_bin),
                 p->is_correct ? "对" : "错", p->points, p->time);
        n++;
    }
    quizFreeRecords(head);
    return n;
}
