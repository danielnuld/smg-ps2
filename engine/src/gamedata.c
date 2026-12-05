#include "gamedata.h"

#include <stdio.h>
#include <string.h>

enum {
    GT_NONE, GT_STARNUM, GT_GALAXYOPENSTAR, GT_SPECIALSTAR, GT_EVENTFLAG, GT_STORYEVENT, GT_GALAXY, GT_COMET, GT_STARPIECE,
    GT_EVENTVALUEISZERO, GT_COMPLETEMARIOANDLUIGI, GT_STORYEVENTSYNC
};
typedef struct { const char *name; u8 type, save, c1, c2; const char *s1, *s2; } GdFlag;
typedef struct { const char *name; u16 init; } GdValue;
#include "gamedata_tab.h"
#define NFLAGS ((int)(sizeof gd_flags / sizeof gd_flags[0]))
#define NVALUES ((int)(sizeof gd_values / sizeof gd_values[0]))

/* menus.bin GDAT (tools/lyt.py gdat_chunk) */
typedef struct { char name[64]; u32 progress; } GStory;
typedef struct { char name[32]; u8 open_stars, grand, pad[2]; char cond[3][40]; char pane[16]; } GInfo;
typedef struct { u8 star_mask, hidden, pad[2]; char comet[12]; u32 luigi; } GScen1;
typedef struct { char galaxy[32]; u8 n, pad[3]; GScen1 s[8]; } GScen;
static const GStory *story;
static const GInfo *info;
static const GScen *scen;
static int nstory, ninfo, nscen;

#define MAX_GAL 64
static struct {
    int ok;
    struct { char name[32]; u8 owned, visited; u16 max_coin[8]; } gal[MAX_GAL]; /* GameDataSomeGalaxyStorage */
    int ngal;
    u8 flag[(NFLAGS + 7) / 8];  /* GameEventFlagStorage */
    u16 value[NVALUES];         /* GameEventValueChecker */
    u8 story;                   /* GameDataPlayerStatus mStoryProgress */
    u32 pieces;                 /* mStockedStarPiece */
    u16 left, left_supply;      /* mPlayerLeft, mPlayerLeftSupply */
    u16 alms[16];               /* StarPieceAlmsStorage */
    u8 complete_ml;             /* UserFile isOnCompleteEndingMarioAndLuigi */
    u8 comet_pos[6], comet_land[6], comet_ready[6], comet_started; /* GalaxyCometScheduler (gd_comet_*) */
} gd;

/* names to indices through hash tables (the linear strcmp walks cost ~1.6 ms a frame in AstroGalaxy: gd_star_num
 * walked every galaxy, each through find_gal and find_scen). Same answers: a table holds indices in order, a probe
 * stops at the first index whose name matches. The galaxies' names live in gd (reset, loaded, swapped by at_start):
 * their table is checked by name and rebuilt when a walk finds one it lacks */
#define HN 1024
typedef struct { s16 at[HN]; } HTab; /* index + 1, 0 empty */
static u32 hname(const char *s) { u32 h = 2166136261u; while (*s) h = (h ^ (u8)*s++) * 16777619u; return h; }
static const char *hnm(const void *b, int stride, int ptr, int i)
{
    const char *p = (const char *)b + i * stride;
    return ptr ? *(const char *const *)p : p;
}
static void h_build(HTab *t, const void *b, int stride, int ptr, int n)
{
    memset(t, 0, sizeof *t);
    for (int i = 0; i < n && i < HN / 2; i++) {
        u32 k = hname(hnm(b, stride, ptr, i)) & (HN - 1);
        while (t->at[k]) k = (k + 1) & (HN - 1);
        t->at[k] = (s16)(i + 1);
    }
}
static int h_find(const HTab *t, const void *b, int stride, int ptr, const char *key)
{
    for (u32 k = hname(key) & (HN - 1); t->at[k]; k = (k + 1) & (HN - 1))
        if (!strcmp(hnm(b, stride, ptr, t->at[k] - 1), key)) return t->at[k] - 1;
    return -1;
}
static HTab scen_h, info_h, flag_h, gal_h;
static int flag_h_ok;

static const GScen *find_scen(const char *g)
{
    int i = h_find(&scen_h, scen, sizeof *scen, 0, g);
    return i >= 0 ? &scen[i] : NULL;
}
static const GInfo *find_info(const char *g)
{
    int i = h_find(&info_h, info, sizeof *info, 0, g);
    return i >= 0 ? &info[i] : NULL;
}
static int find_gal(const char *g)
{
    int i = h_find(&gal_h, gd.gal, sizeof gd.gal[0], 0, g);
    if (i >= 0 && i < gd.ngal) return i;
    for (i = 0; i < gd.ngal; i++)
        if (!strcmp(gd.gal[i].name, g)) { h_build(&gal_h, gd.gal, sizeof gd.gal[0], 0, gd.ngal); return i; }
    return -1;
}
static int find_flag(const char *name)
{
    if (!name) return -1;
    if (!flag_h_ok) { h_build(&flag_h, gd_flags, sizeof gd_flags[0], 1, NFLAGS); flag_h_ok = 1; }
    return h_find(&flag_h, gd_flags, sizeof gd_flags[0], 1, name);
}

int gd_scenario_num(const char *g) { const GScen *s = find_scen(g); return s ? s->n : 0; }
int gd_power_star_num(const char *g)
{
    const GScen *s = find_scen(g);
    int n = 0;
    for (int i = 0; s && i < s->n && i < 8; i++) n += s->s[i].star_mask != 0;
    return n;
}
int gd_scenario_star_mask(const char *g, int sc) { const GScen *s = find_scen(g); return s && sc >= 1 && sc <= s->n ? s->s[sc - 1].star_mask : 0; }
const char *gd_scenario_comet(const char *g, int sc) { const GScen *s = find_scen(g); return s && sc >= 1 && sc <= s->n ? s->s[sc - 1].comet : ""; }
int gd_scenario_hidden(const char *g, int sc) { const GScen *s = find_scen(g); return s && sc >= 1 && sc <= s->n ? s->s[sc - 1].hidden : 0; }
int gd_placed_hidden_star_scenario(const char *g, int star) /* MR::getPlacedHiddenStarScenarioNo (SceneUtil.cpp:263) */
{
    int normal = 0;
    if (!strcmp(g, "HeavenlyBeachGalaxy") && star == 6) return 3; /* cPlacedHiddenStarInfoTable */
    for (int i = 1; i <= gd_scenario_num(g); i++) normal += !gd_scenario_comet(g, i)[0]; /* getNormalScenarioNum */
    for (int i = 1; i <= normal; i++)
        if (gd_scenario_star_mask(g, i) & (1 << (star - 1))) return i; /* getActivePowerStarId */
    return 1;
}
int gd_placed_scenario(const char *g, int sc) /* ScenarioSelectScene::trySetCurrentScenarioNo: the number it plays */
{
    return gd_scenario_hidden(g, sc) ? gd_placed_hidden_star_scenario(g, sc) : sc;
}

