#ifndef QUIZ_H
#define QUIZ_H

#include "common.h"
#include "garbage.h"
#include "user.h"

#define FILE_QUIZ "quiz.dat"
#define DAILY_POINT_LIMIT 30

typedef struct QuizRecord {
    char user_id[MAX_ID];
    char item[NAME_LEN];
    int  chosen_bin;
    int  correct_bin;
    int  is_correct;
    int  points;
    char time[20];
    struct QuizRecord *next;
} QuizRecord;

int      quizGetTodayPoints(const char *path, const char *userId, const char *today);
int      quizItemScoredToday(const char *path, const char *userId, const char *item, const char *today);
Garbage *quizPickRandom(const GarbageTable *t, const char *avoidItem);
int      quizAppendRecord(const char *userId, const char *item, int chosen,
                          int correct, int isCorrect, int points, const char *time);
int      quizFormatMyRecords(const char *path, const char *userId,
                             char *outRows, int maxRows, int rowSize,
                             int *attempts, int *correct, int *earned);
int      quizFormatAllRecords(const char *path, char *outRows, int maxRows, int rowSize);

#endif
