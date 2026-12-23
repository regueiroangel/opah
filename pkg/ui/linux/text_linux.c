// HarfBuzz + FreeType + Fontconfig text for ui on Linux (pkg/ui/linux/text_linux.c): TextRuns
// shaped into 32-byte GlyphInst against one R8 2048x2048 atlas in 4 subpixel bins, the same
// instances, clip rects and layout rules metal_mac.m makes with CoreText (single lines centred on
// their rect with an ellipsis when they overflow it, and runs taller than 2.2 lines wrapped at
// 1.0 times the face's line height with no paragraph spacing).
#define _POSIX_C_SOURCE 200809L
#include "ui_linux.h"
#include "../ui_ime.h"
#include "../ui_clips.h"
#if UI_LINUX_HAS_TEXT
UI_LINUX_DEP_LIB("harfbuzz");
UI_LINUX_DEP_LIB("fontconfig");
UI_LINUX_DEP_LIB("freetype");
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <fontconfig/fontconfig.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_TRUETYPE_TABLES_H
#include <hb.h>
#include <hb-ft.h>

#define FONT_CACHE   96u
// The glyph map is open-addressed; GLYPH_BITS sizes it, a power of two.
#define GLYPH_BITS   14u
#define GLYPH_CAP    (1u << GLYPH_BITS)
#define SHAPE_CAP    4096u
#define MAX_LINES    64u
#define PATH_CAP     1024u
#define GLYPH_MAX_PX 256u
// The fallback face takes the slot after the last registrable one.
#define FALLBACK_SLOT UI_FACE_SLOTS
// Faces found on demand for characters neither the run's face nor the fallback has. They take the
// slots after FALLBACK_SLOT, and are few enough that one run never evicts a face it uses.
#define EXTRA_FACES  32u
// Characters no installed face has, kept so that Fontconfig is asked once for each.
#define LACK_CAP     1024u

// Where a face slot's glyphs come from: a font file and the face inside it.
typedef struct {
    char path[PATH_CAP];
    int  index;
    bool set;
} FaceFile;

// One face at one pixel size. key is (slot << 16) | (pixel size in quarter pixels).
typedef struct {
    uint32_t   key;
    FT_Face    ft;
    hb_font_t *hb;
    float      ascent_px;
    float      descent_px;
    float      line_px;
    float      cap_px;
    uint64_t   last_use;
    bool       used;
} SizedFont;

typedef struct {
    uint64_t key;
    uint16_t x, y, w, h;
    int16_t  bx, by;
    bool     used;
} GlyphEntry;

// One shaped glyph: its id in its face (the run's own face when 'from' is NULL), its advance and
// offsets in pixels.
typedef struct {
    uint32_t gid;
    uint32_t cluster;
    float    adv, dx, dy;
    SizedFont *from;
} Shaped;

struct UiText {
    FT_Library   ft;
    float        scale;
    FaceFile     faces[UI_FACE_SLOTS];
    FaceFile     fallback;
    FaceFile     extra[EXTRA_FACES];
    uint32_t     extra_count;
    uint32_t     lack[LACK_CAP];
    SizedFont    fonts[FONT_CACHE];
    uint64_t     clock;
    GlyphEntry   glyphs[GLYPH_CAP];
    uint8_t     *atlas;
    uint32_t     shelf_x, shelf_y, shelf_h;
    uint32_t     dirty_y0, dirty_y1;
    // Set when a glyph did not fit: the next frame starts the atlas over before it shapes.
    bool         atlas_full;
    hb_buffer_t *buf;
    // A stretch of a run that a stand-in face shapes.
    hb_buffer_t *part;
    Shaped       shaped[SHAPE_CAP];
    uint8_t      level[SHAPE_CAP]; // the direction level of each byte of the line being shaped
};

static float srgb_to_lin(uint8_t c) {
    float s = (float)c / 255.0f;
    return s <= 0.04045f ? s / 12.92f : powf((s + 0.055f) / 1.055f, 2.4f);
}

// The Fontconfig weight of system weight w (0 regular, 1 medium, 2 semibold, 3 bold).
static int fc_weight(uint32_t w) {
    return w == 0 ? FC_WEIGHT_REGULAR : (w == 1 ? FC_WEIGHT_MEDIUM : (w == 2 ? FC_WEIGHT_SEMIBOLD : FC_WEIGHT_BOLD));
}

static bool name_matches(FcPattern *m, const char *object, const char *want) {
    FcChar8 *got = NULL;
    for (int i = 0; FcPatternGetString(m, object, i, &got) == FcResultMatch; i++) {
        if (got && strcasecmp((const char *)got, want) == 0) return true;
    }
    return false;
}

// The file Fontconfig answers for 'name' (a family, or a PostScript name when 'object' is
// FC_POSTSCRIPT_NAME) at 'weight'. With 'exact', only a face whose own name is 'name' counts:
// Fontconfig always answers something, so a substitute would otherwise pass for the family asked.
static bool fc_find(const char *object, const char *name, int weight, bool exact, FaceFile *out) {
    FcPattern *pat = FcPatternCreate();
    if (!pat) return false;
    FcPatternAddString(pat, object, (const FcChar8 *)name);
    FcPatternAddInteger(pat, FC_WEIGHT, weight);
    FcConfigSubstitute(NULL, pat, FcMatchPattern);
    FcDefaultSubstitute(pat);
    FcResult res = FcResultNoMatch;
    FcPattern *m = FcFontMatch(NULL, pat, &res);
    bool ok = false;
    if (m) {
        FcChar8 *file = NULL;
        int index = 0;
        if (FcPatternGetString(m, FC_FILE, 0, &file) == FcResultMatch && file &&
            (!exact || name_matches(m, object, name))) {
            if (FcPatternGetInteger(m, FC_INDEX, 0, &index) != FcResultMatch) index = 0;
            snprintf(out->path, sizeof(out->path), "%s", (const char *)file);
            out->index = index;
            out->set = true;
            ok = true;
        }
        FcPatternDestroy(m);
    }
    FcPatternDestroy(pat);
    return ok;
}

static void forget_glyphs(UiText *t) {
    memset(t->glyphs, 0, sizeof(t->glyphs));
    memset(t->atlas, 0, (size_t)UI_ATLAS_DIM * UI_ATLAS_DIM);
    t->shelf_x = 1; t->shelf_y = 1; t->shelf_h = 0;
    t->dirty_y0 = 0; t->dirty_y1 = UI_ATLAS_DIM;
    t->atlas_full = false;
}