/* GameDataAllGalaxyStorage: every galaxy with stars (ScenarioDataIter) */
void gd_reset(void)
{
    memset(&gd, 0, sizeof gd);
    for (int i = 0; i < nscen && gd.ngal < MAX_GAL; i++)
        if (gd_power_star_num(scen[i].galaxy)) snprintf(gd.gal[gd.ngal++].name, 32, "%s", scen[i].galaxy);
    for (int i = 0; i < NVALUES; i++) gd.value[i] = gd_values[i].init;
    gd.left = 4; gd.left_supply = 4; /* GameDataPlayerStatus::initializeData */
    gd.ok = 1;
}

void gd_attach(const Scene *s)
{
    const u8 *g = s->gdat;
    story = NULL; info = NULL; scen = NULL; nstory = ninfo = nscen = 0;
    memset(&scen_h, 0, sizeof scen_h); memset(&info_h, 0, sizeof info_h);
    if (!g) return;
    nstory = (int)((const u32 *)g)[0]; ninfo = (int)((const u32 *)g)[1]; nscen = (int)((const u32 *)g)[2];
    story = (const GStory *)(g + 16);
    info = (const GInfo *)(story + nstory);
    scen = (const GScen *)(info + ninfo);
    h_build(&scen_h, scen, sizeof *scen, 0, nscen);
    h_build(&info_h, info, sizeof *info, 0, ninfo);
    if (!gd.ok) {
        gd_reset();
        /* ponytail: a dev build booted straight into a galaxy (main.c PACKS, no file select) plays the boot's fresh data;
         * every galaxy but the garden and the Gateway's first scenario comes after the Gateway's spin, so the spin's
         * story event is taken as passed there (the release boots FileSelect: no scenarios, nothing done) */
        extern const char *game_stage_name;
        char gal[32];
        snprintf(gal, sizeof gal, "%.*s", (int)strcspn(game_stage_name, "/"), game_stage_name);
        if (gd_scenario_num(gal) && strcmp(gal, "PeachCastleGardenGalaxy") && strcmp(game_stage_name, "HeavensDoorGalaxy/1"))
            gd_story_follow("スピン権利");
    }
#if defined(NEWFILE_TEST) && defined(NEWFILE_SEED) /* file 1 with progress (the Gateway's grand star, the castle risen),
    * still loaded as after a quit to the title */
    static int seeded;
    void menu_save_request(void);
    if (!seeded++ && nscen) {
        gd_file_create(0, 1); gd_file_load(0);
        gd_set_star("HeavensDoorGalaxy", 1); gd_story_follow("スピン権利"); gd_add_stocked_star_pieces(123);
        gd_file_save();
        menu_save_request(); /* (on the card for the next boot) */
        printf("newfile test: file 1 seeded, %d stars\n", gd_star_num());
    }
#endif
}

int gd_has_star(const char *g, int star) { int i = find_gal(g); return i >= 0 && star >= 1 && star <= 8 && (gd.gal[i].owned >> (star - 1) & 1); }
void gd_set_star(const char *g, int star) { int i = find_gal(g); if (i >= 0 && star >= 1 && star <= 8) gd.gal[i].owned |= (u8)(1 << (star - 1)); }
int gd_star_num_galaxy(const char *g)
{
    int i = find_gal(g), n = 0, k = gd_power_star_num(g);
    for (int s = 1; i >= 0 && s <= k; s++) n += gd.gal[i].owned >> (s - 1) & 1;
    return n;
}
int gd_star_num(void)
{
    int n = 0;
    for (int i = 0; i < gd.ngal; i++) n += gd_star_num_galaxy(gd.gal[i].name);
    return n;
}
int gd_visited(const char *g, int sc) { int i = find_gal(g); return i < 0 || (sc >= 1 && sc <= 8 && (gd.gal[i].visited >> (sc - 1) & 1)); }
int gd_visited_any(const char *g) { int i = find_gal(g); return i < 0 || gd.gal[i].visited != 0; }
int gd_stars_to_open(const char *g) { const GInfo *gi = find_info(g); return gi ? gi->open_stars : 0; }
void gd_set_visited(const char *g, int sc) { int i = find_gal(g); if (i >= 0 && sc >= 1 && sc <= 8) gd.gal[i].visited |= (u8)(1 << (sc - 1)); }
int gd_max_coins(const char *g, int sc) { int i = find_gal(g); return i >= 0 && sc >= 1 && sc <= 8 ? gd.gal[i].max_coin[sc - 1] : 0; }
void gd_update_max_coins(const char *g, int sc, int coins)
{
    int i = find_gal(g);
    if (i >= 0 && sc >= 1 && sc <= 8 && coins > gd.gal[i].max_coin[sc - 1]) gd.gal[i].max_coin[sc - 1] = (u16)(coins > 999 ? 999 : coins);
}

int gd_story_passed(const char *event)
{
    for (int i = 0; i < nstory; i++)
        if (!strcmp(story[i].name, event)) return story[i].progress <= gd.story;
    return 0 <= gd.story; /* not in the table: progress 0 */
}
void gd_story_follow(const char *event)
{
    if (gd_story_passed(event)) return; /* GameDataFunction::followStoryEventByName: never back */
    for (int i = 0; i < nstory; i++)
        if (!strcmp(story[i].name, event)) { gd.story = (u8)story[i].progress; return; }
}

