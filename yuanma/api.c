#include "api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define API_MAX_ROWS 200

/* 恢复初始数据时重新生成的 30 条预置垃圾数据 */
static const char *DEFAULT_GARBAGE[] = {
    "矿泉水瓶|0|倒空液体、压扁后投入可回收物桶|5",
    "快递纸箱|0|拆平并去除胶带后投入可回收物桶|5",
    "旧报纸|0|保持干燥、捆好后投入可回收物桶|5",
    "易拉罐|0|倒空并简单冲洗后投入可回收物桶|5",
    "玻璃饮料瓶|0|倒空后轻放，避免破碎|5",
    "旧书本|0|去除塑料封膜后投入可回收物桶|5",
    "塑料奶茶杯|0|倒净残液，杯身与杯盖分开投放|5",
    "旧衣物|0|洗净打包，投入可回收物桶或旧衣回收箱|5",
    "废铁架|0|去除附着的塑料件后投放|5",
    "洗发水瓶|0|倒空残留并冲洗后投放|5",
    "废电池|1|投入有害垃圾桶，勿与生活垃圾混放|8",
    "过期药品|1|连同包装一起投入有害垃圾桶|8",
    "废荧光灯管|1|轻拿轻放避免破碎，投入有害垃圾桶|8",
    "废油漆桶|1|盖紧桶盖后投入有害垃圾桶|8",
    "杀虫剂罐|1|压力罐勿挤压穿刺，投入有害垃圾桶|8",
    "过期化妆品|1|连同容器一起投入有害垃圾桶|8",
    "废温度计|1|水银温度计需密封后投入有害垃圾桶|8",
    "苹果核|2|去除果袋后投入厨余垃圾桶|2",
    "外卖剩饭|2|沥干汤水、去除塑料袋后投放|2",
    "香蕉皮|2|投入厨余垃圾桶|2",
    "菜叶|2|沥干水分后投入厨余垃圾桶|2",
    "茶叶渣|2|滤干茶水后投入厨余垃圾桶|2",
    "西瓜皮|2|沥干后投入厨余垃圾桶|2",
    "鸡蛋壳|2|投入厨余垃圾桶|2",
    "用过的纸巾|3|受污染纸巾不可回收，投入其他垃圾桶|1",
    "口罩|3|投入其他垃圾桶，破损后请及时更换|1",
    "一次性筷子|3|投入其他垃圾桶|1",
    "餐盒|3|清空剩饭残渣、沥干后投入其他垃圾桶|1",
    "污损塑料袋|3|沾有油污的塑料袋投入其他垃圾桶|1",
    "陶瓷碎片|3|用纸张包裹后投入其他垃圾桶|1"
};
#define DEFAULT_COUNT ((int)(sizeof(DEFAULT_GARBAGE) / sizeof(DEFAULT_GARBAGE[0])))

static void copyStr(char *dst, const char *src, int size)
{
    strncpy(dst, src, size - 1);
    dst[size - 1] = '\0';
}

static void setResult(ApiResult *r, int ok, const char *msg)
{
    r->ok = ok;
    copyStr(r->msg, msg, API_MSG_LEN);
}

static void fillQueryRow(ApiQueryRow *row, const Garbage *g)
{
    copyStr(row->name, g->name, NAME_LEN);
    copyStr(row->guide, g->guide, GUIDE_LEN);
    row->bin = g->bin;
    row->points = g->points;
}

static int hasPipe(const char *s)
{
    return strchr(s, '|') != NULL;
}

static int backupFile(const char *src, const char *dst)
{
    FILE *fin = fopen(src, "rb");
    FILE *fout;
    int c;

    if (fin == NULL) {
        fout = fopen(dst, "wb");
        if (fout == NULL) {
            return 0;
        }
        fclose(fout);
        return 1;
    }
    fout = fopen(dst, "wb");
    if (fout == NULL) {
        fclose(fin);
        return 0;
    }
    while ((c = fgetc(fin)) != EOF) {
        fputc(c, fout);
    }
    fclose(fin);
    fclose(fout);
    return 1;
}

