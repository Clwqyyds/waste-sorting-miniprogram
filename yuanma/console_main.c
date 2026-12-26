#include "api.h"
#include <stdio.h>
#include <string.h>

#define MAX_ROWS 100

static void showMenu(int role)
{
    printf("\n========== 校园垃圾分类查询与积分系统 ==========\n");
    if (role == ROLE_GUEST) {
        printf("  1. 垃圾分类查询\n");
        printf("  2. 用户注册\n");
        printf("  3. 用户登录\n");
        printf("  4. 积分排行榜\n");
        printf("  0. 退出系统\n");
    } else if (role == ROLE_STUDENT) {
        printf("  1. 垃圾分类查询\n");
        printf("  2. 分类答题赚积分\n");
        printf("  3. 我的积分与答题明细\n");
        printf("  4. 积分兑换\n");
        printf("  5. 积分排行榜\n");
        printf("  6. 退出登录\n");
        printf("  0. 退出系统\n");
    } else {
        printf("  1. 垃圾分类查询\n");
        printf("  2. 新增垃圾条目\n");
        printf("  3. 修改垃圾条目\n");
        printf("  4. 删除垃圾条目\n");
        printf("  5. 查看全部用户与流水\n");
        printf("  6. 恢复初始数据\n");
        printf("  7. 退出登录\n");
        printf("  0. 退出系统\n");
    }
}

static void printQueryRows(const ApiQueryRow *rows, int n)
{
    char buf[LINE_LEN];
    Garbage tmp;
    int i;
    for (i = 0; i < n; i++) {
        strncpy(tmp.name, rows[i].name, NAME_LEN - 1);
        tmp.name[NAME_LEN - 1] = '\0';
        tmp.bin = rows[i].bin;
        strncpy(tmp.guide, rows[i].guide, GUIDE_LEN - 1);
        tmp.guide[GUIDE_LEN - 1] = '\0';
        tmp.points = rows[i].points;
        garbageFormatItem(&tmp, buf, sizeof(buf));
        printf("  %s\n", buf);
    }
    printf("共 %d 条结果。\n", n);
}

static void printTextRows(const char *rows, int n, int rowSize)
{
    int i;
    for (i = 0; i < n; i++) {
        printf("  %s\n", rows + (size_t)i * rowSize);
    }
}

/* 分类查询：复用 apiQuery，支持别名与模糊匹配 */
static void consoleQueryMenu(AppContext *ctx)
{
    ApiQueryRow rows[MAX_ROWS];
    char key[NAME_LEN];
    int choice, bin, n;

    while (1) {
        printf("\n--- 垃圾分类查询 ---\n");
        printf("1. 按物品名精确查询（支持别名）\n");
        printf("2. 按关键字模糊查询\n");
        printf("3. 按垃圾桶类别浏览\n");
        printf("0. 返回上级菜单\n");
        if (!readInt("请选择：", &choice)) {
            return;
        }
        if (choice == 0) {
            return;
        }
        if (choice == 1 || choice == 2) {
            readStr(choice == 1 ? "请输入物品名：" : "请输入关键字：",
                    key, sizeof(key));
            n = apiQuery(ctx, key, -1, rows, MAX_ROWS);
            printQueryRows(rows, n);
        } else if (choice == 3) {
            printf("0 可回收物  1 有害垃圾  2 厨余垃圾  3 其他垃圾\n");
            if (!readInt("请输入桶号：", &bin)) {
                return;
            }
            if (bin < 0 || bin >= BIN_TYPE_COUNT) {
                printf("桶号无效！\n");
                continue;
            }
            n = apiQuery(ctx, "", bin, rows, MAX_ROWS);
            printQueryRows(rows, n);
        } else {
            printf("无效选项，请重新选择。\n");
        }
    }
}

static void consoleRegister(AppContext *ctx)
{
    char id[MAX_ID], pwd[MAX_PWD], pwd2[MAX_PWD];
    ApiResult r;

    printf("\n--- 用户注册 ---\n");
    readStr("请输入学号：", id, sizeof(id));
    readStr("请输入密码：", pwd, sizeof(pwd));
    readStr("请再次输入密码：", pwd2, sizeof(pwd2));
    r = apiRegister(ctx, id, pwd, pwd2);
    printf("%s\n", r.msg);
}

static void consoleLogin(AppContext *ctx)
{
    char id[MAX_ID], pwd[MAX_PWD];
    ApiResult r;
    int role = ROLE_GUEST;
    int attempt;

    printf("\n--- 用户登录 ---\n");
    readStr("请输入学号：", id, sizeof(id));
    if (id[0] == '\0') {
        return;
    }
    if (strcmp(id, "admin") != 0 &&
        userFind(&ctx->users, id) == NULL) {
        printf("学号不存在，请先注册！\n");
        return;
    }
    for (attempt = 1; attempt <= 3; attempt++) {
        readStr("请输入密码：", pwd, sizeof(pwd));
        r = apiLogin(ctx, id, pwd, &role);
        printf("%s\n", r.msg);
        if (r.ok) {
            return;
        }
        if (attempt == 3) {
            printf("连续 3 次密码错误，已拒绝本次登录！\n");
        }
    }
}