static int find_value(const char *name)
{
    for (int i = 0; i < NVALUES; i++)
        if (!strcmp(gd_values[i].name, name)) return i;
    return -1;
}
int gd_value(const char *name) { int i = find_value(name); return i < 0 ? 0 : gd.value[i]; }
void gd_test_flag_on(const char *name) { int i = find_flag(name); if (i >= 0) gd.flag[i >> 3] |= (u8)(1 << (i & 7)); }
int gd_book_can_read(void) /* getPictureBookChapterCanRead: cPictureBookChapterSuffix "ABCDEFGHI" */
{
    int n = 0;
    for (const char *c = "ABCDEFGHI"; *c; c++) {
        char f[16];
        snprintf(f, sizeof f, "PictureBook%c", *c);
        if (!gd_flag_is_on(f)) break;
        n++;
    }
    return n;
}
void gd_set_value(const char *name, int v) { int i = find_value(name); if (i >= 0) gd.value[i] = (u16)v; }

/* GameEventFlagTable::getGalaxyDependedFlags: the galaxy's OpenCondition0..2 */
static int galaxy_open_by_flags(const char *g)
{
    const GInfo *gi = find_info(g);
    for (int c = 0; gi && c < 3; c++)
        if (gi->cond[c][0] && !gd_flag_is_on(gi->cond[c])) return 0;
    return 1;
}
static int open_stars(const char *g) { const GInfo *gi = find_info(g); return gi ? gi->open_stars : 0; }

int gd_flag_known(const char *name) { return find_flag(name) >= 0; }
const char *gd_flag_galaxy(const char *name) { int i = find_flag(name); return i >= 0 ? gd_flags[i].s1 : NULL; } /* GameEventFlagAccessor::getGalaxyName */
int gd_galaxy_count(void) { return ninfo; }
void gd_galaxy_at(int i, const char **name, const char **map_pane) /* cGalaxyInfoTable's row i: name, MapPaneName */
{
    *name = i >= 0 && i < ninfo ? info[i].name : "";
    *map_pane = i >= 0 && i < ninfo ? info[i].pane : "";
}
int gd_flag_can_on(const char *name) /* GameEventFlagChecker::canOn */
{
    int i = find_flag(name);
    if (i < 0) return 0;
    const GdFlag *f = &gd_flags[i];
    switch (f->type) {
    case GT_NONE: return 1;
    case GT_STARNUM: return gd_star_num() >= f->c1;
    case GT_GALAXYOPENSTAR: return open_stars(f->s1) <= gd_star_num();
    case GT_SPECIALSTAR: return gd_has_star(f->s1, f->c1);
    case GT_EVENTFLAG: return (!f->s1 || gd_flag_is_on(f->s1)) && (!f->s2 || gd_flag_is_on(f->s2));
    case GT_STORYEVENT: return gd_story_passed(f->s1);
    case GT_GALAXY: return gd_star_num() >= open_stars(name) && galaxy_open_by_flags(name); /* isOnGalaxy */
    case GT_COMET: return gd_flag_is_on(f->s2) && gd_has_star(f->s1, f->c1);              /* isOnComet */
    case GT_STORYEVENTSYNC: return gd_flag_is_on(f->s1);
    case GT_STARPIECE: return f->c1 + 8 < 16 && gd.alms[f->c1 + 8] >= f->c2;
    case GT_EVENTVALUEISZERO: return gd_flag_is_on(f->s2) && gd_value(f->s1) == 0;
    case GT_COMPLETEMARIOANDLUIGI: return gd.complete_ml;
    }
    return 0;
}

int gd_flag_is_on(const char *name) /* GameEventFlagChecker::isOn: the computed ones (save flag 1) asked, the rest stored */
{
    int i = find_flag(name);
    if (i < 0) return 0;
    if (gd_flags[i].save & 1) return gd_flag_can_on(name);
    switch (gd_flags[i].type) {
    case GT_COMET: case GT_STARPIECE: case GT_COMPLETEMARIOANDLUIGI: case GT_STORYEVENTSYNC: return 0;
    }
    return gd.flag[i >> 3] >> (i & 7) & 1;
}

/* GameDataFunction::getSceneStartGameDataHolder: the game data as the scene started (gd_scene_start), for the
 * isOnJust / canOnJust checks of the story (a flag that went on in this scene) */
static typeof(gd) gd_start;
void gd_scene_start(void) { gd_start = gd; }
static int at_start(int (*f)(const char *), const char *name)
{
    typeof(gd) cur = gd;
    gd = gd_start;
    int r = f(name);
    gd = cur;
    return r;
}
int gd_flag_is_on_just(const char *name) { return gd_flag_is_on(name) && !at_start(gd_flag_is_on, name); }    /* isOnJustGameEventFlag */
int gd_flag_can_on_just(const char *name) { return gd_flag_can_on(name) && !at_start(gd_flag_can_on, name); } /* canOnJustGameEventFlag */
static int green_num(const char *unused) /* GameDataFunction::calcGreenStarNum: SpecialStarGreen1..3 */
{
    (void)unused;
    return gd_flag_is_on("SpecialStarGreen1") + gd_flag_is_on("SpecialStarGreen2") + gd_flag_is_on("SpecialStarGreen3");
}
int gd_green_num(void) { return green_num(""); } /* calcCurrentGreenStarNum */
int gd_green_first_just(void) { return at_start(green_num, "") == 0 && green_num("") == 1; } /* isJustGetGreenStarFirst */
static int star_num_s(const char *unused) { (void)unused; return gd_star_num(); }
int gd_cdn_plate_left(void) /* MR::getPowerStarLeftToDisplayCountDownPlate */
{
    int max = 0;
    for (int i = 0; i < nscen; i++) max += gd_power_star_num(scen[i].galaxy); /* getPowerStarNumMax */
    int target = gd_flag_is_on("ViewNormalEnding") ? max - 1 : gd_stars_to_open("KoopaBattleVs3Galaxy");
    int left = target - gd_star_num();
    left = left < 0 ? 0 : left > target ? target : left;
    if ((gd_star_num() == target && at_start(star_num_s, "") != target) || (gd_flag_is_on_just("SpecialStarGrand5") && left == 0))
        left++; /* isEqualJustPowerStarNum, isOnJustGameEventFlag(SpecialStarGrand5) */
    return left;
}
int gd_galaxy_appear_just(const char *g) { return gd_galaxy_appear(g) && !at_start(gd_galaxy_appear, g); } /* isOnJustAppearGalaxy */
static int tico_galaxy_num(const char *unused) /* GameDataFunction::calcTicoGalaxyNum */
{
    const char *g;
    int n = 0, given, max;
    (void)unused;
    for (int i = 0; gd_tico_galaxy(i, &g, &given, &max); i++) n += gd_galaxy_appear(g);
    return n;
}
static int galaxy_num_can_open(const char *unused) /* GameDataHolder::getGalaxyNumCanOpen */
{
    int n = 0;
    (void)unused;
    for (int i = 0; i < nscen; i++) n += gd_flag_can_on(scen[i].galaxy) && !gd_flag_is_on(scen[i].galaxy);
    return n;
}
int gd_just_tico_galaxy(void) { return at_start(tico_galaxy_num, "") < tico_galaxy_num(""); } /* isJustAppearTicoGalaxy */
int gd_just_complete_galaxy(const char *g) /* isJustCompleteGalaxy (checkIfComplete: getPowerStarNumOwned == getPowerStarNum) */
{
    int n = gd_power_star_num(g);
    return at_start(gd_star_num_galaxy, g) != n && gd_star_num_galaxy(g) == n;
}
static int book_can_read(const char *unused) { (void)unused; return gd_book_can_read(); }
int gd_just_book(void) /* 0 none, 1 isAddPictureBook, 2 isJustOpenLibraryRoom too */
{
    int prev = at_start(book_can_read, ""), after = gd_book_can_read();
    return prev < after ? (prev == 0 ? 2 : 1) : 0;
}
int gd_just_open_galaxy(void) /* StageResultSequenceChecker::isJustOpenGalaxyWithoutChallengeGalaxy */
{
    int prev = at_start(galaxy_num_can_open, ""), after = galaxy_num_can_open(""), green = 0;
    if (prev >= after) return 0;
    if (!gd_flag_is_on_just("SpecialStarGreenAll")) return 1;
    for (int i = 0; i < NFLAGS; i++) /* GameEventFlagTable::calcGreenPowerStarNum */
        green += gd_flags[i].type == GT_SPECIALSTAR && strstr(gd_flags[i].name, "SpecialStarGreen");
    return prev < after - green;
}