static void drop_font(SizedFont *f) {
    if (f->hb) hb_font_destroy(f->hb);
    if (f->ft) FT_Done_Face(f->ft);
    memset(f, 0, sizeof(*f));
}

UiText *ui_text_create(float scale) {
    UiText *t = calloc(1, sizeof(UiText));
    if (!t) return NULL;
    t->atlas = calloc((size_t)UI_ATLAS_DIM * UI_ATLAS_DIM, 1);
    t->buf = hb_buffer_create();
    t->part = hb_buffer_create();
    if (!t->atlas || !hb_buffer_allocation_successful(t->buf) || !hb_buffer_allocation_successful(t->part) || FT_Init_FreeType(&t->ft) != 0 || !FcInit()) {
        ui_text_destroy(t);
        return NULL;
    }
    t->scale = (isfinite(scale) && scale >= 0.25f) ? scale : 1.0f;
    for (uint32_t w = 0; w < 4; w++) fc_find(FC_FAMILY, "sans-serif", fc_weight(w), false, &t->faces[w]);
    fc_find(FC_FAMILY, "monospace", FC_WEIGHT_REGULAR, false, &t->faces[UI_FACE_MONO]);
    fc_find(FC_FAMILY, "sans-serif", FC_WEIGHT_LIGHT, false, &t->faces[UI_FACE_LIGHT]);
    fc_find(FC_FAMILY, "monospace", FC_WEIGHT_REGULAR, false, &t->faces[UI_FACE_TABULAR_MONO]);
    if (!fc_find(FC_FAMILY, "DejaVu Sans", FC_WEIGHT_REGULAR, true, &t->fallback) &&
        !fc_find(FC_FAMILY, "Noto Sans", FC_WEIGHT_REGULAR, true, &t->fallback)) {
        t->fallback = t->faces[0];
    }
    if (!t->faces[0].set) {
        fprintf(stderr, "ui text: Fontconfig found no sans-serif face\n");
        ui_text_destroy(t);
        return NULL;
    }
    forget_glyphs(t);
    return t;
}

void ui_text_destroy(UiText *t) {
    if (!t) return;
    for (uint32_t i = 0; i < FONT_CACHE; i++) {
        if (t->fonts[i].used) drop_font(&t->fonts[i]);
    }
    if (t->buf) hb_buffer_destroy(t->buf);
    if (t->part) hb_buffer_destroy(t->part);
    if (t->ft) FT_Done_FreeType(t->ft);
    free(t->atlas);
    free(t);
}

void ui_text_set_scale(UiText *t, float scale) {
    if (!t || !isfinite(scale) || scale < 0.25f || scale == t->scale) return;
    // Faces are sized in pixels, and glyphs rasterized at the old scale would draw at the wrong size.
    t->scale = scale;
    for (uint32_t i = 0; i < FONT_CACHE; i++) {
        if (t->fonts[i].used) drop_font(&t->fonts[i]);
    }
    t->atlas_full = true;
}

void ui_text_begin_frame(UiText *t) {
    if (t && t->atlas_full) forget_glyphs(t);
}

bool ui_text_register_face(UiText *t, uint32_t face, const uint8_t *spec, uint64_t spec_len, uint32_t weight) {
    if (!t || face < UI_FACE_USER || face >= UI_FACE_SLOTS || !spec || spec_len == 0 || spec_len >= PATH_CAP) return false;
    if (memchr(spec, 0, (size_t)spec_len) != NULL) return false;
    char name[PATH_CAP];
    memcpy(name, spec, (size_t)spec_len);
    name[spec_len] = 0;
    FaceFile found = { .set = false };
    if (memchr(name, '/', (size_t)spec_len)) {
        // A spec with a slash is a font file; it counts only when FreeType opens a face in it.
        FT_Face probe = NULL;
        if (FT_New_Face(t->ft, name, 0, &probe) == 0) {
            FT_Done_Face(probe);
            snprintf(found.path, sizeof(found.path), "%s", name);
            found.set = true;
        }
    } else {
        int w = fc_weight(weight > 3 ? 3 : weight);
        if (!fc_find(FC_FAMILY, name, w, true, &found)) fc_find(FC_POSTSCRIPT_NAME, name, w, true, &found);
    }
    // Whatever the slot held before, no glyph or sized face made from it is used again.
    for (uint32_t i = 0; i < FONT_CACHE; i++) {
        if (t->fonts[i].used && (t->fonts[i].key >> 16) == face) drop_font(&t->fonts[i]);
    }
    t->atlas_full = true;
    t->faces[face] = found;
    return found.set;
}

// The face of 'slot' at px_q4 quarter pixels, made on first use and kept in a small LRU.
static SizedFont *get_font_px(UiText *t, uint32_t slot, uint32_t px_q4) {
    const FaceFile *ff = slot < UI_FACE_SLOTS ? &t->faces[slot]
        : (slot == FALLBACK_SLOT ? &t->fallback : &t->extra[slot - FALLBACK_SLOT - 1u]);
    uint32_t key = (slot << 16) | px_q4;
    uint32_t free_ix = FONT_CACHE, cold = FONT_CACHE;
    for (uint32_t i = 0; i < FONT_CACHE; i++) {
        SizedFont *f = &t->fonts[i];
        if (f->used && f->key == key) {
            f->last_use = ++t->clock;
            return f;
        }
        if (!f->used) {
            if (free_ix == FONT_CACHE) free_ix = i;
        } else if (cold == FONT_CACHE || f->last_use < t->fonts[cold].last_use) {
            cold = i;
        }
    }
    // Evicting a sized face leaves the atlas alone: a raster stays keyed by slot, size and glyph,
    // and the face made again for that key is the same face.
    SizedFont *f = &t->fonts[free_ix < FONT_CACHE ? free_ix : cold];
    if (f->used) drop_font(f);
    FT_Face face = NULL;
    if (FT_New_Face(t->ft, ff->path, ff->index, &face) != 0) return NULL;
    if (FT_Set_Char_Size(face, 0, (FT_F26Dot6)(px_q4 * 16u), 72, 72) != 0) {
        FT_Done_Face(face);
        return NULL;
    }
    hb_font_t *hb = hb_ft_font_create_referenced(face);
    if (!hb) {
        FT_Done_Face(face);
        return NULL;
    }
    f->key = key;
    f->ft = face;
    f->hb = hb;
    f->ascent_px = (float)face->size->metrics.ascender / 64.0f;
    f->descent_px = -(float)face->size->metrics.descender / 64.0f;
    f->line_px = fmaxf((float)face->size->metrics.height / 64.0f, f->ascent_px + f->descent_px);
    float cap_px = 0.0f;
    const TT_OS2 *os2 = (const TT_OS2 *)FT_Get_Sfnt_Table(face, FT_SFNT_OS2);
    if (os2 && os2->version >= 2u && os2->version != 0xFFFFu && os2->sCapHeight > 0 && face->units_per_EM > 0u) {
        cap_px = (float)FT_MulFix(os2->sCapHeight, face->size->metrics.y_scale) / 64.0f;
    }
    if (!(cap_px > 0.0f)) {
        FT_UInt h_gid = FT_Get_Char_Index(face, 'H');
        if (h_gid != 0u && FT_Load_Glyph(face, h_gid, FT_LOAD_DEFAULT | FT_LOAD_TARGET_LIGHT) == 0) {
            if (face->glyph->metrics.horiBearingY > 0) {
                cap_px = (float)face->glyph->metrics.horiBearingY / 64.0f;
            } else if (face->glyph->metrics.height > 0) {
                cap_px = (float)face->glyph->metrics.height / 64.0f;
            }
        }
    }
    f->cap_px = cap_px > 0.0f ? cap_px : 0.0f;
    f->last_use = ++t->clock;
    f->used = true;
    return f;
}

