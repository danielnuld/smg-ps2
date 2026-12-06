#include "blob.h"
#include "sequence.h"
#include "mem.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

const u8 *blob_chunk(const u8 *blob, const char *tag, u32 *size)
{
    u32 n = *(const u32 *)(blob + 8);
    const u8 *p = blob + 16; /* format v3: 16-byte headers, payloads 16-byte aligned (tools/slice.py) */
    for (u32 i = 0; i < n; i++) {
        u32 sz = *(const u32 *)(p + 4);
        if (memcmp(p, tag, 4) == 0) {
            if (size)
                *size = sz;
            return p + 16;
        }
        p += 16 + sz;
    }
    return NULL;
}

static int valid(const u8 *blob) { return memcmp(blob, "SMGS", 4) == 0 && *(const u32 *)(blob + 4) == 5; }

int blob_load(Scene *s, const u8 *blob)
{
    if (!valid(blob))
        return -1;
    const u8 *t = blob_chunk(blob, "TYPE", NULL), *o = blob_chunk(blob, "OBJS", NULL), *st = blob_chunk(blob, "STRT", NULL);
    s->ntypes = *(const u32 *)t;
    s->types = (const char *)(t + 4);
    s->type_light = blob_chunk(blob, "TLGT", NULL);
    s->nobjs = *(const u32 *)o;
    s->objs = (const Row *)(o + 4);
    s->nstarts = *(const u32 *)st;
    s->starts = (const Row *)(st + 4);
    return blob_add(s, blob);
}