/* GameEventFlagTable::getExclamationGalaxyNameFromIndex / getStarPieceNumGivingToTicoGalaxy / ...Max: the i-th
 * StarPiece flag's galaxy (a hungry Luma's), the star pieces given to it (StarPieceAlmsStorage i + 8) and its need */
int gd_tico_galaxy(int i, const char **g, int *given, int *max)
{
    for (int k = 0; k < NFLAGS; k++) {
        const GdFlag *f = &gd_flags[k];
        if (f->type != GT_STARPIECE || f->c1 != i) continue;
        *g = f->s1; *given = i + 8 < 16 ? gd.alms[i + 8] : 0; *max = f->c2;
        return 1;
    }
    return 0;
}

int gd_flag_depends(const char *name, const char *other) /* GameEventFlagTable::isExist && isDependedAnother (event flags) */
{
    int i = find_flag(name);
    if (i < 0 || gd_flags[i].type != GT_EVENTFLAG) return 0;
    return (gd_flags[i].s1 && !strcmp(gd_flags[i].s1, other)) || (gd_flags[i].s2 && !strcmp(gd_flags[i].s2, other));
}
int gd_flag_try_on(const char *name) /* GameEventFlagChecker::tryOn */
{
    if (!gd_flag_can_on(name)) return 0;
    int i = find_flag(name);
    if (gd_flags[i].save & 1) return 0;
    switch (gd_flags[i].type) {
    case GT_SPECIALSTAR: case GT_STORYEVENT: case GT_COMET: case GT_STARPIECE: case GT_COMPLETEMARIOANDLUIGI:
    case GT_STORYEVENTSYNC: return 0;
    }
    gd.flag[i >> 3] |= (u8)(1 << (i & 7));
    return 1;
}

int gd_grand_galaxy_no(const char *g) { const GInfo *gi = find_info(g); return gi ? gi->grand : 0; }
int gd_is_special_star(const char *g, int star, const char *kind) /* GameDataConst::isPowerStarSpecial */
{
    for (int i = 0; i < NFLAGS; i++)
        if (gd_flags[i].type == GT_SPECIALSTAR && gd_flags[i].c1 == star && gd_flags[i].s1 && !strcmp(gd_flags[i].s1, g) &&
            strstr(gd_flags[i].name, kind))
            return 1;
    return 0;
}
int gd_is_grand_star(const char *g, int star) { return gd_is_special_star(g, star, "SpecialStarGrand"); }
int gd_question_galaxy(const char *g) /* GameDataConst::isQuestionGalaxy: an Appear<galaxy> flag of type GalaxyOpenStar */
{
    char n[64];
    snprintf(n, sizeof n, "Appear%s", g);
    int i = find_flag(n);
    return i >= 0 && gd_flags[i].type == GT_GALAXYOPENSTAR;
}
int gd_galaxy_open(const char *g) { return !gd_power_star_num(g) || gd_flag_is_on(g); }
int gd_galaxy_appear(const char *g)
{
    char n[64];
    snprintf(n, sizeof n, "Appear%s", g);
    return find_flag(n) < 0 || gd_flag_is_on(n);
}

int gd_player_left(void) { return gd.left > 99 ? 99 : gd.left; }
void gd_add_player_left(int n) { int v = gd.left + n; gd.left = (u16)(v < 0 ? 0 : v > 99 ? 99 : v); }
int gd_stocked_star_pieces(void) { return (int)gd.pieces; }
void gd_add_stocked_star_pieces(int n) /* GameDataFunction::addStockedStarPiece: 9999 turns StarPieceCounterStop on */
{
    int v = (int)gd.pieces + n;
    gd.pieces = (u32)(v < 0 ? 0 : v > 9999 ? 9999 : v);
    if (gd.pieces == 9999 && !gd_flag_is_on("StarPieceCounterStop")) gd_flag_try_on("StarPieceCounterStop");
}
/* StarPieceAlmsStorage::getValue / addValue (clamped to 0 .. sMaxValueArray) */
int gd_alms(int i) { return i >= 0 && i < 16 ? gd.alms[i] : 0; }
void gd_alms_add(int i, int n)
{
    static const int max[16] = {32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767, 400, 400, 600, 1200, 1600, 1000, 800, 32767};
    if (i < 0 || i >= 16) return;
    int v = gd.alms[i] + n;
    gd.alms[i] = (u16)(v < 0 ? 0 : v > max[i] ? max[i] : v);
}

/* the file: "SMGD", a version, the struct (ponytail: not GameDataHolder's BinaryDataChunkHolder chunks) */