// Slot 'slot' at 'size_milli', where a slot nobody filled is the regular sans.
static SizedFont *get_font(UiText *t, uint32_t slot, uint16_t size_milli) {
    // A zero size is the invalid/non-positive sentinel: draw nothing, never clamp up to 6 pt.
    if (!t || size_milli == 0u) return NULL;
    if (slot != FALLBACK_SLOT && (slot >= UI_FACE_SLOTS || !t->faces[slot].set)) slot = 0;
    float pt = (float)size_milli / 16.0f;
    if (pt < 6.0f) pt = 6.0f;
    float q4 = roundf(pt * t->scale * 4.0f);
    uint32_t px_q4 = q4 < 24.0f ? 24u : (q4 > 65535.0f ? 65535u : (uint32_t)q4);
    return get_font_px(t, slot, px_q4);
}

// A face at the size of 'f' that has the character 'cp': one found before, or the one Fontconfig
// ranks first among those that cover it. NULL when no installed face does.
static SizedFont *face_for(UiText *t, const SizedFont *f, uint32_t cp) {
    uint32_t px_q4 = f->key & 0xFFFFu;
    if (cp == 0 || t->lack[cp % LACK_CAP] == cp) return NULL;
    for (uint32_t i = 0; i < t->extra_count; i++) {
        SizedFont *x = get_font_px(t, FALLBACK_SLOT + 1u + i, px_q4);
        if (x && FT_Get_Char_Index(x->ft, cp) != 0) return x;
    }
    SizedFont *found = NULL;
    FcPattern *pat = t->extra_count < EXTRA_FACES ? FcPatternCreate() : NULL;
    FcCharSet *want = pat ? FcCharSetCreate() : NULL;
    if (want) {
        FcCharSetAddChar(want, cp);
        FcPatternAddCharSet(pat, FC_CHARSET, want);
        FcPatternAddBool(pat, FC_SCALABLE, FcTrue);
        FcPatternAddString(pat, FC_FAMILY, (const FcChar8 *)"sans-serif");
        FcPatternAddInteger(pat, FC_WEIGHT, FC_WEIGHT_REGULAR);
        FcConfigSubstitute(NULL, pat, FcMatchPattern);
        FcDefaultSubstitute(pat);
        FcResult res = FcResultNoMatch;
        FcPattern *m = FcFontMatch(NULL, pat, &res);
        FcChar8 *file = NULL;
        FcCharSet *has = NULL;
        if (m && FcPatternGetCharSet(m, FC_CHARSET, 0, &has) == FcResultMatch && FcCharSetHasChar(has, cp) &&
            FcPatternGetString(m, FC_FILE, 0, &file) == FcResultMatch && file) {
            FaceFile *x = &t->extra[t->extra_count];
            int index = 0;
            if (FcPatternGetInteger(m, FC_INDEX, 0, &index) != FcResultMatch) index = 0;
            snprintf(x->path, sizeof(x->path), "%s", (const char *)file);
            x->index = index;
            x->set = true;
            found = get_font_px(t, FALLBACK_SLOT + 1u + t->extra_count, px_q4);
            if (found && FT_Get_Char_Index(found->ft, cp) == 0) found = NULL;
            if (found) t->extra_count++;
        }
        if (m) FcPatternDestroy(m);
        FcCharSetDestroy(want);
    }
    if (pat) FcPatternDestroy(pat);
    if (!found) t->lack[cp % LACK_CAP] = cp;
    return found;
}

static const GlyphEntry *raster(UiText *t, SizedFont *f, uint32_t gid, uint32_t subbin) {
    // slot and size 25 bits | glyph 24 | subpixel bin 2.
    uint64_t key = ((uint64_t)f->key << 26) | ((uint64_t)(gid & 0xFFFFFFu) << 2) | (uint64_t)(subbin & 3u);
    uint32_t home = (uint32_t)((key * 0x9E3779B97F4A7C15uLL) >> (64u - GLYPH_BITS));
    uint32_t ix = GLYPH_CAP;
    for (uint32_t probe = 0; probe < 64u; probe++) {
        uint32_t i = (home + probe) & (GLYPH_CAP - 1u);
        if (!t->glyphs[i].used) { ix = i; break; }
        if (t->glyphs[i].key == key) return &t->glyphs[i];
    }
    // 64 occupied probes is a saturated map, not a missing glyph: start over on the next frame.
    if (ix == GLYPH_CAP) { t->atlas_full = true; return NULL; }
    GlyphEntry *e = &t->glyphs[ix];

    FT_Vector delta = { (FT_Pos)(subbin * 16u), 0 };
    FT_Set_Transform(f->ft, NULL, &delta);
    FT_Error err = FT_Load_Glyph(f->ft, gid, FT_LOAD_DEFAULT | FT_LOAD_TARGET_LIGHT);
    if (!err) err = FT_Render_Glyph(f->ft->glyph, FT_RENDER_MODE_NORMAL);
    FT_Set_Transform(f->ft, NULL, NULL);
    const FT_Bitmap *bm = &f->ft->glyph->bitmap;
    uint32_t gw = err ? 0u : bm->width;
    uint32_t gh = err ? 0u : bm->rows;
    size_t stride = bm->pitch >= 0 ? (size_t)bm->pitch : (size_t)(-(ptrdiff_t)bm->pitch);
    if (gw == 0 || gh == 0 || gw > GLYPH_MAX_PX || gh > GLYPH_MAX_PX || !bm->buffer || stride < gw || bm->pixel_mode != FT_PIXEL_MODE_GRAY) {
        // Nothing to draw (a space, a colour bitmap): remember that, so it is not loaded again.
        *e = (GlyphEntry){ .key = key, .used = true };
        return e;
    }
    if (t->shelf_x + gw + 1u >= UI_ATLAS_DIM) {
        t->shelf_x = 1u;
        t->shelf_y += t->shelf_h + 1u;
        t->shelf_h = 0u;
    }
    if (t->shelf_y + gh + 1u >= UI_ATLAS_DIM) {
        // Never wipe mid-frame: glyphs this frame already placed name these texels.
        t->atlas_full = true;
        return NULL;
    }
    uint32_t ax = t->shelf_x, ay = t->shelf_y;
    for (uint32_t r = 0; r < gh; r++) {
        // A negative pitch is FreeType's bottom-up flow: the buffer holds the last row first, so
        // top row r sits (gh - 1 - r) rows of |pitch| bytes past the buffer, never before it.
        size_t row = (size_t)(bm->pitch >= 0 ? r : gh - 1u - r) * stride;
        memcpy(t->atlas + (size_t)(ay + r) * UI_ATLAS_DIM + ax, bm->buffer + row, gw);
    }
    t->shelf_x += gw + 1u;
    if (gh > t->shelf_h) t->shelf_h = gh;
    if (ay < t->dirty_y0) t->dirty_y0 = ay;
    if (ay + gh > t->dirty_y1) t->dirty_y1 = ay + gh;
    *e = (GlyphEntry){
        .key = key,
        .x = (uint16_t)ax, .y = (uint16_t)ay, .w = (uint16_t)gw, .h = (uint16_t)gh,
        .bx = (int16_t)f->ft->glyph->bitmap_left, .by = (int16_t)f->ft->glyph->bitmap_top,
        .used = true,
    };
    return e;
}