void apiInit(AppContext *ctx)
{
    garbageInit(&ctx->gt);
    userListInit(&ctx->users);
    ctx->role = ROLE_GUEST;
    ctx->currentUserId[0] = '\0';
    srand((unsigned int)time(NULL));
    garbageLoad(&ctx->gt, FILE_GARBAGE);
    userLoad(&ctx->users, FILE_USERS);
}

void apiDestroy(AppContext *ctx)
{
    userListFree(&ctx->users);
    garbageFree(&ctx->gt);
    ctx->role = ROLE_GUEST;
    ctx->currentUserId[0] = '\0';
}

ApiResult apiRegister(AppContext *ctx, const char *id, const char *pwd, const char *pwd2)
{
    ApiResult r;
    if (id[0] == '\0' || pwd[0] == '\0') {
        setResult(&r, 0, "学号和密码不能为空！");
        return r;
    }
    if (hasPipe(id) || hasPipe(pwd)) {
        setResult(&r, 0, "学号或密码不能包含分隔符 '|'！");
        return r;
    }
    if (strcmp(id, "admin") == 0) {
        setResult(&r, 0, "学号 admin 为管理员专用，拒绝注册！");
        return r;
    }
    if (userFind(&ctx->users, id) != NULL) {
        setResult(&r, 0, "学号已存在，注册失败！");
        return r;
    }
    if (strcmp(pwd, pwd2) != 0) {
        setResult(&r, 0, "两次输入的密码不一致，注册失败！");
        return r;
    }
    if (!userAppend(&ctx->users, id, pwd, 0)) {
        setResult(&r, 0, "内存不足，注册失败！");
        return r;
    }
    if (userSave(&ctx->users, FILE_USERS) != 0) {
        ctx->users.count--;
        setResult(&r, 0, "保存用户数据失败，注册已撤销！");
        return r;
    }
    snprintf(r.msg, sizeof(r.msg), "注册成功！学号 %s，初始积分 0。", id);
    r.ok = 1;
    return r;
}

ApiResult apiLogin(AppContext *ctx, const char *id, const char *pwd, int *role)
{
    ApiResult r;
    User *u;
    if (strcmp(id, "admin") == 0) {
        if (strcmp(pwd, "abc123") != 0) {
            setResult(&r, 0, "密码错误！");
            return r;
        }
        *role = ROLE_ADMIN;
        ctx->role = ROLE_ADMIN;
        copyStr(ctx->currentUserId, id, MAX_ID);
        setResult(&r, 1, "管理员登录成功！欢迎回来。");
        return r;
    }
    u = userFind(&ctx->users, id);
    if (u == NULL) {
        setResult(&r, 0, "学号不存在，请先注册！");
        return r;
    }
    if (strcmp(u->password, pwd) != 0) {
        setResult(&r, 0, "密码错误！");
        return r;
    }
    *role = ROLE_STUDENT;
    ctx->role = ROLE_STUDENT;
    copyStr(ctx->currentUserId, u->id, MAX_ID);
    snprintf(r.msg, sizeof(r.msg), "登录成功！欢迎 %s，当前积分 %d。", u->id, u->points);
    r.ok = 1;
    return r;
}

void apiLogout(AppContext *ctx)
{
    ctx->role = ROLE_GUEST;
    ctx->currentUserId[0] = '\0';
}

/* 精确别名优先；否则模糊匹配并可按桶筛选 */
int apiQuery(AppContext *ctx, const char *keyword, int binFilter,
             ApiQueryRow *rows, int maxRows)
{
    int n = 0, i;
    char canon[NAME_LEN];
    Garbage *exact;

    if (maxRows <= 0) {
        return 0;
    }
    if (keyword == NULL) {
        keyword = "";
    }
    exact = garbageFindAlias(&ctx->gt, keyword);
    if (exact != NULL && (binFilter < 0 || exact->bin == binFilter)) {
        fillQueryRow(&rows[0], exact);
        return 1;
    }
    copyStr(canon, garbageAliasOf(keyword), NAME_LEN);
    for (i = 0; i < HASH_SIZE && n < maxRows; i++) {
        Garbage *p = ctx->gt.buckets[i];
        while (p != NULL && n < maxRows) {
            int binOk = (binFilter < 0 || p->bin == binFilter);
            int match = (keyword[0] == '\0') ||
                        (strstr(p->name, keyword) != NULL) ||
                        (strcmp(canon, keyword) != 0 && strcmp(p->name, canon) == 0);
            if (binOk && match) {
                fillQueryRow(&rows[n], p);
                n++;
            }
            p = p->next;
        }
    }
    return n;
}