/* GalaxyCometScheduler.cpp: each grand galaxy's timetable of comets (0 normal, 1 the 100-coin one); a table's comet
 * lands on its galaxy until a stage clear moves it on (forceToNextState: land -> hide -> the next one that can
 * appear lands). Its state in the game data (updateGalaxyCometStatus) */
typedef struct { const char *g; u8 cat; } CometPaper;
#define N 0
#define P 1
static const CometPaper ct1[] = {{"EggStarGalaxy", N}, {"HoneyBeeKingdomGalaxy", N}, {"HoneyBeeKingdomGalaxy", P}, {"EggStarGalaxy", P},
    {"EggStarGalaxy", N}, {"HoneyBeeKingdomGalaxy", N}, {"EggStarGalaxy", P}, {"HoneyBeeKingdomGalaxy", P}, {"EggStarGalaxy", N},
    {"HoneyBeeKingdomGalaxy", P}, {"EggStarGalaxy", P}, {"HoneyBeeKingdomGalaxy", N}, {"HoneyBeeKingdomGalaxy", N}, {"EggStarGalaxy", N},
    {"HoneyBeeKingdomGalaxy", P}, {"EggStarGalaxy", P}, {NULL, 0}};
static const CometPaper ct2[] = {{"StarDustGalaxy", N}, {"StarDustGalaxy", P}, {"BattleShipGalaxy", N}, {"BattleShipGalaxy", P},
    {"StarDustGalaxy", P}, {"BattleShipGalaxy", N}, {"StarDustGalaxy", N}, {"BattleShipGalaxy", P}, {"StarDustGalaxy", N},
    {"StarDustGalaxy", P}, {"BattleShipGalaxy", N}, {"BattleShipGalaxy", P}, {"StarDustGalaxy", N}, {"BattleShipGalaxy", N},
    {"StarDustGalaxy", P}, {"BattleShipGalaxy", P}, {NULL, 0}};
static const CometPaper ct3[] = {{"PhantomGalaxy", N}, {"HeavenlyBeachGalaxy", N}, {"PhantomGalaxy", P}, {"HeavenlyBeachGalaxy", P},
    {"HeavenlyBeachGalaxy", N}, {"PhantomGalaxy", P}, {"HeavenlyBeachGalaxy", P}, {"PhantomGalaxy", N}, {"HeavenlyBeachGalaxy", P},
    {"PhantomGalaxy", N}, {"HeavenlyBeachGalaxy", N}, {"PhantomGalaxy", P}, {"PhantomGalaxy", N}, {"HeavenlyBeachGalaxy", P},
    {"PhantomGalaxy", P}, {"HeavenlyBeachGalaxy", N}, {NULL, 0}};
static const CometPaper ct4[] = {{"SandClockGalaxy", N}, {"CosmosGardenGalaxy", N}, {"IceVolcanoGalaxy", N}, {"CosmosGardenGalaxy", P},
    {"SandClockGalaxy", N}, {"CosmosGardenGalaxy", N}, {"SandClockGalaxy", P}, {"CosmosGardenGalaxy", P}, {"SandClockGalaxy", N},
    {"IceVolcanoGalaxy", P}, {"SandClockGalaxy", P}, {"CosmosGardenGalaxy", N}, {"IceVolcanoGalaxy", N}, {"CosmosGardenGalaxy", P},
    {"IceVolcanoGalaxy", P}, {"SandClockGalaxy", N}, {"IceVolcanoGalaxy", N}, {"CosmosGardenGalaxy", P}, {"SandClockGalaxy", P},
    {"IceVolcanoGalaxy", P}, {"CosmosGardenGalaxy", N}, {"IceVolcanoGalaxy", N}, {"SandClockGalaxy", P}, {"IceVolcanoGalaxy", P}, {NULL, 0}};
static const CometPaper ct5[] = {{"OceanRingGalaxy", P}, {"ReverseKingdomGalaxy", N}, {"OceanRingGalaxy", N}, {"ReverseKingdomGalaxy", P},
    {"FactoryGalaxy", N}, {"OceanRingGalaxy", P}, {"FactoryGalaxy", N}, {"ReverseKingdomGalaxy", N}, {"FactoryGalaxy", P},
    {"OceanRingGalaxy", N}, {"ReverseKingdomGalaxy", N}, {"FactoryGalaxy", P}, {"OceanRingGalaxy", N}, {"ReverseKingdomGalaxy", P},
    {"FactoryGalaxy", N}, {"ReverseKingdomGalaxy", N}, {"FactoryGalaxy", P}, {"OceanRingGalaxy", P}, {"FactoryGalaxy", N},
    {"ReverseKingdomGalaxy", P}, {"OceanRingGalaxy", N}, {"FactoryGalaxy", P}, {"OceanRingGalaxy", P}, {"ReverseKingdomGalaxy", P}, {NULL, 0}};
static const CometPaper ct6[] = {{"CannonFleetGalaxy", P}, {"OceanPhantomCaveGalaxy", P}, {"CannonFleetGalaxy", N}, {"HellProminenceGalaxy", N},
    {"CannonFleetGalaxy", P}, {"HellProminenceGalaxy", P}, {"OceanPhantomCaveGalaxy", N}, {"CannonFleetGalaxy", P},
    {"OceanPhantomCaveGalaxy", P}, {"CannonFleetGalaxy", P}, {"HellProminenceGalaxy", N}, {"OceanPhantomCaveGalaxy", P},
    {"CannonFleetGalaxy", N}, {"HellProminenceGalaxy", P}, {"OceanPhantomCaveGalaxy", N}, {"HellProminenceGalaxy", N},
    {"CannonFleetGalaxy", N}, {"OceanPhantomCaveGalaxy", N}, {"HellProminenceGalaxy", P}, {"CannonFleetGalaxy", N},
    {"HellProminenceGalaxy", N}, {"OceanPhantomCaveGalaxy", P}, {"HellProminenceGalaxy", P}, {"OceanPhantomCaveGalaxy", N}, {NULL, 0}};
#undef N
#undef P
static const CometPaper *const comet_tables[6] = {ct1, ct2, ct3, ct4, ct5, ct6};