// The face that has the character at byte 'at' of a run whose own face 'f' lacks it, or NULL.
static SizedFont *stand_in(UiText *t, SizedFont *f, SizedFont *fb, const uint8_t *s, uint32_t len, uint32_t at) {
    uint32_t cp = ui_utf8_scalar_at(s, len, at);
    return fb && FT_Get_Char_Index(fb->ft, cp) != 0 ? fb : face_for(t, f, cp);
}

// Bytes [from_byte, to_byte) of 's', all of one direction, shaped onto the end of the 'n' glyphs in
// t->shaped. A stretch 'f' lacks is shaped again, whole, in the fallback face or else in any
// installed face that has it, so that marks and joined letters stay right.
static uint32_t shape_span(UiText *t, SizedFont *f, SizedFont *fb, const uint8_t *s, uint32_t len, uint32_t from_byte, uint32_t to_byte, hb_direction_t way, uint32_t n, float *width_px) {
    hb_buffer_clear_contents(t->buf);
    int hb_len = (int)len;
    hb_buffer_add_utf8(t->buf, (const char *)s, hb_len, from_byte, (int)(to_byte - from_byte));
    hb_buffer_guess_segment_properties(t->buf);
    if (way == HB_DIRECTION_INVALID) way = hb_buffer_get_direction(t->buf);
    else hb_buffer_set_direction(t->buf, way);
    hb_shape(f->hb, t->buf, NULL, 0);
    unsigned int count = 0;
    const hb_glyph_info_t *info = hb_buffer_get_glyph_infos(t->buf, &count);
    const hb_glyph_position_t *pos = hb_buffer_get_glyph_positions(t->buf, &count);
    float w = *width_px;
    for (uint32_t i = 0; i < count && n < SHAPE_CAP;) {
        SizedFont *from = info[i].codepoint == 0 ? stand_in(t, f, fb, s, len, info[i].cluster) : NULL;
        if (!from) {
            Shaped g = {
                .gid = info[i].codepoint, .cluster = info[i].cluster,
                .adv = (float)pos[i].x_advance / 64.0f,
                .dx = (float)pos[i].x_offset / 64.0f, .dy = (float)pos[i].y_offset / 64.0f,
                .from = NULL,
            };
            t->shaped[n++] = g;
            w += g.adv;
            i++;
            continue;
        }
        uint32_t j = i + 1;
        while (j < count && info[j].codepoint == 0 &&
               (info[j].cluster == info[j - 1].cluster || stand_in(t, f, fb, s, len, info[j].cluster) == from)) j++;
        // Clusters rise along the glyphs of a left-to-right run and fall along a right-to-left one.
        bool falls = HB_DIRECTION_IS_BACKWARD(way);
        uint32_t lo = falls ? info[j - 1].cluster : info[i].cluster;
        uint32_t hi = falls ? (i > 0 ? info[i - 1].cluster : to_byte) : (j < count ? info[j].cluster : to_byte);
        hb_buffer_clear_contents(t->part);
        if (hi > lo) hb_buffer_add_utf8(t->part, (const char *)s, hb_len, lo, (int)(hi - lo));
        hb_buffer_guess_segment_properties(t->part);
        hb_buffer_set_direction(t->part, way);
        hb_shape(from->hb, t->part, NULL, 0);
        unsigned int part_count = 0;
        const hb_glyph_info_t *pi = hb_buffer_get_glyph_infos(t->part, &part_count);
        const hb_glyph_position_t *pp = hb_buffer_get_glyph_positions(t->part, &part_count);
        for (uint32_t k = 0; k < part_count && n < SHAPE_CAP; k++) {
            Shaped g = {
                .gid = pi[k].codepoint, .cluster = pi[k].cluster,
                .adv = (float)pp[k].x_advance / 64.0f,
                .dx = (float)pp[k].x_offset / 64.0f, .dy = (float)pp[k].y_offset / 64.0f,
                .from = from,
            };
            t->shaped[n++] = g;
            w += g.adv;
        }
        i = j;
    }
    *width_px = w;
    return n;
}

typedef enum { WAY_LEFT, WAY_RIGHT, WAY_NUMBER, WAY_NONE } Way;