int apiQuizPick(const GarbageTable *gt, const char *avoidItem,
                char *itemOut, int size)
{
    Garbage *g = quizPickRandom(gt, avoidItem);
    if (g == NULL) {
        if (size > 0) {
            itemOut[0] = '\0';
        }
        return 0;
    }
    copyStr(itemOut, g->name, size);
    return 1;
}

ApiQuizOutcome apiQuizSubmit(AppContext *ctx, const char *item, int chosenBin)
{
    ApiQuizOutcome o;
    Garbage *g;
    User *u;
    char now[20];
    char today[11];
    int todayPts, award, scored;

    memset(&o, 0, sizeof(o));
    g = garbageFindAlias(&ctx->gt, item);
    if (g == NULL) {
        copyStr(o.msg, "该物品暂未收录，无法判分。", API_MSG_LEN);
        return o;
    }
    if (chosenBin < 0 || chosenBin >= BIN_TYPE_COUNT) {
        copyStr(o.msg, "桶号无效，请选择 0~3。", API_MSG_LEN);
        return o;
    }
    u = userFind(&ctx->users, ctx->currentUserId);
    if (u == NULL) {
        copyStr(o.msg, "当前用户不存在，请重新登录。", API_MSG_LEN);
        return o;
    }

    o.ok = 1;
    copyStr(o.item, g->name, NAME_LEN);
    copyStr(o.guide, g->guide, GUIDE_LEN);
    o.chosen_bin = chosenBin;
    o.correct_bin = g->bin;
    getNowStr(now, sizeof(now));
    copyStr(today, now, 11);

    if (chosenBin != g->bin) {
        o.is_correct = 0;
        o.award = 0;
        snprintf(o.msg, sizeof(o.msg), "回答错误！正确桶别为：%s（%d）",
                 binName(g->bin), g->bin);
    } else {
        o.is_correct = 1;
        scored = quizItemScoredToday(FILE_QUIZ, u->id, g->name, today);
        todayPts = quizGetTodayPoints(FILE_QUIZ, u->id, today);
        if (scored) {
            award = 0;
            copyStr(o.msg, "回答正确！今日已得分，不再加分。", API_MSG_LEN);
        } else if (todayPts >= DAILY_POINT_LIMIT) {
            award = 0;
            copyStr(o.msg, "回答正确！今日积分已达上限，本次不加分。", API_MSG_LEN);
        } else {
            award = g->points;
            if (todayPts + award > DAILY_POINT_LIMIT) {
                award = DAILY_POINT_LIMIT - todayPts;
            }
            if (award > 0) {
                userAddPoints(&ctx->users, u->id, award);
                snprintf(o.msg, sizeof(o.msg), "回答正确！获得 %d 分。", award);
            } else {
                copyStr(o.msg, "回答正确！今日积分已达上限，本次不加分。", API_MSG_LEN);
            }
        }
        o.award = award;
    }
    quizAppendRecord(u->id, g->name, chosenBin, g->bin, o.is_correct, o.award, now);
    o.today_points = quizGetTodayPoints(FILE_QUIZ, u->id, today);
    o.total_points = u->points;
    return o;
}

int apiGetPrizes(ApiPrize *out, int max)
{
    return redeemGetPrizes(out, max);
}