static int comet_can(const CometPaper *p) /* canAppearNormalComet / canAppearCoin100Comet */
{
    char f[64];
    snprintf(f, sizeof f, "%s%s", p->cat ? "Coin100Comet" : "NormalComet", p->g);
    return gd_flag_is_on(f) && !gd_has_star(p->g, p->cat ? 5 : 4);
}
static int comet_find(int t, int start, int *pos) /* findSuitableTimePaperPos */
{
    const CometPaper *tp = comet_tables[t];
    int len = 0, p = start;
    while (tp[len].g) len++;
    for (int i = 0; i < len; i++) {
        if (!tp[++p].g) p = 0;
        if (comet_can(&tp[p])) { *pos = p; return 1; }
    }
    *pos = p;
    return 0;
}
void gd_comet_sync(void) /* syncWithFlags: checkIsReady; "EventCometStarter" just on: the first contact */
{
    for (int t = 0; t < 6; t++) {
        int pos, ready = comet_find(t, -1, &pos);
        if (ready != gd.comet_ready[t]) { gd.comet_ready[t] = (u8)ready; if (ready) gd.comet_pos[t] = (u8)pos; }
    }
    if (gd_flag_is_on("EventCometStarter") && !gd.comet_started) { /* setScheduleFirstContact */
        gd.comet_started = 1;
        for (int t = 0; t < 6; t++) { gd.comet_pos[t] = 0; gd.comet_land[t] = t == 0; }
    }
}
void gd_comet_next(void) /* forceToNextState: each table land <-> hide; hidden: the next comet that can appear */
{
    for (int t = 0; t < 6; t++) {
        if (!gd.comet_ready[t]) continue;
        gd.comet_land[t] = !gd.comet_land[t];
        if (!gd.comet_land[t]) { int pos; gd.comet_ready[t] = (u8)comet_find(t, gd.comet_pos[t], &pos); gd.comet_pos[t] = (u8)pos; }
    }
}
int gd_comet_star(const char *g) /* isCometLand: its comet's star (getEncounterCometPowerStarId: 4 normal, 5 coins); 0 none */
{
    for (int t = 0; t < 6; t++) {
        const CometPaper *p = &comet_tables[t][gd.comet_pos[t]];
        if (gd.comet_ready[t] && gd.comet_land[t] && !strcmp(p->g, g)) return p->cat ? 5 : 4;
    }
    return 0;
}

/* GameDataConst::isPowerStarSpecial: a SpecialStar flag named <prefix>... gives the galaxy's star */
static int star_special(const char *g, int star, const char *prefix)
{
    for (int i = 0; i < NFLAGS; i++)
        if (gd_flags[i].type == GT_SPECIALSTAR && gd_flags[i].c1 == star && gd_flags[i].s1 && !strcmp(gd_flags[i].s1, g) &&
            !strncmp(gd_flags[i].name, prefix, strlen(prefix)))
            return 1;
    return 0;
}
int gd_star_luigi_has(const char *g, int star) { return star_special(g, star, "SpecialStarFindingLuigi"); } /* isPowerStarLuigiHas */
int gd_galaxy_luigi_arrested(const char *g, int star) /* GameDataConst::isGalaxyLuigiArrested (-1: any star) */
{
    int i = find_flag("SpecialStarLuigiRescued");
    return i >= 0 && !strcmp(gd_flags[i].s1, g) && (star == -1 || star == gd_flags[i].c1);
}

/* FindingLuigiEventScheduler.cpp: LuigiEventState (a game event value): STATE_NULL, RESCUED, DISAPPEAR, HIDING, END, or
 * 0..5 a count down of stars before he gets lost from the Observatory again; the galaxy and star he hides in, the first
 * SpecialStarFindingLuigi1..3 not got. ponytail: no LuigiMailDirector (the Wii message board's mails: lost / found) */
enum { LS_NULL = 0xFF00, LS_RESCUED, LS_DISAPPEAR, LS_HIDING, LS_END };
static const char *luigi_lost_stage; /* mLuigiLostStageName, mLuigiLostStarID */
static int luigi_lost_star = -1;
static unsigned luigi_state(void) { return (unsigned)gd_value("LuigiEventState") & 0xFFFF; }
static void luigi_set(unsigned v) { gd_set_value("LuigiEventState", (int)v); }
void gd_luigi_hiding_galaxy(const char **g, int *star) /* getHidingGalaxyNameAndStarId */
{
    char n[32];
    for (int k = 1; k <= 3; k++) {
        snprintf(n, sizeof n, "SpecialStarFindingLuigi%1d", k);
        if (!gd_flag_is_on(n)) { int i = find_flag(n); *g = i >= 0 ? gd_flags[i].s1 : NULL; *star = i >= 0 ? gd_flags[i].c1 : -1; return; }
    }
    *g = NULL; *star = -1;
}
static int luigi_star_index(void) /* calcPowerStarIndexLuigiHas */
{
    char n[32];
    if (!gd_flag_is_on("SpecialStarLuigiRescued")) return 0;
    for (int k = 1; k <= 3; k++) { snprintf(n, sizeof n, "SpecialStarFindingLuigi%1d", k); if (!gd_flag_is_on(n)) return k; }
    return 4;
}
static void luigi_return_astro(int state) /* setStateReturnAstroGalaxy: past 108 stars he gets lost at once */
{
    luigi_set(gd_star_num() > 108 ? LS_DISAPPEAR : (unsigned)state);
}
void gd_luigi_stage_result(const char *stage, int star, int has_yet) /* updateOnStageResult (has_yet: hasPowerStarYetAtResultSequence) */
{
    if (luigi_state() == LS_NULL && gd_flag_is_on("SpecialStarLuigiRescued")) { luigi_set(LS_RESCUED); return; }
    if (luigi_state() == LS_RESCUED && !has_yet && (gd_star_num() > 108 || gd_flag_is_on("LuigiTalkAfterRescued"))) {
        luigi_set(LS_DISAPPEAR);
        return;
    }
    if (luigi_state() == LS_HIDING && luigi_lost_stage && stage && !strcmp(luigi_lost_stage, stage) && luigi_lost_star == star) {
        if (luigi_star_index() == 4) luigi_set(LS_END);
        else luigi_return_astro(5);
        return;
    }
    if (luigi_state() <= 5) { /* isState(0): counting down */
        unsigned n = luigi_state();
        if (n != 0 && --n == 0) luigi_set(LS_DISAPPEAR);
        else luigi_return_astro((int)n);
    }
}
void gd_luigi_set_hiding(void) { luigi_set(LS_HIDING); gd_luigi_hiding_galaxy(&luigi_lost_stage, &luigi_lost_star); } /* setStateHiding */
/* EventUtil's player left supplies (KinopioAstro's Peach letter and its 1-ups): mPlayerLeftSupply 10 or more, the
 * MissPointForLetter value at 20 (a miss 1, a game over 3), GameSequenceProgress's LuigiLeftSupplier (a Luigi file,
 * synced at move type 6) */