// How a character runs: to the right (WAY_LEFT, Latin and most others), to the left (Hebrew, Arabic
// and their kin), as a number, or like what is around it.
static Way way_of(uint32_t cp) {
    if ((cp >= '0' && cp <= '9') || (cp >= 0x0660u && cp <= 0x0669u) || (cp >= 0x06F0u && cp <= 0x06F9u)) return WAY_NUMBER;
    if ((cp >= 0x0590u && cp <= 0x08FFu) || cp == 0x200Fu || (cp >= 0xFB1Du && cp <= 0xFDFFu) ||
        (cp >= 0xFE70u && cp <= 0xFEFEu) || (cp >= 0x10800u && cp <= 0x10FFFu) || (cp >= 0x1E800u && cp <= 0x1EFFFu)) return WAY_RIGHT;
    if ((cp >= 'A' && cp <= 'Z') || (cp >= 'a' && cp <= 'z') || cp == 0x200Eu) return WAY_LEFT;
    if (cp < 0xC0u || cp == 0xD7u || cp == 0xF7u || (cp >= 0x2000u && cp <= 0x2BFFu) || (cp >= 0x3000u && cp <= 0x3020u)) return WAY_NONE;
    return WAY_LEFT;
}

static uint32_t scalar_bytes(uint8_t lead) {
    return lead < 0xC0u ? 1u : lead < 0xE0u ? 2u : lead < 0xF0u ? 3u : 4u;
}

// Whether any character of the line runs to the left. Every such character starts at 0xD6 or above.
static bool has_right_to_left(const uint8_t *s, uint32_t len) {
    for (uint32_t i = 0; i < len; i++) {
        if (s[i] >= 0xD6u && way_of(ui_utf8_scalar_at(s, len, i)) == WAY_RIGHT) return true;
    }
    return false;
}

// Fills t->level for a line with both directions in it: 0 to the right, 1 to the left, 2 to the right
// inside that. The Unicode bidirectional rules without the explicit embeddings, which names and
// labels do not have.
static void set_levels(UiText *t, const uint8_t *s, uint32_t len) {
    Way base = WAY_NONE;
    for (uint32_t i = 0; i < len && base == WAY_NONE; i += scalar_bytes(s[i])) {
        Way w = way_of(ui_utf8_scalar_at(s, len, i));
        if (w == WAY_LEFT || w == WAY_RIGHT) base = w;
    }
    // First the way of each character; a number after Latin letters is part of them.
    Way strong = base, last = WAY_NONE;
    for (uint32_t i = 0; i < len;) {
        uint32_t step = scalar_bytes(s[i]);
        Way w = way_of(ui_utf8_scalar_at(s, len, i));
        if (w == WAY_LEFT || w == WAY_RIGHT) strong = w;
        if (w == WAY_NUMBER && strong == WAY_LEFT) w = WAY_LEFT;
        // One separator between two digits, and a percent sign after one, belong to the number.
        if (w == WAY_NONE && last == WAY_NUMBER) {
            bool digit_next = i + 1u < len && way_of(ui_utf8_scalar_at(s, len, i + 1u)) == WAY_NUMBER;
            if (s[i] == '%' || (digit_next && (s[i] == '.' || s[i] == ',' || s[i] == ':' || s[i] == '/'))) w = WAY_NUMBER;
        }
        last = w;
        for (uint32_t k = 0; k < step && i < len; k++) t->level[i++] = (uint8_t)w;
    }
    // Then what has none takes that of both its sides when they agree, else that of the line.
    Way before = base;
    for (uint32_t i = 0; i < len;) {
        if (t->level[i] != WAY_NONE) {
            before = t->level[i] == WAY_LEFT ? WAY_LEFT : WAY_RIGHT;
            i++;
            continue;
        }
        uint32_t j = i;
        while (j < len && t->level[j] == WAY_NONE) j++;
        Way after = j == len ? base : t->level[j] == WAY_LEFT ? WAY_LEFT : WAY_RIGHT;
        while (i < j) t->level[i++] = (uint8_t)(before == after ? before : base);
    }
    for (uint32_t i = 0; i < len; i++) {
        t->level[i] = t->level[i] == WAY_RIGHT ? 1u : t->level[i] == WAY_LEFT && base == WAY_LEFT ? 0u : 2u;
    }
}

// Shapes 'len' bytes into t->shaped, in the order they are drawn from left to right. Answers the
// glyph count and, through width_px, their whole advance.
static uint32_t shape(UiText *t, SizedFont *f, SizedFont *fb, const uint8_t *s, uint32_t len, float *width_px) {
    *width_px = 0.0f;
    // HarfBuzz's UTF-8 entry points take int lengths; a run longer than int can hold is cut there.
    if (len > 0x7FFFFFFFu) len = 0x7FFFFFFFu;
    if (len > SHAPE_CAP || !has_right_to_left(s, len)) return shape_span(t, f, fb, s, len, 0, len, HB_DIRECTION_INVALID, 0, width_px);
    set_levels(t, s, len);
    bool line_right = false;
    for (uint32_t i = 0; i < len; i++) line_right = line_right || t->level[i] == 0u;
    line_right = !line_right; // no byte at level 0: the line itself runs to the left
    uint32_t n = 0;
    // A line that runs to the left is drawn from its last stretch to its first. One that runs to the
    // right is drawn forwards, except that each group above level 0 is drawn from its last stretch.
    uint32_t lo = 0;
    while (lo < len) {
        uint32_t hi = lo;
        if (line_right) hi = len;
        else if (t->level[lo] == 0u) while (hi < len && t->level[hi] == 0u) hi++;
        else while (hi < len && t->level[hi] != 0u) hi++;
        uint32_t end = hi;
        while (end > lo) {
            uint32_t start = end - 1u;
            while (start > lo && t->level[start - 1u] == t->level[end - 1u]) start--;
            n = shape_span(t, f, fb, s, len, start, end, t->level[start] == 1u ? HB_DIRECTION_RTL : HB_DIRECTION_LTR, n, width_px);
            end = start;
        }
        lo = hi;
    }
    return n;
}

typedef struct {
    blood_f16x4 color;
    uint32_t    clip_ix;
    GlyphInst  *out;
    uint32_t    n;
    uint32_t    cap;
    // The run's TextRun.shift in pixels and its TextRun.loose: zero for a run at rest.
    float       shift_x, shift_y, loose;
} Emit;