int blob_add(Scene *s, const u8 *blob)
{
    if (!valid(blob))
        return -1;
    if (!s->models) { /* fixed capacity: game.c keeps Model pointers */
        s->models = mem_alloc(MEM_RENDER, SCENE_MAX_MODELS * sizeof(Model));
        s->tex = mem_alloc(MEM_RENDER, SCENE_MAX_TEX * sizeof(TexRef));
    }
    const u8 *m = blob_chunk(blob, "MODL", NULL), *k = blob_chunk(blob, "KCL ", NULL);
    u32 first = s->nmodels, nm = m ? *(const u32 *)m : 0, tex0 = s->ntex;
    if (first + nm > SCENE_MAX_MODELS || s->nkcl >= SCENE_MAX_PACKS) {
        printf("blob: scene full (%u models)\n", first + nm);
        return -1;
    }
    s->nmodels += nm;
    scene_models_gen++; /* scene_model: its kept answers stale */
    const u8 *p = m ? m + 4 : NULL;
    for (u32 i = first; i < s->nmodels; i++) {
        Model *md = &s->models[i];
        memset(md, 0, sizeof *md);
        md->name = (const char *)p;
        md->radius = *(const float *)(p + 32);
        p += 36;
    }
    const u8 *vm = blob_chunk(blob, "VUMD", NULL);
    if (vm) { /* {u32 n, pad}, n x {char[32] name, u32 ngroups, f32 qscale, pad, groups {u32 nverts, u16 tex, pad,
               * pos[], col[], uv[]}}; texture indices are per pack, made scene-wide here */
        u32 nv = *(const u32 *)vm;
        const u8 *q = vm + 16;
        for (u32 i = first; i < first + nv && i < s->nmodels; i++) {
            Model *md = &s->models[i];
            if (!*(const u32 *)(q + 32) && *(const u32 *)(q + 40)) { /* an alias (tools/slice.py assets): an earlier entry's groups, shared */
                const Model *src = &s->models[first + *(const u32 *)(q + 40) - 1];
                md->vu_ngroups = src->vu_ngroups; md->lit = src->lit; md->qscale = src->qscale; md->vu = src->vu; md->vproj = src->vproj;
                q += 48;
                continue;
            }
            md->vu_ngroups = *(const u32 *)(q + 32);
            md->lit = 0;
            md->qscale = *(const float *)(q + 36);
            md->vu = mem_alloc(MEM_RENDER, md->vu_ngroups * sizeof(VuGroup));
            q += 48;
            int loff = 3; /* the lights every lit group leaves out (header byte 14 of a lit 1 group) */
            for (u32 g = 0; g < md->vu_ngroups; g++) {
                VuGroup *vg = &md->vu[g];
                vg->nverts = *(const u32 *)q;
                vg->tex = *(const u16 *)(q + 4);
                vg->nbatch = *(const u16 *)(q + 6);
                vg->blend = q[8];
                vg->zwrite = q[9];
                vg->alpha = q[10];
                vg->lit = q[11];
                vg->strip = q[12];
                vg->share = q[13];
                vg->cull = q[15];
                vg->nswap = 0; vg->swap_kind = 0;
                md->lit |= vg->lit == 1 ? 1 : vg->lit == 3 || vg->strip == 4 ? 2 : 0; /* rim: the camera (air_matrix) */
                const u8 h14 = q[14];
                if (vg->lit == 1) loff &= h14 & 3;
                vg->amb = vg->lit == 1 && h14 & 4 ? (const float *)(q + 16) : NULL;
                if (vg->amb) q += 16; /* the material's ambient after the header (tools/slice.py assets) */
                /* strip 4's camera rim, or a lit 1 group's after its ambient (VU1LitRim: tools/slice.py lit_rim_fit) */
                vg->rim = vg->strip == 4 || (vg->amb && h14 & 8) ? (const float *)(q + 16) : NULL;
                if (vg->rim && vg->lit == 1) md->lit |= 16; /* render.c light_matrix: the camera's column */
                if (vg->rim) q += 16; /* its 4 floats after the header (tools/slice.py assets) */
                vg->env = vg->lit == 2 ? (const float *)(q + 16) : NULL;
                if (vg->env) { /* its 12-float matrix after the header (tools/slice.py assets) */
                    q += 48;
                    vg->uvm = mem_alloc(MEM_RENDER, 64);
                    memset(vg->uvm, 0, 64);
                }
                vg->proj = vg->lit == 3 && (h14 & 3) ? (const float *)(q + 16) : NULL;
                vg->projm = NULL;
                vg->vproj = vg->proj && (h14 & 3) == 2;
                vg->nodither = h14 >> 4 & 1;
                md->vproj |= vg->vproj;
                if (vg->proj) { /* its texgen's 12 floats (tools/slice.py assets, PROJ_AIR) before the tables */
                    q += 48;
                    vg->projm = mem_alloc(MEM_RENDER, 64);
                }
                vg->air_src = vg->lit == 3 ? (const float *)(q + 16) : NULL;
                vg->air = NULL;
                if (vg->air_src) { /* its 64-float tables after the header (tools/slice.py air_table), the first live */
                    vg->air = mem_alloc(MEM_RENDER, 256);
                    memcpy(vg->air, vg->air_src, 256);
                    q += 256 * (1 + (u32)vg->air_src[62] + (u32)vg->air_src[63]);
                }
                vg->batch = (const u16 *)(q + 16);
                vg->data = q + 16 + ((4 * vg->nbatch + 15) & ~15u);
                q = vg->data;
                for (u32 b = 0; b < vg->nbatch; b++) {
                    u32 ne = vg->batch[2 * b], nu = vg->batch[2 * b + 1];
                    if (vg->share) { /* uv or normal only: the rest is its base group's */
                        q += (4 * ne + 15) & ~15u;
                        continue;
                    }
                    if (vg->strip) { /* 1 static: pos, uv, colour; 2 skinned lit: pos, uv, normal, colour; 3 env:
                                      * pos, normal, colour */
                        q += ((8 * ne + 15) & ~15u) + (vg->tex != NO_TEX && vg->strip != 3 ? (4 * ne + 15) & ~15u : 0) +
                             (vg->strip >= 2 ? (4 * ne + 15) & ~15u : 0) + ((4 * ne + 15) & ~15u);
                        continue;
                    }
                    q += ((8 * nu + 15) & ~15u) + (vg->tex != NO_TEX ? (4 * nu + 15) & ~15u : 0) +
                         (vg->lit ? (4 * nu + 15) & ~15u : 0) + ((4 * ne + 15) & ~15u);
                }
                if (vg->tex != NO_TEX)
                    vg->tex += tex0;
            }
            if (md->lit & 1)
                md->lit |= loff << 2; /* bits 2, 3: GX_LIGHT0 / 1 out of the light mask (render.c light_matrix) */
        }
    }
    const u8 *bt = blob_chunk(blob, "BTK ", NULL);
    if (bt) { /* {u32 n}, n x {char[32] model, u32 size, u16 group, ...} (tools/slice.py btk_entry) */
        const u8 *q = bt + 4;
        for (u32 i = 0, n = *(const u32 *)bt; i < n; i++) {
            u32 size = *(const u32 *)(q + 32);
            u16 g = *(const u16 *)(q + 36);
            for (u32 j = first; j < s->nmodels; j++)
                if (strcmp(s->models[j].name, (const char *)q) == 0 && g < s->models[j].vu_ngroups &&
                    !s->models[j].vu[g].env) {
                    VuGroup *vg = &s->models[j].vu[g];
                    vg->btk = q + 36;
                    vg->uvm = mem_alloc(MEM_RENDER, 48);
                    vg->uvm[0] = vg->uvm[5] = 1.0f; /* identity until the first anim_btk */
                }
            q += 36 + size;
        }
    }
    const u8 *sw = blob_chunk(blob, "SWAP", NULL);
    if (sw) { /* {u32 n}, n x {char[32] model, u16 group, u8 count, u8 kind, u16 texture[count], pad to 8} (tools/slice.py) */
        const u8 *q = sw + 4;
        for (u32 i = 0, n = *(const u32 *)sw; i < n; i++) {
            u16 g = *(const u16 *)(q + 32), cnt = q[34];
            const u16 *ids = (const u16 *)(q + 36);
            for (u32 j = first; j < s->nmodels; j++)
                if (strcmp(s->models[j].name, (const char *)q) == 0 && g < s->models[j].vu_ngroups) {
                    VuGroup *vg = &s->models[j].vu[g];
                    vg->nswap = cnt > 8 ? 8 : cnt; vg->swap_kind = q[35];
                    if (q[35] & 0x80) s->models[j].btp = 1;
                    for (u32 k = 0; k < vg->nswap; k++) vg->swap[k] = (u16)(ids[k] + tex0);
                }
            u32 len = 36 + 2u * cnt;
            q += len + (-len & 7); /* the entry's padding (to 8) */
        }
    }
    const u8 *bv = blob_chunk(blob, "BVAS", NULL);
    if (bv) { /* {u32 n}, n x {char[32] "<model>/<bva>", u16 frames, u8 loop, u8 words, u32 hidden[frames][words]}: a
               * model's run of entries */
        const u8 *q = bv + 4;
        for (u32 i = 0, n = *(const u32 *)bv; i < n; i++) {
            const char *sl = strchr((const char *)q, '/');
            for (u32 j = first; sl && j < s->nmodels; j++) {
                Model *md = &s->models[j];
                size_t ln = strlen(md->name);
                if (ln != (size_t)(sl - (const char *)q) || strncasecmp(md->name, (const char *)q, ln)) continue;
                if (!md->bvas) md->bvas = q;
                md->nbvas++;
            }
            q += 36 + 4u * *(const u16 *)(q + 32) * q[35];
        }
    }
    const u8 *rv = blob_chunk(blob, "BRKV", NULL);
    if (rv) { /* {u32 n}, n x {char[32] model, u16 frames, u8 samples, u8 groups, u8 k[groups][samples][3], pad 4} */
        const u8 *q = rv + 4;
        for (u32 i = 0, n = *(const u32 *)rv; i < n; i++) {
            for (u32 j = first; j < s->nmodels; j++)
                if (strcmp(s->models[j].name, (const char *)q) == 0 && q[35] == s->models[j].vu_ngroups)
                    s->models[j].brkv = q + 32;
            u32 len = 36 + 3u * q[34] * q[35];
            q += len + (-len & 3);
        }
    }
    const u8 *sk = blob_chunk(blob, "SKIN", NULL);
    if (sk) { /* {u32 n}, n x {char[32] model, u16 njoints, ndrw, ngroups, nmix, joints, drw, mix, groups, pad 4} */
        u32 n = *(const u32 *)sk;
        const u8 *q = sk + 4;
        for (u32 i = 0; i < n; i++) {
            Skin *sn = mem_alloc(MEM_PLAYER, sizeof(Skin));
            const u16 *h = (const u16 *)(q + 32);
            sn->njoints = h[0]; sn->ndrw = h[1]; sn->ngroups = h[2]; sn->nmix = h[3];
            const u8 *r = q + 40;
            sn->joints = (const SkJoint *)r; r += sn->njoints * sizeof(SkJoint);
            sn->drw = (const SkDrw *)r; r += sn->ndrw * sizeof(SkDrw);
            sn->mix = (const SkMix *)r; r += sn->nmix * sizeof(SkMix);
            sn->groups = (const SkGroup *)r; r += sn->ngroups * sizeof(SkGroup);
            r += (4 - ((u32)(unsigned long)r & 3)) & 3;
            for (u32 j = first; j < s->nmodels; j++)
                if (strcmp(s->models[j].name, (const char *)q) == 0)
                    s->models[j].skin = sn;
            q = r;
        }
    }
    /* every ANIM chunk in turn: an embedded blob holds the placed classes' clips, then Mario's */
    const u8 *cp = blob + 16;
    for (u32 ci = 0, cn = *(const u32 *)(blob + 8); ci < cn; ci++, cp += 16 + *(const u32 *)(cp + 4)) {
        if (memcmp(cp, "ANIM", 4)) continue;
        const u8 *an = cp + 16;
        if (*(const u32 *)an) { /* {u32 n}, n x {char[32] name, u32 raw, u32 zsize, z[zsize], pad 4}: added to the
                                * clips already there (the scenario's placed classes, then Mario's) */
            u32 n0 = s->nclips;
            Clip *old = s->clips;
            s->nclips += *(const u32 *)an;
            s->clips = mem_alloc(MEM_PLAYER, s->nclips * sizeof(Clip));
            if (n0) memcpy(s->clips, old, n0 * sizeof(Clip));
            const u8 *q = an + 4;
            for (u32 i = n0; i < s->nclips; i++) {
                Clip *c = &s->clips[i];
                c->name = (const char *)q;
                c->raw = *(const u32 *)(q + 32);
                c->zsize = *(const u32 *)(q + 36);
                c->z = q + 40;
                q += 40 + ((c->zsize + 3) & ~3u);
            }
        }
    }
    const u8 *ca = blob_chunk(blob, "CANM", NULL);
    if (ca && *(const u32 *)ca) { s->ncanm = *(const u32 *)ca; s->canm = ca + 4; }
    const u8 *gp = blob_chunk(blob, "GPOS", NULL);
    if (gp) { s->ngpos = *(const u32 *)gp; s->gpos = gp + 4; } /* the scene's (a zone's blob has none: kept) */
    const u8 *gh = blob_chunk(blob, "GHST", NULL);
    if (gh) s->ghst = gh; /* the scenario's GhostPlayer packets (slice.py GHST) */
    const u8 *tx = blob_chunk(blob, "TEXT", NULL);
    if (tx) { /* {u32 n, pad}, n x TexEntry, then pixels and CLUTs (offsets from the payload) */
        u32 n = *(const u32 *)tx;
        if (s->ntex + n > SCENE_MAX_TEX) {
            printf("blob: too many textures (%u)\n", s->ntex + n);
            return -1;
        }
        for (u32 i = 0; i < n; i++) {
            s->tex[s->ntex].e = (const TexEntry *)(tx + 16) + i;
            s->tex[s->ntex++].base = tx;
        }
    }
    if (k && *(const u32 *)k)
        s->kcl_chunk[s->nkcl++] = k;
    const u8 *ey = blob_chunk(blob, "EYEP", NULL);
    if (ey) { s->neyep = *(const u32 *)ey; s->eyep = ey + 4; }
    const u8 *bp = blob_chunk(blob, "BTPS", NULL); /* the scenario's: its last one stands */
    if (bp && *(const u32 *)bp) { s->nbtps = *(const u32 *)bp; s->btps = bp + 4; }
    const u8 *bk = blob_chunk(blob, "BRKC", NULL);
    if (bk && *(const u32 *)bk) { s->nbrkc = *(const u32 *)bk; s->brkc = bk + 4; }
    const u8 *bs = blob_chunk(blob, "BRKS", NULL);
    if (bs && *(const u32 *)bs) { s->nbrks = *(const u32 *)bs; s->brks = bs + 4; }
    const u8 *pt = blob_chunk(blob, "PTCL", NULL);
    if (pt) {
        s->ptcl = pt;
        s->ptcl_tex0 = tex0;
    }
    const u8 *fo = blob_chunk(blob, "FONT", NULL), *tk = blob_chunk(blob, "TALK", NULL);
    if (fo) {
        s->font = fo;
        s->font_tex0 = tex0;
        s->font2 = blob_chunk(blob, "FNT2", NULL);
    }
    if (tk)
        s->talk = tk;
    const u8 *ms = blob_chunk(blob, "MSGS", NULL), *gt = blob_chunk(blob, "GDAT", NULL);
    if (ms) { if (s->msgs && !s->msgs2) s->msgs2 = ms; else s->msgs = ms; } /* (menus.bin's first: picturebook.bin's after it) */
    if (gt) s->gdat = gt;
    const u8 *ly = blob_chunk(blob, "LYTR", NULL);
    if (ly && s->nlytr < 4) {
        s->lytr[s->nlytr] = ly;
        s->lytr_tex0[s->nlytr++] = tex0;
    }
    return 0;
}