ApiResult apiRedeem(AppContext *ctx, int prizeId, int *newPoints)
{
    ApiResult r;
    ApiPrize prizes[8];
    User *u;
    char now[20];
    int n, i;

    r.ok = 0;
    r.msg[0] = '\0';
    if (newPoints != NULL) {
        *newPoints = -1;
    }
    u = userFind(&ctx->users, ctx->currentUserId);
    if (u == NULL) {
        setResult(&r, 0, "当前用户不存在，请重新登录。");
        return r;
    }
    n = apiGetPrizes(prizes, 8);
    for (i = 0; i < n; i++) {
        if (prizes[i].id == prizeId) {
            break;
        }
    }
    if (i >= n) {
        setResult(&r, 0, "奖品编号无效！");
        return r;
    }
    if (u->points < prizes[i].cost) {
        snprintf(r.msg, sizeof(r.msg), "积分不足，还差 %d 分，无法兑换「%s」！",
                 prizes[i].cost - u->points, prizes[i].name);
        return r;
    }
    userAddPoints(&ctx->users, u->id, -prizes[i].cost);
    getNowStr(now, sizeof(now));
    redeemAppendRecord(u->id, prizes[i].id, prizes[i].name, prizes[i].cost, now);
    if (newPoints != NULL) {
        *newPoints = u->points;
    }
    r.ok = 1;
    snprintf(r.msg, sizeof(r.msg), "兑换成功！已兑换「%s」，扣除 %d 分，当前积分 %d。",
             prizes[i].name, prizes[i].cost, u->points);
    return r;
}

int apiGetRanking(AppContext *ctx, ApiRankRow *out, int max)
{
    User *tmp;
    int i, n;
    if (max <= 0 || ctx->users.count <= 0) {
        return 0;
    }
    tmp = (User *)malloc((size_t)ctx->users.count * sizeof(User));
    if (tmp == NULL) {
        return 0;
    }
    userGetRanking(&ctx->users, tmp, ctx->users.count);
    n = (ctx->users.count < max) ? ctx->users.count : max;
    for (i = 0; i < n; i++) {
        copyStr(out[i].id, tmp[i].id, MAX_ID);
        out[i].points = tmp[i].points;
    }
    free(tmp);
    return n;
}

int apiGetMyRecords(AppContext *ctx, char *outRows, int maxRows, int rowSize)
{
    int attempts, correct, earned;
    return quizFormatMyRecords(FILE_QUIZ, ctx->currentUserId,
                               outRows, maxRows, rowSize,
                               &attempts, &correct, &earned);
}

void apiGetMyStats(AppContext *ctx, int *attempts, int *correct, int *earned)
{
    quizFormatMyRecords(FILE_QUIZ, ctx->currentUserId, NULL, 0, 0,
                        attempts, correct, earned);
}

int apiGetGarbageRows(AppContext *ctx, ApiQueryRow *rows, int maxRows)
{
    return apiQuery(ctx, "", -1, rows, maxRows);
}

int apiGetAllUsers(AppContext *ctx, char *outRows, int maxRows, int rowSize)
{
    int i, n = 0;
    for (i = 0; i < ctx->users.count && n < maxRows; i++) {
        snprintf(outRows + (size_t)n * rowSize, (size_t)rowSize,
                 "用户 | %s | 密码 %s | 总积分 %d",
                 ctx->users.data[i].id, ctx->users.data[i].password,
                 ctx->users.data[i].points);
        n++;
    }
    return n;
}

int apiGetAllQuizRecords(AppContext *ctx, char *outRows, int maxRows, int rowSize)
{
    (void)ctx;
    return quizFormatAllRecords(FILE_QUIZ, outRows, maxRows, rowSize);
}

int apiGetAllRedeemRecords(AppContext *ctx, char *outRows, int maxRows, int rowSize)
{
    (void)ctx;
    return redeemFormatAllRecords(FILE_REDEEM, outRows, maxRows, rowSize);
}