static void emit_glyph(UiText *t, Emit *em, SizedFont *f, uint32_t gid, float gx, float base_px, float dy) {
    if (em->n >= em->cap || !isfinite(gx) || !isfinite(base_px) || !isfinite(dy)) return;
    float fl = floorf(gx);
    uint32_t subbin = (uint32_t)floorf((gx - fl) * 4.0f) & 3u;
    const GlyphEntry *e = raster(t, f, gid, subbin);
    if (!e || e->w == 0 || e->h == 0) return;
    float inv = 1.0f / (float)UI_ATLAS_DIM;
    GlyphInst *g = &em->out[em->n++];
    // At rest a glyph is the raster of its quarter-pixel bin on a whole pixel, and its baseline is
    // on a whole pixel. A run in motion is that same raster moved by its shift, between pixels
    // (glyph_fs), plus the share of the rest's rounding it has let go of.
    float snap_y = roundf(base_px - dy);
    g->pos = (blood_f32x2){ fl + (float)e->bx, snap_y - (float)e->by };
    if (em->shift_x != 0.0f || em->shift_y != 0.0f || em->loose != 0.0f) {
        g->pos = (blood_f32x2){
            g->pos[0] + em->shift_x + em->loose * (gx - fl - 0.25f * (float)subbin),
            g->pos[1] + em->shift_y + em->loose * (base_px - dy - snap_y),
        };
    }
    g->color = em->color;
    g->size = (blood_f16x2){ (_Float16)e->w, (_Float16)e->h };
    g->uv_pos = (blood_f16x2){ (_Float16)((float)e->x * inv), (_Float16)((float)e->y * inv) };
    g->uv_size = (blood_f16x2){ (_Float16)((float)e->w * inv), (_Float16)((float)e->h * inv) };
    g->clip_ix = em->clip_ix;
}

// Shaped glyphs [i0, i1) from pen x_px on the baseline base_px.
static void emit_range(UiText *t, Emit *em, SizedFont *f, uint32_t i0, uint32_t i1, float x_px, float base_px) {
    float pen = x_px;
    for (uint32_t i = i0; i < i1; i++) {
        const Shaped *g = &t->shaped[i];
        emit_glyph(t, em, g->from ? g->from : f, g->gid, pen + g->dx, base_px, g->dy);
        pen += g->adv;
    }
}

static void emit_line(UiText *t, Emit *em, SizedFont *f, SizedFont *fb, const uint8_t *s, uint32_t len, const TextRun *tr) {
    float sc = t->scale;
    float box_x = tr->rect[0] * sc, box_w = tr->rect[2] * sc;
    float tw = 0.0f;
    uint32_t n = shape(t, f, fb, s, len, &tw);
    uint32_t keep = n;
    uint32_t ell = 0;
    if (tw > (tr->rect[2] + 1.0f) * sc && tr->rect[2] > 20.0f) {
        // Too wide: as many glyphs as fit beside an ellipsis, then the ellipsis.
        float ell_adv = 0.0f;
        ell = FT_Get_Char_Index(f->ft, 0x2026u);
        if (ell && FT_Load_Glyph(f->ft, ell, FT_LOAD_DEFAULT | FT_LOAD_TARGET_LIGHT) == 0) ell_adv = (float)f->ft->glyph->advance.x / 64.0f;
        float w = 0.0f;
        keep = 0;
        while (keep < n && w + t->shaped[keep].adv <= box_w - ell_adv) w += t->shaped[keep++].adv;
        tw = w + ell_adv;
    }
    float ox = box_x;
    uint8_t al = tr->align & 0x03u;
    if (al == 1 && tw < box_w) ox += (box_w - tw) * 0.5f;
    else if (al == 2 && tw < box_w) ox += box_w - tw;
    float base = ((tr->align & UI_RUN_TRIM_CAP) != 0u && f->cap_px > 0.0f)
        ? (tr->rect[1] * sc + (tr->rect[3] * sc + f->cap_px) * 0.5f)
        : (tr->rect[1] * sc + (tr->rect[3] * sc + f->ascent_px - f->descent_px) * 0.5f);
    emit_range(t, em, f, 0, keep, ox, base);
    if (keep < n && ell) {
        float pen = ox;
        for (uint32_t i = 0; i < keep; i++) pen += t->shaped[i].adv;
        emit_glyph(t, em, f, ell, pen, base, 0.0f);
    }
}

// A run taller than 2.2 lines: each paragraph wrapped greedily at its spaces.
static void emit_wrapped(UiText *t, Emit *em, SizedFont *f, SizedFont *fb, const uint8_t *s, uint32_t len, const TextRun *tr) {
    float sc = t->scale;
    float box_x = tr->rect[0] * sc, box_w = tr->rect[2] * sc;
    float bottom = (tr->rect[1] + tr->rect[3]) * sc;
    float pitch = f->line_px;
    float base = tr->rect[1] * sc + pitch - f->descent_px;
    uint32_t lines = 0;
    uint32_t p0 = 0;
    while (p0 <= len) {
        uint32_t p1 = p0;
        while (p1 < len && s[p1] != '\n') p1++;
        float pw = 0.0f;
        if (has_right_to_left(s + p0, p1 - p0)) {
            // Glyphs of such a line are not in the order of its words: each line is shaped by itself.
            uint32_t from = p0;
            while (from < p1) {
                if (base + f->descent_px > bottom + 0.5f || lines >= MAX_LINES) return;
                uint32_t end = from;
                while (end < p1) {
                    uint32_t word = end + (end > from ? 1u : 0u);
                    while (word < p1 && s[word] != ' ') word++;
                    (void)shape(t, f, fb, s + from, word - from, &pw);
                    if (pw > box_w && end > from) break;
                    end = word;
                }
                uint32_t n = shape(t, f, fb, s + from, end - from, &pw);
                emit_range(t, em, f, 0, n, box_x, base);
                lines++;
                base += pitch;
                from = end < p1 ? end + 1u : end;
            }
            if (p1 >= len) break;
            p0 = p1 + 1;
            continue;
        }
        uint32_t n = p1 > p0 ? shape(t, f, fb, s + p0, p1 - p0, &pw) : 0;
        uint32_t start = 0;
        do {
            if (base + f->descent_px > bottom + 0.5f || lines >= MAX_LINES) return;
            float w = 0.0f;
            uint32_t i = start, brk = UINT32_MAX;
            while (i < n) {
                float a = t->shaped[i].adv;
                if (w + a > box_w && i > start) break;
                if (s[p0 + t->shaped[i].cluster] == ' ') brk = i;
                w += a;
                i++;
            }
            uint32_t end = i, next = i;
            if (i < n && brk != UINT32_MAX && brk > start) { end = brk; next = brk + 1; }
            emit_range(t, em, f, start, end, box_x, base);
            lines++;
            base += pitch;
            start = next;
        } while (start < n);
        if (p1 >= len) break;
        p0 = p1 + 1;
    }
}

uint32_t ui_text_shape(
    UiText *t,
    const TextRun *runs, uint32_t run_count,
    const uint8_t *text_bytes, uint64_t text_len,
    bool overlay,
    GlyphInst *out, uint32_t start, uint32_t cap,
    ClipRect *clips, uint32_t *clip_count, uint32_t clip_cap, uint32_t frame_clips
) {
    return ui_text_shape_band(t, runs, run_count, text_bytes, text_len, overlay,
        out, start, cap, clips, clip_count, clip_cap, frame_clips, -1);
}