const Row *scene_start(const Scene *s)
{
    /* SceneUtil.cpp cInitializeStartIdInfo(0, 0): entering a galaxy, Mario starts at MarioNo 0 (arg0) of zone 0
     * (StageDataHolder::makeMarioJMapInfoIter); the sequence's JMapIdInfo (sequence.c) when it gave one; else the
     * first MarioNo 0, else the first */
    const Row *any = NULL;
    int zone, id = seq_start_id(&zone);
    for (u32 i = 0; id >= 0 && i < s->nstarts; i++)
        if (s->starts[i].arg[0] == id && (int)s->starts[i].zone == zone) return &s->starts[i];
    for (u32 i = 0; i < s->nstarts; i++)
        if (s->starts[i].arg[0] == 0) {
            if (s->starts[i].zone == 0) return &s->starts[i];
            if (!any) any = &s->starts[i];
        }
    return any ? any : &s->starts[0];
}

/* scene_type / scene_model by a hash table of the names (open addressing, each name's first index), made again when
 * the table changes (scene_models_gen: blob_add counts its adds; nmodels drops at a zone swap): their walks of
 * strcmp over every class or model ran several times a frame, and once a row at a rebind */
u32 scene_models_gen;
#define NAME_SLOTS 1024 /* (more names than 3 / 4 of it: the walk) */
typedef struct { const void *tab; u32 n, gen; u16 slot[NAME_SLOTS]; } NameTab;
static u32 name_hash(const char *s)
{
    u32 h = 2166136261u;
    for (; *s; s++) h = (h ^ (u8)*s) * 16777619u; /* FNV-1a */
    return h ^ h >> 15;
}
/* the index of name among n names (name_at(i)), -1 none */
static int name_find(NameTab *t, const void *tab, u32 n, const char *(*name_at)(const void *, u32), const char *name)
{
    if (n > NAME_SLOTS * 3 / 4) {
        for (u32 i = 0; i < n; i++) if (!strcmp(name_at(tab, i), name)) return (int)i;
        return -1;
    }
    if (t->tab != tab || t->n != n || t->gen != scene_models_gen) {
        t->tab = tab; t->n = n; t->gen = scene_models_gen;
        memset(t->slot, 0xFF, sizeof t->slot);
        for (u32 i = 0; i < n; i++)
            for (u32 h = name_hash(name_at(tab, i)) % NAME_SLOTS;; h = (h + 1) % NAME_SLOTS) {
                if (t->slot[h] == 0xFFFF) { t->slot[h] = (u16)i; break; }
                if (!strcmp(name_at(tab, t->slot[h]), name_at(tab, i))) break; /* the first one stays */
            }
    }
    for (u32 h = name_hash(name) % NAME_SLOTS;; h = (h + 1) % NAME_SLOTS) {
        if (t->slot[h] == 0xFFFF) return -1;
        if (!strcmp(name_at(tab, t->slot[h]), name)) return t->slot[h];
    }
}
static const char *type_name_at(const void *tab, u32 i) { return (const char *)tab + 32 * i; }
static const char *model_name_at(const void *tab, u32 i) { return ((const Model *)tab)[i].name; }