static u8 luigi_supply;
int gd_luigi_left_supply(void) { return luigi_supply; }
int gd_any_left_supply(void) /* isAnyPlayerLeftSupply */
{
    return gd.left_supply >= 10 || gd_value("MissPointForLetter") >= 20 || luigi_supply;
}
void gd_off_all_left_supply(void) /* offAllPlayerLeftSupply */
{
    if (gd.left_supply >= 10) gd.left_supply = 0;
    if (gd_value("MissPointForLetter") >= 20) gd_set_value("MissPointForLetter", 0);
    luigi_supply = 0;
}
void gd_add_miss_point(int n) /* GameDataHolder::addMissPoint: clamped to 0..20 */
{
    int v = gd_value("MissPointForLetter") + n;
    gd_set_value("MissPointForLetter", v < 0 ? 0 : v > 20 ? 20 : v);
}
void gd_luigi_update(int move_type) /* update(GalaxyMoveArgument): 6 syncWithGameEventFlag, 7 (the title) STATE_NULL */
{
    if (move_type == 6) luigi_supply = (u8)gd_player_luigi(); /* LuigiLeftSupplier::syncWithFlags */
    if (move_type == 6 && luigi_state() == LS_HIDING) gd_luigi_set_hiding();
    if (move_type == 7) luigi_set(LS_NULL);
}
int gd_luigi_disappear(void) { return luigi_state() == LS_DISAPPEAR; }                        /* isLuigiDisappearFromAstroGalaxy */
int gd_luigi_hiding_any(void) { return luigi_state() == LS_HIDING; }                          /* isLuigiHidingAnyGalaxy */
int gd_luigi_active(void) { return luigi_state() != LS_NULL && luigi_state() != LS_RESCUED; } /* isActiveLuigiHideAndSeekEvent */
int gd_luigi_end(void) { return luigi_state() == LS_END; }                                    /* isEndLuigiHideAndSeekEvent */

/* EventUtil.cpp's Luigi checks for the current stage and its selected scenario (-1 none) */
int gd_luigi_hiding(const char *stage, int scen) /* MR::isOnLuigiHiding */
{
    return (scen != -1 && gd_star_luigi_has(stage, scen)) || gd_luigi_hiding_any();
}
int gd_luigi_hiding_current(const char *stage, int scen) /* MR::isOnLuigiHidingCurrentStage */
{
    if (!gd_luigi_hiding(stage, scen)) return 0;
    if (scen != -1 && gd_star_luigi_has(stage, scen)) return 1;
    const char *g; int s;
    gd_luigi_hiding_galaxy(&g, &s);
    return g && !strcmp(g, stage);
}
int gd_luigi_gone_or_hiding(const char *stage, int scen) { return gd_luigi_disappear() || gd_luigi_hiding(stage, scen); } /* isLuigiDisappearFromAstroGalaxyOrHiding */
int gd_luigi_letter_at_messenger(const char *stage, int scen) { return gd_luigi_disappear() && !gd_luigi_hiding(stage, scen); } /* isLuigiLetterArrivalAtMessenger */
/* TalkDirector::initBranchResult's result i (EventUtil.cpp), what TalkFunction::getBranchAstroGalaxyResult reads;
 * 12 (isLuigiDisappearFromAstroGalaxy), 13 (isOnLuigiHiding) and 18 (isAnyPlayerLeftSupply) it asks live instead */
int gd_astro_result(int i)
{
    static const char *const flag[28] = {
        "EventKinopioExplorerRescued", "EventKinopioExplorerOrganize", "SpecialStarGrand2", "EventCometStarter",
        "SpecialStarGrand3", "SpecialStarLuigiRescued", "SpecialStarGrand4", "SpecialStarGrand5", "SpecialStarGrand6",
        [17] = "SpecialStarRed1", [20] = "ViewNormalEnding", "SpecialStarGrand2", "EventCometStarter",
        "SpecialStarGrand3", "SpecialStarGrand5", "SpecialStarGrand4", "SpecialStarGrand6", "ViewNormalEnding"};
    switch (i) {
    case 9: return gd_flag_can_on("KoopaBattleVs3Galaxy"); /* isKinopioExplorerTalkGoFinalBattle */
    case 10: return gd_luigi_end();                         /* isEndLuigiHideAndSeekEvent */
    case 14: case 15: case 16: return green_num("") == i - 13; /* calcCurrentGreenStarNum == 1, 2, 3 */
    case 19: return gd_luigi_active();                      /* isActiveLuigiHideAndSeekEvent */
    }
    return i >= 0 && i < 28 && flag[i] && gd_flag_is_on(flag[i]); /* 11 isKinopioExplorerCompleteTrickComet: false */
}
/* EventUtil.cpp: the MessageAlreadyRead value's bits (a message's _B) */
void gd_message_read_on(int bit) { gd_set_value("MessageAlreadyRead", gd_value("MessageAlreadyRead") | 1 << bit); } /* onMessageAlreadyRead */
int gd_message_read(int bit) { return (gd_value("MessageAlreadyRead") & 1 << bit) != 0; }                         /* isOnMessageAlreadyRead */

int gd_luigi_hiding_galaxy_scenario(const char *g, int scen) /* MR::isLuigiHidingGalaxyAndScenario */
{
    if (!gd_flag_is_on("SpecialStarLuigiRescued")) return 0;
    const char *hg; int s;
    gd_luigi_hiding_galaxy(&hg, &s);
    return gd_luigi_hiding_any() && hg && !strcmp(hg, g) && s == scen;
}
const char *gd_luigi_letter_galaxy(const char *stage, int scen) /* MR::getLuigiLetterGalaxyName (the pause menu's letter) */
{
    if (scen != -1 && gd_star_luigi_has(stage, scen)) return stage;
    if (gd_luigi_disappear() || gd_luigi_hiding_any()) { const char *g; int s; gd_luigi_hiding_galaxy(&g, &s); return g; }
    return NULL;
}
const char *gd_luigi_letter_galaxy_npc(const char *stage, int scen) /* MR::getLuigiLetterGalaxyNameForNPC */
{
    if (gd_luigi_disappear() || gd_luigi_hiding(stage, scen)) { const char *g; int s; gd_luigi_hiding_galaxy(&g, &s); return g; }
    return NULL;
}