/* 随机答题：出题与判分全部调用 api_* */
static void consoleQuizMenu(AppContext *ctx)
{
    char item[NAME_LEN];
    char ans[64];
    int chosen;
    ApiQuizOutcome o;
    const char *lastItem = NULL;

    if (ctx->gt.count == 0) {
        printf("垃圾库为空，无法出题，请联系管理员添加条目。\n");
        return;
    }
    printf("\n--- 分类答题赚积分（随机出题，每日上限 %d 分）---\n", DAILY_POINT_LIMIT);
    printf("规则：系统随机给出物品，选择桶号 0~3 作答；同一物品当天首次答对才计分。\n");
    printf("退出方式：输入 q 或 -1 可随时退出答题，返回上级菜单。\n");

    while (1) {
        if (!apiQuizPick(&ctx->gt, lastItem, item, sizeof(item))) {
            break;
        }
        lastItem = item;
        printf("\n【题目】请将「%s」投入哪个垃圾桶？\n", item);
        printf("  0 可回收物   1 有害垃圾   2 厨余垃圾   3 其他垃圾\n");
        readStr("请选择（0~3 作答；输入 q 或 -1 退出答题）：", ans, sizeof(ans));
        if (ans[0] == '\0') {
            continue;
        }
        if (strcmp(ans, "q") == 0 || strcmp(ans, "Q") == 0 || strcmp(ans, "-1") == 0) {
            printf("已退出答题，返回上级菜单。\n");
            return;
        }
        if (sscanf(ans, "%d", &chosen) != 1 ||
            chosen < 0 || chosen >= BIN_TYPE_COUNT) {
            printf("输入无效：请输入 0~3 的桶号，或输入 q / -1 退出答题。\n");
            continue;
        }
        o = apiQuizSubmit(ctx, item, chosen);
        printf("%s\n", o.msg);
        printf("标准答案：%s（%d）；投放指引：%s\n",
               binName(o.correct_bin), o.correct_bin, o.guide);
        printf("今日累计得分：%d/%d，当前总积分：%d。\n",
               o.today_points, DAILY_POINT_LIMIT, o.total_points);
    }
}

static void consoleMyRecords(AppContext *ctx)
{
    static char rows[MAX_ROWS][API_ROW_LEN];
    User *u = userFind(&ctx->users, ctx->currentUserId);
    int attempts, correct, earned, n;

    if (u != NULL) {
        printf("\n当前学号：%s，总积分：%d。\n", u->id, u->points);
    }
    n = apiGetMyRecords(ctx, &rows[0][0], MAX_ROWS, API_ROW_LEN);
    apiGetMyStats(ctx, &attempts, &correct, &earned);
    if (attempts == 0) {
        printf("暂无答题记录。\n");
        return;
    }
    printf("累计答题 %d 次，答对 %d 次，答对率 %.1f%%，累计得分 %d 分。\n",
           attempts, correct, (double)correct * 100.0 / attempts, earned);
    printf("--- 我的答题明细 ---\n");
    printTextRows(&rows[0][0], n, API_ROW_LEN);
}

static void consoleRedeem(AppContext *ctx)
{
    ApiPrize prizes[8];
    User *u = userFind(&ctx->users, ctx->currentUserId);
    ApiResult r;
    int n, i, id, newPoints;

    if (u == NULL) {
        printf("当前用户不存在，请重新登录！\n");
        return;
    }
    n = apiGetPrizes(prizes, 8);
    printf("\n--- 积分兑换目录（当前积分：%d）---\n", u->points);
    for (i = 0; i < n; i++) {
        printf("  %d. %-14s %d 分\n", prizes[i].id, prizes[i].name, prizes[i].cost);
    }
    if (!readInt("请输入奖品编号（0 返回）：", &id)) {
        return;
    }
    if (id == 0) {
        return;
    }
    r = apiRedeem(ctx, id, &newPoints);
    printf("%s\n", r.msg);
}

static void consoleRanking(AppContext *ctx)
{
    ApiRankRow rows[10];
    int n = apiGetRanking(ctx, rows, 10);
    int i;
    if (n == 0) {
        printf("暂无学生用户，排行榜为空。\n");
        return;
    }
    printf("\n--- 积分排行榜（前 10 名）---\n");
    printf("  排名  学号                  总积分\n");
    for (i = 0; i < n; i++) {
        printf("  %2d    %-20s %d\n", i + 1, rows[i].id, rows[i].points);
    }
}

/* 管理员：新增条目 */
static void consoleAdminAdd(AppContext *ctx)
{
    char name[NAME_LEN], guide[GUIDE_LEN];
    int bin, points;
    ApiResult r;

    printf("\n--- 新增垃圾条目 ---\n");
    readStr("请输入物品名：", name, sizeof(name));
    printf("0 可回收物  1 有害垃圾  2 厨余垃圾  3 其他垃圾\n");
    if (!readInt("请输入桶号：", &bin)) {
        return;
    }
    readStr("请输入投放指引：", guide, sizeof(guide));
    if (!readInt("答对分值（输入 0 使用桶默认分值）：", &points)) {
        return;
    }
    r = apiGarbageAdd(ctx, name, bin, guide, points);
    printf("%s\n", r.msg);
}