int scene_type(const Scene *s, const char *name)
{
    static NameTab t;
    return name_find(&t, s->types, s->ntypes, type_name_at, name);
}

/* by the same hash table over the KCL entries listed in order (a rebind asks "<class>#Move" of every animated
 * instance); more entries than the table holds: the walk */
static const char *kcl_name_at(const void *tab, u32 i) { return (const char *)((const u8 *const *)tab)[i]; }
const u8 *scene_kcl(const Scene *s, const char *name)
{
    static const u8 *ent[NAME_SLOTS * 3 / 4];
    static u32 nent, ent_gen, ent_nkcl;
    static const Scene *ent_s;
    static NameTab t;
    if (ent_s != s || ent_nkcl != s->nkcl || ent_gen != scene_models_gen || !nent) {
        ent_s = s; ent_nkcl = s->nkcl; ent_gen = scene_models_gen; nent = 0;
        t.tab = NULL; /* (its table made again) */
        for (u32 c = 0; c < s->nkcl; c++) {
            const u8 *q = s->kcl_chunk[c] + 4;
            for (u32 i = 0, n = *(const u32 *)s->kcl_chunk[c]; i < n; i++) {
                if (nent < sizeof ent / sizeof ent[0]) ent[nent] = q;
                nent++;
                q += 36 + ((*(const u32 *)(q + 32) + 3) & ~3u);
            }
        }
    }
    if (nent <= sizeof ent / sizeof ent[0]) {
        int i = name_find(&t, ent, nent, kcl_name_at, name);
        return i >= 0 ? ent[i] + 36 : NULL;
    }
    for (u32 c = 0; c < s->nkcl; c++) {
        const u8 *q = s->kcl_chunk[c] + 4;
        for (u32 i = 0, n = *(const u32 *)s->kcl_chunk[c]; i < n; i++) {
            u32 size = *(const u32 *)(q + 32);
            if (strcmp((const char *)q, name) == 0)
                return q + 36;
            q += 36 + ((size + 3) & ~3u);
        }
    }
    return NULL;
}

const Model *scene_model(const Scene *s, const char *name)
{
    static NameTab t;
    int i = name_find(&t, s->models, s->nmodels, model_name_at, name);
    return i >= 0 ? &s->models[i] : NULL;
}