/* SaveDataHandleSequence's image of the save (config%d + mario%d + luigi%d per UserFile 1..6): each file its Mario and
 * its Luigi game data (serialized gd), created or not, its icon (FileSelectIconID: 1 Mario .. 5 Peach), the player
 * last loaded (ConfigDataMisc isLastLoadedMario: UserFile mIsPlayerMario) and a modification count for its date.
 * ponytail: no sysconf; the memory card writes this image (gd_image) */
#define GD_FILES 6
static struct { u8 created, icon, luigi, pad; u32 modified; u8 data[2][8 + sizeof gd]; } files[GD_FILES]; /* data[1]: luigi%d */
static int cur_file = -1, cur_luigi;
static u32 modify_count;

int gd_file_created(int i) { return i >= 0 && i < GD_FILES && files[i].created; }
int gd_file_icon(int i) { return gd_file_created(i) ? files[i].icon : 0; }
u32 gd_file_modified(int i) { return gd_file_created(i) ? files[i].modified : 0; }
static void file_store(int i) { gd_serialize(files[i].data[cur_luigi], sizeof files[i].data[0]); files[i].modified = ++modify_count; }
static void file_reset_current(int i) /* restoreUserFile(mCurrentUserFile, i, true), resetAllData: file i is the current one, fresh */
{
    gd_reset();
    cur_file = i;
    cur_luigi = 0;
}
void gd_file_create(int i, int icon) /* startCreateUserFile: the current file fresh, setCreated, updateLastModified (both players' data) */
{
    if (i < 0 || i >= GD_FILES) return;
    file_reset_current(i);
    files[i].created = 1; files[i].icon = (u8)icon; files[i].luigi = 0;
    gd_serialize(files[i].data[1], sizeof files[i].data[1]);
    gd_serialize(files[i].data[0], sizeof files[i].data[0]);
    files[i].modified = ++modify_count;
}
void gd_file_copy(int dst, int src) /* copyUserFileMemory: every entry of src into dst */
{
    if (dst < 0 || dst >= GD_FILES || !gd_file_created(src)) return;
    memcpy(&files[dst], &files[src], sizeof files[dst]);
    files[dst].modified = ++modify_count;
}
void gd_file_delete(int i) /* startDeleteUserFile: the current file fresh, its memory initialized */
{
    if (i < 0 || i >= GD_FILES) return;
    file_reset_current(i);
    memset(&files[i], 0, sizeof files[i]);
}
void gd_file_set_icon(int i, int icon) { if (gd_file_created(i)) { files[i].icon = (u8)icon; files[i].modified = ++modify_count; } }
int gd_file_load(int i) /* restoreUserFile(isLastLoadedMario) into the current data (startGameDataLoadSequence) */
{
    if (!gd_file_created(i) || !gd_deserialize(files[i].data[files[i].luigi], sizeof files[i].data[0])) return 0;
    cur_file = i;
    cur_luigi = files[i].luigi;
    gd_scene_start(); /* the after-loading move's storeSceneStartGameDataHolder: the just-on checks against this file,
                       * not the file select's scene start (the boot's empty data or the file played before) */
    printf("gamedata: file %d loaded (%s): %d stars, %d star pieces\n", i + 1, cur_luigi ? "Luigi" : "Mario", gd_star_num(), (int)gd.pieces);
    return 1;
}
void gd_file_save(void) { if (cur_file >= 0) file_store(cur_file); } /* the current game into its file (the player's data) */
int gd_file_current(void) { return cur_file; }
int gd_player_luigi(void) /* MR::isPlayerLuigi: !GameDataHolder::isDataMario */
{
#ifdef LUIGI_TEST
    return 1;
#endif
    return cur_file >= 0 && cur_luigi;
}
int gd_file_luigi(int i) { return gd_file_created(i) && files[i].luigi; } /* FileSelector::isUserFileLuigi */
void gd_file_set_luigi(int i, int luigi) { if (gd_file_created(i)) files[i].luigi = (u8)(luigi != 0); } /* setUserFileMario + setLastLoadedMario */
static int file_data_flag(int i, int luigi, const char *flag) /* a flag of the file's Mario / Luigi data */
{
    static char keep[sizeof gd];
    int on = 0;
    memcpy(keep, &gd, sizeof gd);
    if (gd_file_created(i) && gd_deserialize(files[i].data[luigi], sizeof files[i].data[0])) on = gd_flag_is_on(flag);
    memcpy(&gd, keep, sizeof gd);
    return on;
}
int gd_file_appear_luigi(int i) /* FileSelector::isUserFileAppearLuigi: Luigi's file, or Mario's that saw the complete ending */
{
    return gd_file_luigi(i) || file_data_flag(i, 0, "ViewCompleteEnding");
}
void gd_file_info(int i, int *stars, int *pieces, int *normal_end, int *complete_end) /* FileSelector::setFileInfo */
{
    static char keep[sizeof gd];
    memcpy(keep, &gd, sizeof gd);
    *stars = *pieces = *normal_end = *complete_end = 0;
    if (gd_file_created(i) && gd_deserialize(files[i].data[files[i].luigi], sizeof files[i].data[0])) {
        *stars = gd_star_num(); *pieces = (int)gd.pieces;
        *normal_end = gd_flag_is_on("ViewNormalEnding"); *complete_end = gd_flag_is_on("ViewCompleteEnding");
    }
    memcpy(&gd, keep, sizeof gd);
}
u8 *gd_image(int *size) { *size = (int)sizeof files; return (u8 *)files; } /* the whole save, for the memory card */
void gd_image_loaded(void) { for (int i = 0; i < GD_FILES; i++) if (files[i].modified > modify_count) modify_count = files[i].modified; }

int gd_serialize(u8 *buf, int size)
{
    int n = 8 + (int)sizeof gd;
    if (size < n) return 0;
    memcpy(buf, "SMGD", 4);
    buf[4] = 2; buf[5] = buf[6] = buf[7] = 0; /* 2: the comets kept */
    memcpy(buf + 8, &gd, sizeof gd);
    return n;
}
int gd_deserialize(const u8 *buf, int size)
{
    if (size < 8 + (int)sizeof gd || memcmp(buf, "SMGD", 4) || buf[4] != 2) return 0;
    memcpy(&gd, buf + 8, sizeof gd);
    gd.left = 4; /* GameDataPlayerStatus::deserialize: lives back to 4 */
    return 1;
}
