#include "common.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#endif

void initConsole(void)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

void clearInputBuffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) { }
}

int readInt(const char *prompt, int *out)
{
    char line[LINE_LEN];
    int v;
    while (1) {
        printf("%s", prompt);
        if (fgets(line, sizeof(line), stdin) == NULL) {
            return 0;
        }
        if (sscanf(line, "%d", &v) == 1) {
            *out = v;
            return 1;
        }
        printf("输入无效，请重新输入数字！\n");
    }
}

void readStr(const char *prompt, char *buf, int size)
{
    int len;
    printf("%s", prompt);
    if (fgets(buf, size, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    len = (int)strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    } else {
        clearInputBuffer();
    }
}

void getNowStr(char *buf, int size)
{
    time_t now = time(NULL);
    struct tm *p = localtime(&now);
    if (p == NULL) {
        buf[0] = '\0';
        return;
    }
    strftime(buf, size, "%Y-%m-%d %H:%M", p);
}

const char *binName(int bin)
{
    static const char *names[BIN_TYPE_COUNT] = {
        "可回收物", "有害垃圾", "厨余垃圾", "其他垃圾"
    };
    if (bin < 0 || bin >= BIN_TYPE_COUNT) {
        return "未知类别";
    }
    return names[bin];
}

int pointsOfBin(int bin)
{
    static const int pts[BIN_TYPE_COUNT] = {5, 8, 2, 1};
    if (bin < 0 || bin >= BIN_TYPE_COUNT) {
        return 0;
    }
    return pts[bin];
}