ApiResult apiGarbageAdd(AppContext *ctx, const char *name, int bin,
                        const char *guide, int points)
{
    ApiResult r;
    if (name[0] == '\0' || hasPipe(name) || hasPipe(guide)) {
        setResult(&r, 0, "物品名或投放指引无效！");
        return r;
    }
    if (bin < 0 || bin >= BIN_TYPE_COUNT) {
        setResult(&r, 0, "桶号无效！");
        return r;
    }
    if (points <= 0) {
        points = pointsOfBin(bin);
    }
    if (garbageFindAlias(&ctx->gt, name) != NULL) {
        setResult(&r, 0, "该条目或别名已存在，请使用修改功能。");
        return r;
    }
    if (garbageInsert(&ctx->gt, name, bin, guide, points) != 1) {
        setResult(&r, 0, "新增失败！");
        return r;
    }
    garbageSave(&ctx->gt, FILE_GARBAGE);
    setResult(&r, 1, "新增成功！");
    return r;
}

ApiResult apiGarbageModify(AppContext *ctx, const char *name, int bin,
                           const char *guide, int points)
{
    ApiResult r;
    Garbage *g = garbageFindAlias(&ctx->gt, name);
    if (g == NULL) {
        setResult(&r, 0, "未找到该条目！");
        return r;
    }
    if (bin < 0 || bin >= BIN_TYPE_COUNT) {
        setResult(&r, 0, "桶号无效！");
        return r;
    }
    if (hasPipe(guide)) {
        setResult(&r, 0, "投放指引不能包含分隔符 '|'！");
        return r;
    }
    if (points <= 0) {
        points = pointsOfBin(bin);
    }
    garbageInsert(&ctx->gt, g->name, bin, guide, points);
    garbageSave(&ctx->gt, FILE_GARBAGE);
    setResult(&r, 1, "修改成功！");
    return r;
}

ApiResult apiGarbageDelete(AppContext *ctx, const char *name)
{
    ApiResult r;
    Garbage *g = garbageFindAlias(&ctx->gt, name);
    if (g == NULL) {
        setResult(&r, 0, "未找到该条目！");
        return r;
    }
    if (!garbageDelete(&ctx->gt, g->name)) {
        setResult(&r, 0, "删除失败！");
        return r;
    }
    garbageSave(&ctx->gt, FILE_GARBAGE);
    setResult(&r, 1, "删除成功！");
    return r;
}

ApiResult apiRestoreData(AppContext *ctx)
{
    ApiResult r;
    FILE *fp;
    int i;

    if (!backupFile(FILE_GARBAGE, "garbage.dat.bak") ||
        !backupFile(FILE_USERS, "users.dat.bak") ||
        !backupFile(FILE_QUIZ, "quiz.dat.bak") ||
        !backupFile(FILE_REDEEM, "redeem.dat.bak")) {
        setResult(&r, 0, "备份未完成，恢复操作已中止！");
        return r;
    }
    fp = fopen(FILE_GARBAGE, "w");
    if (fp == NULL) {
        setResult(&r, 0, "恢复失败：无法写入垃圾库！");
        return r;
    }
    for (i = 0; i < DEFAULT_COUNT; i++) {
        fprintf(fp, "%s\n", DEFAULT_GARBAGE[i]);
    }
    fclose(fp);

    fp = fopen(FILE_USERS, "w");
    if (fp != NULL) { fclose(fp); }
    fp = fopen(FILE_QUIZ, "w");
    if (fp != NULL) { fclose(fp); }
    fp = fopen(FILE_REDEEM, "w");
    if (fp != NULL) { fclose(fp); }

    garbageFree(&ctx->gt);
    garbageInit(&ctx->gt);
    garbageLoad(&ctx->gt, FILE_GARBAGE);
    userListFree(&ctx->users);
    userListInit(&ctx->users);
    userLoad(&ctx->users, FILE_USERS);
    ctx->role = ROLE_GUEST;
    ctx->currentUserId[0] = '\0';
    snprintf(r.msg, sizeof(r.msg),
             "恢复完成：垃圾库 %d 条，用户/答题/兑换流水已清空，旧文件已备份为 .bak。",
             DEFAULT_COUNT);
    r.ok = 1;
    return r;
}