uint32_t ui_text_shape_band(
    UiText *t,
    const TextRun *runs, uint32_t run_count,
    const uint8_t *text_bytes, uint64_t text_len,
    bool overlay,
    GlyphInst *out, uint32_t start, uint32_t cap,
    ClipRect *clips, uint32_t *clip_count, uint32_t clip_cap, uint32_t frame_clips,
    int32_t want_band
) {
    if (!t || !runs || !text_bytes || !out || want_band > (int32_t)UI_MAX_DRAW_BAND) return 0;
    Emit em = { .out = out, .n = start, .cap = cap };
    for (uint32_t i = 0; i < run_count; i++) {
        const TextRun *tr = &runs[i];
        if (((tr->align & UI_RUN_OVERLAY) != 0) != overlay) continue;
        if (want_band >= 0 && ui_run_band(tr) != (uint32_t)want_band) continue;
        // size_milli == 0 encodes a non-positive/NaN/Inf point size: draw zero pixels.
        if (tr->size_milli == 0u) continue;
        if (tr->byte_len == 0 || (uint64_t)tr->byte_off + (uint64_t)tr->byte_len > text_len) continue;
        if (!isfinite(tr->rect[0]) || !isfinite(tr->rect[1]) || !isfinite(tr->rect[2]) || !isfinite(tr->rect[3])) continue;
        if (!(tr->rect[2] > 1.0f) || !(tr->rect[3] > 1.0f) || tr->rgba[3] == 0) continue;

        // A run in motion is drawn TextRun.shift points from its rect.
        float shift_x = isfinite(tr->shift[0]) ? tr->shift[0] : 0.0f;
        float shift_y = isfinite(tr->shift[1]) ? tr->shift[1] : 0.0f;
        em.shift_x = shift_x * t->scale;
        em.shift_y = shift_y * t->scale;
        em.loose = isfinite(tr->loose) ? fminf(fmaxf(tr->loose, 0.0f), 1.0f) : 0.0f;

        bool clip_indexed = (tr->align & UI_RUN_CLIP_INDEX) != 0u;
        bool banded = (tr->align & (UI_RUN_BANDED | UI_RUN_CLIP_INDEX)) == (UI_RUN_BANDED | UI_RUN_CLIP_INDEX);
        ClipRect ref_clip = { { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f } };
        bool has_ref = false;
        // Glyphs are clipped to the run's rect, where it is drawn, cut by its clip when it has one.
        float cx = tr->rect[0] + shift_x, cy = tr->rect[1] + shift_y, cw = tr->rect[2], ch = tr->rect[3];
        if (clip_indexed) {
            uint32_t ref_ix = 0u;
            memcpy(&ref_ix, &tr->clip, sizeof(ref_ix));
            if (!(banded && ref_ix == UI_NO_CLIP)) {
                if (!clips || ref_ix >= frame_clips || ref_ix >= clip_cap) continue;
                ref_clip = clips[ref_ix];
                if (!isfinite(ref_clip.rect[0]) || !isfinite(ref_clip.rect[1]) ||
                    !isfinite(ref_clip.rect[2]) || !isfinite(ref_clip.rect[3])) continue;
                if (ref_clip.rect[0] != 0.0f || ref_clip.rect[1] != 0.0f || ref_clip.rect[2] != 0.0f || ref_clip.rect[3] != 0.0f) {
                    float x0 = fmaxf(cx, ref_clip.rect[0]), y0 = fmaxf(cy, ref_clip.rect[1]);
                    float x1 = fminf(cx + cw, ref_clip.rect[0] + ref_clip.rect[2]), y1 = fminf(cy + ch, ref_clip.rect[1] + ref_clip.rect[3]);
                    cx = x0; cy = y0; cw = fmaxf(0.0f, x1 - x0); ch = fmaxf(0.0f, y1 - y0);
                    has_ref = true;
                }
            }
        } else if (tr->clip[0] != 0.0f || tr->clip[1] != 0.0f || tr->clip[2] != 0.0f || tr->clip[3] != 0.0f) {
            if (!isfinite(tr->clip[0]) || !isfinite(tr->clip[1]) ||
                !isfinite(tr->clip[2]) || !isfinite(tr->clip[3])) continue;
            float x0 = fmaxf(cx, tr->clip[0]), y0 = fmaxf(cy, tr->clip[1]);
            float x1 = fminf(cx + cw, tr->clip[0] + tr->clip[2]), y1 = fminf(cy + ch, tr->clip[1] + tr->clip[3]);
            cx = x0; cy = y0; cw = fmaxf(0.0f, x1 - x0); ch = fmaxf(0.0f, y1 - y0);
        }
        if (!isfinite(cx) || !isfinite(cy) || !(cw > 0.5f) || !(ch > 0.5f)) continue;
        // Every text run requires a clip slot; fail closed (drop) when the clip table is full.
        if (!clips || !clip_count || *clip_count >= clip_cap) continue;
        SizedFont *fb = get_font(t, FALLBACK_SLOT, tr->size_milli);
        SizedFont *f = get_font(t, tr->face, tr->size_milli);
        if (!f) continue;
        uint32_t slot = (*clip_count)++;
        float clip_y = cy, clip_h = ch;
        uint32_t clip_ix = slot;
        bool has_fade_rect = clip_indexed
            ? (has_ref && ref_clip.rect[2] > 0.0f && ref_clip.rect[3] > 0.0f)
            : (tr->clip[2] > 0.0f && tr->clip[3] > 0.0f);
        if (isfinite(tr->fade_y) && tr->fade_y > 0.0f && has_fade_rect) {
            uint32_t feather = (uint32_t)lrintf(fminf(255.0f, tr->fade_y) * 64.0f) & 0x3FFFu;
            clip_ix |= feather << 16;
            clip_y = clip_indexed ? ref_clip.rect[1] : tr->clip[1];
            clip_h = clip_indexed ? ref_clip.rect[3] : tr->clip[3];
        }
        if (has_ref) {
            clips[slot] = ui_clip_intersect_aabb(ref_clip, cx, clip_y, cw, clip_h);
        } else {
            clips[slot] = (ClipRect){
                .rect = { cx, clip_y, cw, clip_h },
                .radii = { 0.0f, 0.0f, 0.0f, 0.0f },
            };
        }
        uint32_t pol = (tr->align & UI_RUN_ON_LIGHT) ? 1u : ((tr->align & UI_RUN_ON_DARK) ? 2u : 0u);
        em.clip_ix = clip_ix | (pol << 30);
        float a = (float)tr->rgba[3] / 255.0f;
        em.color = (blood_f16x4){
            (_Float16)(srgb_to_lin(tr->rgba[0]) * a), (_Float16)(srgb_to_lin(tr->rgba[1]) * a),
            (_Float16)(srgb_to_lin(tr->rgba[2]) * a), (_Float16)a,
        };
        // Making f may have evicted fb; the fallback is optional, so look it up once more.
        if (fb && !fb->used) fb = get_font(t, FALLBACK_SLOT, tr->size_milli);
        if (fb == f) fb = NULL;
        const uint8_t *s = text_bytes + tr->byte_off;
        float size_pt = (float)tr->size_milli / 16.0f;
        if ((tr->align & UI_RUN_TRIM_CAP) == 0u && tr->rect[3] > size_pt * 2.2f) emit_wrapped(t, &em, f, fb, s, tr->byte_len, tr);
        else emit_line(t, &em, f, fb, s, tr->byte_len, tr);
    }
    return em.n - start;
}