/* 管理员：修改条目 */
static void consoleAdminModify(AppContext *ctx)
{
    char name[NAME_LEN], guide[GUIDE_LEN];
    int bin, points;
    ApiResult r;

    printf("\n--- 修改垃圾条目 ---\n");
    readStr("请输入要修改的物品名（支持别名）：", name, sizeof(name));
    printf("0 可回收物  1 有害垃圾  2 厨余垃圾  3 其他垃圾\n");
    if (!readInt("请输入新桶号：", &bin)) {
        return;
    }
    readStr("请输入新投放指引：", guide, sizeof(guide));
    if (!readInt("新分值（输入 0 使用桶默认分值）：", &points)) {
        return;
    }
    r = apiGarbageModify(ctx, name, bin, guide, points);
    printf("%s\n", r.msg);
}

/* 管理员：删除条目（二次确认） */
static void consoleAdminDelete(AppContext *ctx)
{
    char name[NAME_LEN];
    int confirm;
    ApiResult r;

    printf("\n--- 删除垃圾条目 ---\n");
    readStr("请输入要删除的物品名（支持别名）：", name, sizeof(name));
    if (!readInt("确认删除吗？（1 确认 / 其他取消）：", &confirm)) {
        return;
    }
    if (confirm != 1) {
        printf("已取消删除。\n");
        return;
    }
    r = apiGarbageDelete(ctx, name);
    printf("%s\n", r.msg);
}

static void consoleAdminShowAll(AppContext *ctx)
{
    static char rows[MAX_ROWS][API_ROW_LEN];
    int n;

    n = apiGetAllUsers(ctx, &rows[0][0], MAX_ROWS, API_ROW_LEN);
    printf("\n--- 全部学生用户（共 %d 人，不含管理员）---\n", n);
    printTextRows(&rows[0][0], n, API_ROW_LEN);

    n = apiGetAllQuizRecords(ctx, &rows[0][0], MAX_ROWS, API_ROW_LEN);
    printf("\n--- 全部答题流水（共 %d 条，最新在前）---\n", n);
    printTextRows(&rows[0][0], n, API_ROW_LEN);

    n = apiGetAllRedeemRecords(ctx, &rows[0][0], MAX_ROWS, API_ROW_LEN);
    printf("\n--- 全部兑换流水（共 %d 条，最新在前）---\n", n);
    printTextRows(&rows[0][0], n, API_ROW_LEN);
}

static void consoleAdminRestore(AppContext *ctx)
{
    int confirm;
    ApiResult r;

    printf("\n--- 恢复初始数据 ---\n");
    printf("将把当前 4 个数据文件备份为 .bak，然后恢复 30 条预置垃圾并清空用户/流水。\n");
    if (!readInt("确认继续？（1 确认 / 其他取消）：", &confirm) || confirm != 1) {
        printf("已取消恢复。\n");
        return;
    }
    r = apiRestoreData(ctx);
    printf("%s\n", r.msg);
}

int main(void)
{
    AppContext ctx;
    int choice;

    initConsole();
    apiInit(&ctx);

    while (1) {
        showMenu(ctx.role);
        if (!readInt("请选择：", &choice)) {
            break;
        }
        if (choice == 0) {
            printf("已退出系统，再见！\n");
            break;
        }
        if (ctx.role == ROLE_GUEST) {
            switch (choice) {
            case 1: consoleQueryMenu(&ctx); break;
            case 2: consoleRegister(&ctx); break;
            case 3: consoleLogin(&ctx); break;
            case 4: consoleRanking(&ctx); break;
            default: printf("无效选项，请重新选择。\n"); break;
            }
        } else if (ctx.role == ROLE_STUDENT) {
            switch (choice) {
            case 1: consoleQueryMenu(&ctx); break;
            case 2: consoleQuizMenu(&ctx); break;
            case 3: consoleMyRecords(&ctx); break;
            case 4: consoleRedeem(&ctx); break;
            case 5: consoleRanking(&ctx); break;
            case 6:
                apiLogout(&ctx);
                printf("已退出登录，返回游客菜单。\n");
                break;
            default: printf("无效选项，请重新选择。\n"); break;
            }
        } else {
            switch (choice) {
            case 1: consoleQueryMenu(&ctx); break;
            case 2: consoleAdminAdd(&ctx); break;
            case 3: consoleAdminModify(&ctx); break;
            case 4: consoleAdminDelete(&ctx); break;
            case 5: consoleAdminShowAll(&ctx); break;
            case 6: consoleAdminRestore(&ctx); break;
            case 7:
                apiLogout(&ctx);
                printf("已退出登录，返回游客菜单。\n");
                break;
            default: printf("无效选项，请重新选择。\n"); break;
            }
        }
    }

    apiDestroy(&ctx);
    return 0;
}