bool ui_text_advance(UiText *t, float scale, uint32_t face, uint16_t size_milli, const uint8_t *text, uint32_t len, float *px) {
    if (!t || scale != t->scale) return false;
    SizedFont *fb = get_font(t, FALLBACK_SLOT, size_milli);
    SizedFont *f = get_font(t, face, size_milli);
    if (!f) return false;
    if (fb && !fb->used) fb = get_font(t, FALLBACK_SLOT, size_milli);
    (void)shape(t, f, fb == f ? NULL : fb, text, len, px);
    return true;
}

bool ui_text_take_dirty(UiText *t, uint32_t *y0, uint32_t *y1) {
    if (!t || t->dirty_y1 <= t->dirty_y0) return false;
    *y0 = t->dirty_y0;
    *y1 = t->dirty_y1 > UI_ATLAS_DIM ? UI_ATLAS_DIM : t->dirty_y1;
    t->dirty_y0 = UI_ATLAS_DIM;
    t->dirty_y1 = 0;
    return true;
}

const uint8_t *ui_text_atlas(const UiText *t) {
    return t ? t->atlas : NULL;
}

// Matches ui.engine.size_pt_to_milli in pkg/ui/gpu/abi.blood for finite sizes; invalid/non-finite sizes return 0.
static uint16_t ft_size_milli(float size_pt) {
    if (!(size_pt > 0.0f) || !isfinite(size_pt)) return 0u;
    if (size_pt >= 4095.9375f) return 65535u;
    long long sm = llround((double)size_pt * 16.0);
    if (sm < 1) sm = 1;
    return (uint16_t)sm;
}

bool ui_text_font_metrics(UiText *t, float size_pt, uint32_t face, float out[4]) {
    if (!t || !out) return false;
    uint16_t sm = ft_size_milli(size_pt);
    if (sm == 0u) return false;
    // Clamp out-of-range face slots to 0 so face == UI_FACE_SLOTS never selects FALLBACK_SLOT.
    uint32_t slot = face < UI_FACE_SLOTS ? face : 0u;
    SizedFont *f = get_font(t, slot, sm);
    if (!f) return false;
    float sc = (isfinite(t->scale) && t->scale > 0.0f) ? t->scale : 1.0f;
    float asc = f->ascent_px / sc;
    float desc = fmaxf(f->descent_px / sc, 0.0f);
    float line = fmaxf(f->line_px / sc, asc + desc);
    float lead = fmaxf(line - asc - desc, 0.0f);
    float cap = fmaxf(f->cap_px / sc, 0.0f);
    if (!isfinite(asc) || !(asc > 0.0f) || !isfinite(desc) || !isfinite(lead) || !isfinite(cap)) {
        return false;
    }
    out[0] = asc;
    out[1] = desc;
    out[2] = lead;
    out[3] = cap;
    return true;
}

#else
#include <errno.h>

UiText *ui_text_create(float scale) {
    (void)scale;
    errno = ENOSYS;
    return NULL;
}

void ui_text_destroy(UiText *t) {
    (void)t;
}

void ui_text_set_scale(UiText *t, float scale) {
    (void)t; (void)scale;
}

void ui_text_begin_frame(UiText *t) {
    (void)t;
}

bool ui_text_register_face(UiText *t, uint32_t face, const uint8_t *spec, uint64_t spec_len, uint32_t weight) {
    (void)t; (void)face; (void)spec; (void)spec_len; (void)weight;
    errno = ENOSYS;
    return false;
}

uint32_t ui_text_shape(
    UiText *t,
    const TextRun *runs, uint32_t run_count,
    const uint8_t *text_bytes, uint64_t text_len,
    bool overlay,
    GlyphInst *out, uint32_t start, uint32_t cap,
    ClipRect *clips, uint32_t *clip_count, uint32_t clip_cap, uint32_t frame_clips
) {
    return ui_text_shape_band(t, runs, run_count, text_bytes, text_len, overlay,
        out, start, cap, clips, clip_count, clip_cap, frame_clips, -1);
}

uint32_t ui_text_shape_band(
    UiText *t,
    const TextRun *runs, uint32_t run_count,
    const uint8_t *text_bytes, uint64_t text_len,
    bool overlay,
    GlyphInst *out, uint32_t start, uint32_t cap,
    ClipRect *clips, uint32_t *clip_count, uint32_t clip_cap, uint32_t frame_clips,
    int32_t want_band
) {
    (void)t; (void)runs; (void)run_count; (void)text_bytes; (void)text_len;
    (void)overlay; (void)out; (void)start; (void)cap;
    (void)clips; (void)clip_count; (void)clip_cap; (void)frame_clips; (void)want_band;
    errno = ENOSYS;
    return 0;
}

bool ui_text_advance(UiText *t, float scale, uint32_t face, uint16_t size_milli, const uint8_t *text, uint32_t len, float *px) {
    (void)t; (void)scale; (void)face; (void)size_milli; (void)text; (void)len; (void)px;
    return false;
}

bool ui_text_take_dirty(UiText *t, uint32_t *y0, uint32_t *y1) {
    (void)t; (void)y0; (void)y1;
    errno = ENOSYS;
    return false;
}

const uint8_t *ui_text_atlas(const UiText *t) {
    (void)t;
    errno = ENOSYS;
    return NULL;
}

bool ui_text_font_metrics(UiText *t, float size_pt, uint32_t face, float out[4]) {
    (void)t; (void)size_pt; (void)face; (void)out;
    errno = ENOSYS;
    return false;
}
#endif
