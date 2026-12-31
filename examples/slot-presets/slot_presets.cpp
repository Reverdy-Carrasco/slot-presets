// slot presets: a preset for a whole slot: its sound (engine, envelope, effect, LFO, its sample) and its sequencer.
//
// The unit keeps presets of sounds; the sequencer is one for the eight slots. Here a preset holds both, in lists and
// folders of its own, in the unit's own browser.
//
//   shift + slot   the slot presets. While there is none for that side (synth, drum) the unit's list of sounds, as ever.
//   shift + T1     once there is one: the unit's sounds and its engines in one list. Blue an engine, ochre its sounds.
//   slot held      the unit's own popup and times; the slot goes into our folder "snapshot", as a sound goes into the unit's.
//   T1 held        the unit's own save of a sound, which the slot key gave up.
//
// Folders, names, lift and drop, delete: the browser's own keys and rules (a folder is renamed or deleted when empty).
//
// The sound is written and read by the base (op1f_sound_save, op1f_sound_load): the unit's own form of a sound, with its
// sample and what other packs keep on it. The sequencer lies beside it: its type, on or off, and the JSON the unit itself
// writes for it in user/op1.json.
//
// A sequencer a slot. Leaving a slot puts its sequencer aside, coming back brings it again, with what was changed, or none:
// a slot nobody gave a sequencer has it off, with nothing in it.
//
// Tapes. The unit's sounds stay when the tape changes; "tape recall" gives each tape its own. So what a slot plays is kept
// by tape, under an id that lies with the tape, and a slot takes the new tape's only when a sound is loaded onto it that
// nobody here asked for: the tape's own sound coming back. With no such pack nothing changes at a new tape.
//
// The computer. In the MTP mode a tape's folder also shows sequencers.json: what its slots play, all in one file, written as
// the folder is shown. One the computer brings waits under the tape's place, and is taken apart, under an id of its own,
// when that tape is loaded. A copy of a tape goes the same way.
//
// Threads. The browser's functions, the saves' popup (the unit's) and the switch of a sequencer run on the key thread; the
// files and the sequencers' data are the frame function's, on the display thread. Single words go between them.
#include "build_r6e_card.h"

typedef unsigned int u32;
typedef unsigned char u8;
typedef unsigned short u16;

extern "C" const Op1fCard op1f_card_slot_presets OP1F_NAMED("op1f_card_slot_presets");
static const char LOG[] = "op1f/slot_presets.cpp";
#define CARD (&op1f_card_slot_presets)

enum { NAME = 24, FNAME = 17, PRESETS = 400, FOLDERS = 64, ROWS = 192, SOUNDS_MOST = 1024, LONG = 32 };
enum { PATTERN, ENDLESS, TOMBOLA, FINGER, SKETCH, ARPEGGIO, HOLD, NATIVE };
enum { PLACE_SEQS = 2 };                                            // our folders: 0 the synth's, 1 the drum's, 2 the slots' sequencers

// The firmware's words.
#define W(a) (*(volatile u32*)(a))
#define B(a) (*(volatile u8*)(a))
struct FwText { u32 alloc; union { char in[16]; char* out; }; u32 length, room; };        // 28 bytes
struct FwChild { FwText name; u32 id; u32 factory; };                                    // 36 bytes
struct FwRow { FwText name; u32 id; u32 factory; u32 alloc; FwChild *begin, *end, *room; };  // 52 bytes
struct FwRows { u32 alloc; FwRow *begin, *end, *room; u32 more[4]; };
static_assert(sizeof(FwText) == 28 && sizeof(FwChild) == 36 && sizeof(FwRow) == 52, "the browser's rows");
struct Json { u32 w[4]; };

#define FN(type, address) ((type)(address))
typedef void (*V0)(); typedef u32 (*U0)(); typedef void (*VP)(void*); typedef void (*VPU)(void*, u32);
#define MODE_WORD W(0x84d21088u)
#define SIDE (MODE_WORD != 0u ? 1u : 0u)                            // 0 the synth, 1 the drum
#define SLOT(side) (W((side) ? 0x11904708u : 0x11904704u) & 7u)
#define LIST_FOR(side) W((side) ? 0x080188a4u : 0x0801b094u)        // which list a side's controller opened: 2 sounds, 3 engines
#define MODE() FN(U0, 0x8c0bcb44u)()
#define SHIFT() FN(U0, 0x8fc24ca4u)()
#define SEQ_NAME(type) FN(const char* (*)(u32), 0x8fca1d00u)(type)
#define SEQ_TYPE(text) FN(u32 (*)(FwText*), 0x8fca1d84u)(text)
#define SEQ_PICKED(side) W(0x84d1ccccu + (side) * 4u)
enum : u32 { OBSERVER = 0x08018c2cu, EDITS = 0x08018c30u, MODE_BROWSER = 8 };
enum : u32 { MANAGER = 0x08018d2cu, HELD = 0x849a8ca0u };           // HELD: the eight slot keys, a byte each; then the save's own words
#define SEQ_ON(side) B(MANAGER + ((side) ? 8u : 9u))
// The browser's controller: two knobs, a flag "one is chosen", a deletion waiting, the name being edited, the sound lifted.
enum : u32 { KNOB_ROWS = 0x78, KNOB_CHILD = 0x98, CHOSEN = 0x5a, DELETING = 0x5b, ENTRY = 0xc, EDITING = 0x4c, LIFTED = 0x5c };
#define KNOB_TOP(knob, top) FN(VPU, 0x8c0b68b0u)((void*)(knob), (top))
#define KNOB_SET(knob, to) FN(VPU, 0x8c0b6900u)((void*)(knob), (to))
#define LABELS(c, shift) FN(VPU, 0x8c0bef14u)((void*)(c), (shift))
#define BRIGHT(on) FN(void (*)(u32), 0x8c0bf408u)(on)
#define BROWSER() FN(void* (*)(), 0x8fc33000u)()
#define CURSOR(row, child) FN(void (*)(void*, u32, u32), 0x8fc31fd8u)(BROWSER(), (row), (child))
#define NOT_DELETING(c) FN(VPU, 0x8c0befceu)((void*)(c), 0)
#define TO_CHILD(c, text) FN(void (*)(u32, FwText*, u32), 0x8c0bf9f0u)((c), (text), 0)   // the cursor onto the child of that name
#define TO_ROW(c, text) FN(void (*)(u32, FwText*), 0x8c0bf8bcu)((c), (text))
#define CARRIED() FN(VP, 0x8fc31f48u)(BROWSER())                    // the browser's sign for a lift and a drop
#define MODE_SWITCH(mode) FN(void (*)(u32), 0x8c0bce20u)(mode)
#define KEY_THREAD_WAKE() FN(V0, 0x8c0b2530u)()
#define JSON_MAKE(j, kind) FN(VPU, 0x8c085ba8u)((j), (kind))
#define JSON_END(j) FN(VP, 0x8c0844e0u)(j)
#define JSON_HAS(j, k) FN(u32 (*)(const void*, const char*), 0x8c085068u)((j), (k))
#define JSON_AT(j, k) FN(void* (*)(void*, const char*), 0x8c085e84u)((j), (k))
#define JSON_SET(to, from) FN(void* (*)(void*, const void*), 0x8c0845b8u)((to), (from))
#define JSON_INT(j) FN(int (*)(const void*), 0x8c084840u)(j)
#define JSON_NUMBER(j, n) FN(void (*)(void*, int), 0x8c083b1cu)((j), (n))
#define JSON_TEXT(j, s) FN(void (*)(void*, const char*), 0x8c084430u)((j), (s))
#define JSON_PUSH(a, v) FN(void* (*)(void*, const void*), 0x8c085d54u)((a), (v))
#define JSON_SIZE(j) FN(u32 (*)(const void*), 0x8c084c22u)(j)
#define JSON_ITEM(j, n) FN(const void* (*)(const void*, u32), 0x8c084ee0u)((j), (n))
#define JSON_CHARS(j) FN(const char* (*)(const void*), 0x8c084748u)(j)
#define JSON_WRITE(path, j) FN(int (*)(const FwText*, const void*), 0x8c053168u)((path), (j))
#define JSON_FILE(path, j) FN(int (*)(const char*, void*), 0x8c0534d0u)((path), (j))
#define TEXT_MAKE(out, s) FN(void (*)(FwText*, const char*), 0x8c03e434u)((out), (s))
#define MAKE_FOLDERS(path) FN(int (*)(const char*), 0x8c05206cu)(path)          // each part before a slash
#define IS_FOLDER(path) FN(int (*)(const char*), 0x8c052054u)(path)
#define FILE_SIZE(path) FN(int (*)(const char*), 0x8c051f9cu)(path)
#define RENAME(from, to) FN(int (*)(const char*, const char*), 0x8c051f88u)((from), (to))
#define STORE_GET(group, key, j) FN(int (*)(u32, const char*, const char*, void*), 0x8d4f1b64u)(0, (group), (key), (j))
#define STORE_SET(group, key, j) FN(int (*)(u32, const char*, const char*, const void*), 0x8d4f2600u)(0, (group), (key), (j))
#define TYPE_OF_ROW(id, j) FN(int (*)(u32, const char*, u32, void*), 0x8d4f20ccu)(1, "seq_types", (id), (j))
#define NOTIFY(object) FN(VP, 0x8fca1ed2u)(object)
#define FREE(p) FN(VP, 0x8d4e63ccu)(p)
#define SAVED() FN(V0, 0x8fc63588u)()
#define SAVE_FULL(slot, synth) FN(void (*)(u32, u32), 0x8fc6355cu)((slot), (synth))
#define PRINT FN(int (*)(char*, u32, const char*, ...), 0x8c061d70u)
// The unit's sounds.
#define SOUND_ROWS(side) FN(const FwRows* (*)(), (side) ? 0x8d4fd05cu : 0x8d4fd070u)()
#define ENGINE_ROWS(side) FN(const FwRows* (*)(), (side) ? 0x8d4f7dbcu : 0x8d4f7c34u)()
#define ENGINE_OF(side, slot, found) FN(u32 (*)(u32, u32*), (side) ? 0x8d4f7ba2u : 0x8d4f7b82u)((slot), (found))
#define SOUND_OF(side, slot, found) FN(u32 (*)(u32, u32, u32*), 0x8d4fe8d4u)((side) == 0u, (slot), (found))
#define SOUNDS_READ(side) FN(void (*)(u32), 0x8d4fdb0au)((side) == 0u)

static const char* const OWN[NATIVE] = { "pattern", "endless", "tombola", "finger", "sketch", "arpeggio", "hold" };
static const char* const STORED[NATIVE][2] = { { "drumseq_synth", "drumseq_drum" }, { "endless_synth", "endless_drum" }, { 0, 0 },
    { "ok_synth", "ok_drum" }, { "sketch_synth", "sketch_drum" }, { "arpeggio_synth", "arpeggio_drum" }, { 0, 0 } };

// The folders and presets known. `name` and `folder` are what the owner sees, `disk` and `in` the file's: the frame
// function brings the disk in line. A place is taken by its `state`, written last.
enum { FREE_PLACE = 0, LIVE = 1, GONE = 2, NEW_ONE = 3 };
struct Folder { char name[FNAME], disk[FNAME]; u8 side; volatile u8 state; };
struct Preset { char name[NAME], disk[NAME]; u8 side, folder, in; volatile u8 state; };
static Folder folders[FOLDERS];
static Preset presets[PRESETS];
static volatile u32 loaded[16];                                     // the preset a slot plays, from 1, by side * 8 + slot
static volatile u32 scanned, changes;
static volatile u32 want[2], want_slot[2];                          // a preset to load, from 1, by side
static volatile u32 save_ask, save_place;                           // a slot to save, counted by the key thread
static volatile u32 claims;                                         // the slots the owner gave a sound himself, by our lists
static volatile u32 flush_ask;                                      // the COM key: the computer may be next, what plays goes into its file
static volatile u32 tape_write;                                     // the tape's file to be written: it holds a new id
static volatile u32 seq_missed;                                     // a switch that found the other side in play, one bit a side
static volatile u32 seq_ask, seq_side, seq_type, seq_on;            // a sequencer for the key thread to switch to

// The names slot_presets.s and the table of changes call these by.
extern "C" {
void slot_presets_slots(void*, u32) OP1F_NAMED("slot_presets_slots");
void slot_presets_sounds(void*, u32) OP1F_NAMED("slot_presets_sounds");
u32 slot_presets_tick() OP1F_NAMED("slot_presets_tick");
void slot_presets_save(u32) OP1F_NAMED("slot_presets_save");
void slot_presets_pick(void*, u32) OP1F_NAMED("slot_presets_pick");
void slot_presets_delete_folder(void*, FwText*) OP1F_NAMED("slot_presets_delete_folder");
void slot_presets_delete(void*, u32) OP1F_NAMED("slot_presets_delete");
u32 slot_presets_key(u32, const u32*) OP1F_NAMED("slot_presets_key");
u32 slot_presets_shift_key(u32, const u32*) OP1F_NAMED("slot_presets_shift_key");
void slot_presets_turn(u32, u32, int) OP1F_NAMED("slot_presets_turn");
extern const void* const slot_presets_observer_table[] OP1F_NAMED("slot_presets_observer_table");
extern u32 slot_presets_real OP1F_NAMED("slot_presets_real");          // the unit's own observer, for the functions passed on
// The rooms the loader fills with the instructions our jumps displace: the firmware's functions, whole.
extern const u8 slot_presets_room_slots[2][16] OP1F_NAMED("slot_presets_room_slots");
extern const u8 slot_presets_room_sounds[2][16] OP1F_NAMED("slot_presets_room_sounds");
extern const u8 slot_presets_room_tick[] OP1F_NAMED("slot_presets_room_tick");
extern const u8 slot_presets_room_save[] OP1F_NAMED("slot_presets_room_save");
}
u32 slot_presets_real;

static u32 length(const char* s) { u32 n = 0; while (s[n]) ++n; return n; }
static bool same(const char* a, const char* b) { while (*a && *a == *b) { ++a; ++b; } return *a == *b; }
static bool before(const char* a, const char* b) { while (*a && *a == *b) { ++a; ++b; } return (u8)*a < (u8)*b; }
static u32 put(char* out, u32 at, u32 room, const char* s) { while (*s && at + 1 < room) out[at++] = *s++; out[at] = 0; return at; }
static void copy(void* to, const void* from, u32 bytes) { u32* a = (u32*)to; const u32* b = (const u32*)from; for (u32 n = bytes >> 2; n != 0u; --n) *a++ = *b++; }
static const char* chars(const FwText* t) { return t->room >= 16u ? t->out : t->in; }
static void end_text(FwText* text) { if (text->room >= 16u) FREE(text->out); text->room = 0; }
static void empty_text(FwText* t) { t->alloc = 0; t->in[0] = 0; t->length = 0; t->room = 15; }

static int find_folder(u32 side, const char* name) {
    for (u32 i = 0; i < (u32)FOLDERS; ++i) if (folders[i].state != FREE_PLACE && folders[i].state != GONE && folders[i].side == side && same(folders[i].name, name)) return (int)i;
    return -1;
}
static int add_folder(u32 side, const char* name, u32 state) {
    int at = find_folder(side, name);
    if (at >= 0) return at;
    for (u32 i = 0; i < (u32)FOLDERS; ++i) if (folders[i].state != FREE_PLACE && folders[i].side == side && same(folders[i].disk, name)) return -1;   // going away, or not renamed yet
    for (u32 i = 0; i < (u32)FOLDERS; ++i) if (folders[i].state == FREE_PLACE) {
        put(folders[i].name, 0, FNAME, name);
        put(folders[i].disk, 0, FNAME, name);
        folders[i].side = (u8)side;
        folders[i].state = (u8)state;
        return (int)i;
    }
    return -1;
}
static u32 many(u32 side) {
    u32 n = 0;
    for (u32 p = 0; p < (u32)PRESETS; ++p) if (presets[p].state == LIVE && presets[p].side == side) ++n;
    return n;
}

// ---- The lists, on the key thread -----------------------------------------------------------------------------------

struct Observer { const void* const* table; u32 mode, more[2]; };
static Observer observer;
static FwRows rows;
static FwRow row[ROWS];
static FwChild child[PRESETS];
static u8 row_folder[ROWS];                                         // our folder behind a row
static u32 row_engine[ROWS];                                        // the engine behind a row of the sounds' list; NO_ENGINE a folder
static char row_long[ROWS][LONG];
struct Pool { FwChild child[SOUNDS_MOST]; char name[SOUNDS_MOST][LONG]; u32 sound[SOUNDS_MOST]; };   // the sounds' list; its memory is asked of the base
static Pool* pool;
enum { NO_LIST, SLOTS, SOUNDS };
static u32 list, list_side, list_slot;
enum : u32 { NONE = 0xffffffffu, NO_ENGINE = 0xffffffffu, A_CHILD = 0x10000u, AN_ENGINE = 0x20000u };
enum { NOT_TURNING, ROW_TURNING, CHILD_TURNING };
static u32 turning;
static int push;                                                    // the second knob's steps while no sound of an engine is chosen, or against the first
static u32 lifted;                                                  // a slot preset lifted, from 1

typedef void (*OpenFn)(const FwRows*, u32, void*, u32, u32);
#define OPEN FN(OpenFn, 0x8c0bf94cu)
#define CONTROLLER() FN(u32 (*)(), 0x8c0be6c0u)()
static bool ours() { return W(OBSERVER) == (u32)&observer; }
static u32 knob_at(u32 knob) { return FN(u32 (*)(u32, u32), 0x0402058cu)(W(knob + 0x10), W(knob + 0xc)); }  // the ROM's divide
static u32 row_at(u32 c) { return knob_at(c + KNOB_ROWS); }
static u32 child_at(u32 c) { return knob_at(c + KNOB_CHILD); }
static u32 children(const FwRow* r) { u32 n = 0; for (const FwChild* p = r->begin; p != r->end; ++p) ++n; return n; }
static u32 rows_in(const FwRows* r) { u32 n = 0; for (const FwRow* p = r->begin; p != r->end; ++p) ++n; return n; }

// A name in a row: the browser only reads its rows, so a long one may stand in memory of ours.
static void write_name(FwText* t, const char* name, char* far) {
    u32 n = length(name);
    t->alloc = 0;
    if (n < 16u) { put(t->in, 0, 16, name); t->room = 15; t->length = n; return; }
    if (far != 0) { t->length = put(far, 0, LONG, name); t->out = far; } else { t->length = n; t->out = (char*)name; }
    t->room = 31;
}
static void put_child(FwChild* c, u32 p) { write_name(&c->name, presets[p].name, 0); c->id = (u32)A_CHILD | p; c->factory = 0; }

static void build_slots() {                                         // our folders by name, each with its presets by name
    u32 n = 0;
    u8 order[FOLDERS];
    for (u32 i = 0; i < (u32)FOLDERS; ++i) if ((folders[i].state == LIVE || folders[i].state == NEW_ONE) && folders[i].side == list_side) {
        u32 at = n++;
        for (; at != 0u && before(folders[i].name, folders[order[at - 1u]].name); --at) order[at] = order[at - 1u];
        order[at] = (u8)i;
    }
    FwChild* free = child;
    for (u32 r = 0; r < n; ++r) {
        u32 f = order[r];
        row_folder[r] = (u8)f;
        row_engine[r] = NO_ENGINE;
        write_name(&row[r].name, folders[f].name, row_long[r]);
        row[r].id = NONE; row[r].factory = 0; row[r].alloc = 0;
        FwChild* from = free;
        for (u32 p = 0; p < (u32)PRESETS; ++p) if (presets[p].state == LIVE && presets[p].folder == f) {
            FwChild* at = free++;
            for (; at != from && before(presets[p].name, presets[(at - 1)->id & 0xffffu].name); --at) put_child(at, (at - 1)->id & 0xffffu);
            put_child(at, p);
        }
        row[r].begin = from; row[r].end = row[r].room = free;
    }
    rows.alloc = 0; rows.begin = row; rows.end = rows.room = row + n;
}

// The unit's folders of sounds and its engines in one list by name: an engine's row holds the sounds of the folder of its name.
static bool build_sounds() {
    const FwRows* sounds = SOUND_ROWS(list_side);
    const FwRows* engines = ENGINE_ROWS(list_side);
    if (pool == 0 || rows_in(sounds) + rows_in(engines) > (u32)ROWS) return false;
    u32 n = 0, k = 0;
    for (const FwRow* s = sounds->begin; s != sounds->end; ++s, ++n) {
        FwRow* r = &row[n];
        write_name(&r->name, chars(&s->name), row_long[n]);
        r->id = NONE; r->factory = s->factory; r->alloc = 0; r->begin = &pool->child[k];
        row_engine[n] = NO_ENGINE;
        for (const FwChild* c = s->begin; c != s->end; ++c, ++k) {
            if (k == (u32)SOUNDS_MOST) return false;
            write_name(&pool->child[k].name, chars(&c->name), pool->name[k]);
            pool->child[k].id = (u32)A_CHILD | k;
            pool->child[k].factory = c->factory;
            pool->sound[k] = c->id;
        }
        r->end = r->room = &pool->child[k];
    }
    for (const FwRow* e = engines->begin; e != engines->end; ++e) {
        if (e->id == NONE) continue;                                // a folder of sounds the unit lists there too
        u32 at = 0;
        while (at < n && !same(chars(&row[at].name), chars(&e->name))) ++at;
        if (at == n) {                                              // put in its place by name
            for (at = n++; at != 0u && before(chars(&e->name), chars(&row[at - 1u].name)); --at) {
                copy(&row[at], &row[at - 1u], sizeof(FwRow));
                row_engine[at] = row_engine[at - 1u];
                if (row[at].name.room >= 16u) write_name(&row[at].name, row[at - 1u].name.out, row_long[at]);
            }
            write_name(&row[at].name, chars(&e->name), row_long[at]);
            row[at].factory = 1; row[at].alloc = 0;
            row[at].begin = row[at].end = row[at].room = &pool->child[k];
        }
        row[at].id = (u32)AN_ENGINE | e->id;
        row_engine[at] = e->id;
    }
    rows.alloc = 0; rows.begin = row; rows.end = rows.room = row + n;
    return n != 0u;
}
static bool build() { if (list == (u32)SOUNDS) return build_sounds(); build_slots(); return true; }

static bool on_engine(u32 c) { return list == (u32)SOUNDS && row_engine[row_at(c)] != NO_ENGINE; }

// What the browser shows on an engine's row: bright when a sound of it is chosen, or where there is none to choose.
static void show(u32 c) {
    u32 r = row_at(c), n = children(&row[r]);
    CURSOR(r, child_at(c));
    BRIGHT(B(c + CHOSEN) != 0u || n == 0u ? 1u : 0u);
    W(EDITS) = B(c + CHOSEN) != 0u && n != 0u ? 2u : 4u;             // NAME and DEL only for a sound that is chosen
    LABELS(c, SHIFT());
}
static void land(u32 c) {                                           // on an engine's row: the engine itself, none of its sounds
    u32 n = children(&row[row_at(c)]);
    KNOB_TOP(c + KNOB_CHILD, n != 0u ? n - 1u : 0u);
    KNOB_SET(c + KNOB_CHILD, 0);
    B(c + CHOSEN) = n == 0u;
    push = 0;
    show(c);
}

// After a change of the sounds' list: the words under it for the row the cursor stands on now.
static void settle(u32 c) {
    if (list != (u32)SOUNDS) return;
    if (on_engine(c)) { if (children(&row[row_at(c)]) == 0u) B(c + CHOSEN) = 1; show(c); return; }
    B(c + CHOSEN) = 1;
    W(EDITS) = 2;
    LABELS(c, SHIFT());
}

// The controller's table, with our three functions in it. Taken once, at our first list: whatever stands there then (the
// unit's functions, or another pack's before them) is what ours pass on to, and stays behind ours.
typedef u32 (*KeyFn)(u32, const u32*);
typedef void (*TurnFn)(u32, u32, int);
static u32 table[18];
static KeyFn unit_key, unit_shift_key;
static TurnFn unit_turn;
static void take_table(u32 c) {
    if (table[2] != 0u) return;
    u32 from = W(c);
    for (u32 i = 0; i < 18u; ++i) table[i] = W(from - 8u + i * 4u);
    unit_key = (KeyFn)table[2 + 3]; unit_shift_key = (KeyFn)table[2 + 4]; unit_turn = (TurnFn)table[2 + 6];
    table[2 + 3] = (u32)&slot_presets_key; table[2 + 4] = (u32)&slot_presets_shift_key; table[2 + 6] = (u32)&slot_presets_turn;
    W(c) = (u32)&table[2];
}
static void open_list(void* real, u32 cursor, u32 found) {
    slot_presets_real = (u32)real;
    copy(&observer, real, sizeof observer);                         // the controller's own words, such as the mode to go back to
    observer.table = slot_presets_observer_table;
    take_table(CONTROLLER());
    turning = NOT_TURNING;
    push = 0;
    OPEN(&rows, cursor, &observer, 2, found);                       // 2: a list whose names are the owner's
}
static void head_of_list(u32 side, u32 slot) {                      // the sign and the number at the left
    LIST_FOR(side) = 2;
    FN(void (*)(void*, u32, u32), 0x8fc32088u)(BROWSER(), side ? 0x8400ea94u : 0x8401388cu, slot);
}

// The unit's own list, opened while there is no slot preset on that side: its observer gets a copy of its table with our
// pick before the unit's, so that a sound picked there counts as the owner's, not as one a tape brought.
static u32 watched[2][25], watched_pick[2], watched_slot[2];
static void watched_picked(u32 side, void* real, u32 id) {
    if (watched_slot[side] < 8u) claims = claims | 1u << (side * 8u + watched_slot[side]);
    FN(VPU, watched_pick[side])(real, id);
}
static void watched_synth(void* real, u32 id) { watched_picked(0, real, id); }
static void watched_drum(void* real, u32 id) { watched_picked(1, real, id); }
static void watch(void* real, u32 side, u32 slot) {
    watched_slot[side] = slot;
    u32 mine = (u32)&watched[side][2];
    if (W((u32)real) == mine) return;
    for (u32 i = 0; i < 25u; ++i) watched[side][i] = W(W((u32)real) - 8u + i * 4u);
    watched_pick[side] = watched[side][2 + 10];
    watched[side][2 + 10] = side ? (u32)&watched_drum : (u32)&watched_synth;
    W((u32)real) = mine;
}

// shift + a slot.
extern "C" void slot_presets_slots(void* real, u32 slot) {
    u32 side = SIDE;
    watch(real, side, slot);
    if (!scanned || slot > 7u || many(side) == 0u) { FN(VPU, slot_presets_room_slots[side])(real, slot); return; }
    list = SLOTS; list_side = side; list_slot = slot;
    build_slots();
    head_of_list(side, slot);
    u32 p = loaded[side * 8u + slot];
    open_list(real, p != 0u ? (u32)A_CHILD | (p - 1u) : 0u, p != 0u);
}

// shift + T1.
extern "C" void slot_presets_sounds(void* real, u32 slot) {
    u32 side = SIDE;
    if (ours() && MODE() == MODE_BROWSER) return;
    watch(real, side, slot);
    if (!scanned || slot > 7u || many(side) == 0u) { FN(VPU, slot_presets_room_sounds[side])(real, slot); return; }
    list = SOUNDS; list_side = side; list_slot = slot;
    if (!build_sounds()) { FN(VPU, slot_presets_room_sounds[side])(real, slot); return; }
    head_of_list(side, slot);
    u32 found = 0, id = SOUND_OF(side, slot, &found) , cursor = 0;
    found &= 0xffu;
    if (found) {
        const FwChild* end = row[rows_in(&rows) - 1u].end;
        u32 k = 0;
        for (const FwChild* p = pool->child; p < end; ++p, ++k) if (pool->sound[k] == id) { cursor = (u32)A_CHILD | k; break; }
        if (cursor == 0u) found = 0;
    }
    if (!found) {
        u32 there = 0, engine = ENGINE_OF(side, slot, &there);
        for (u32 r = 0; r < rows_in(&rows); ++r) if ((there & 0xffu) && row_engine[r] == engine) cursor = row[r].id;
    }
    open_list(real, cursor, found);
    u32 c = CONTROLLER();
    if (!found && on_engine(c)) land(c);
}

// ---- What is picked, deleted, named, carried ------------------------------------------------------------------------

static void sketch_rests() {                                        // as the unit does before each sound it puts on a slot
    if (FN(U0, 0x8fc97818u)() == (u32)SKETCH) { FN(V0, 0x8fc96028u)(); FN(V0, 0x8fc95ee8u)(); }
}
static void unit_pick(u32 which, u32 id) {                          // the unit's own pick, from its list of sounds (2) or engines (3)
    claims = claims | 1u << (list_side * 8u + list_slot);
    LIST_FOR(list_side) = which;
    FN(VPU, W(W(slot_presets_real) + 0x28))((void*)slot_presets_real, id);
    LIST_FOR(list_side) = 2;
}
static void pick_child(u32 c) {
    FwRow* r = &row[row_at(c)];
    u32 at = child_at(c);
    if (at < children(r)) unit_pick(2, pool->sound[(r->begin + at)->id & 0xffffu]);
}
extern "C" void slot_presets_pick(void*, u32 id) {
    u32 c = CONTROLLER();
    if (list == (u32)SOUNDS) {
        if (!on_engine(c)) { if (id != NONE) pick_child(c); }
        else if (turning == (u32)ROW_TURNING) unit_pick(3, row_engine[row_at(c)]);
        else if (turning == (u32)CHILD_TURNING) pick_child(c);
        return;
    }
    if (id == NONE) return;                                         // an empty folder
    sketch_rests();
    loaded[list_side * 8u + list_slot] = (id & 0xffffu) + 1u;
    want_slot[list_side] = list_slot;
    want[list_side] = (id & 0xffffu) + 1u;
}

extern "C" void slot_presets_delete(void*, u32) {
    u32 c = CONTROLLER();
    FwRow* r = &row[row_at(c)];
    u32 at = child_at(c);
    if (at >= children(r)) return;
    u32 which = (r->begin + at)->id & 0xffffu;
    if (list == (u32)SOUNDS) {
        FN(VPU, W(W(slot_presets_real) + 0x34))((void*)slot_presets_real, pool->sound[which]);
        build();
        if (on_engine(c)) B(c + CHOSEN) = 0;
        return;
    }
    FwText text;
    write_name(&text, presets[which].name, 0);
    presets[which].state = GONE;
    for (u32 i = 0; i < 16u; ++i) if (loaded[i] == which + 1u) loaded[i] = 0;
    if (want[list_side] == which + 1u) want[list_side] = 0;
    if (lifted == which + 1u) lifted = 0;
    changes = changes + 1;
    build();
    FN(void (*)(u32, FwText*), 0x8fc60014u)(list_side ? 1u : 2u, &text);   // the unit's own notice of a sound deleted
}
extern "C" void slot_presets_delete_folder(void*, FwText* text) {
    if (list == (u32)SOUNDS) { FN(void (*)(void*, FwText*), W(W(slot_presets_real) + 0x30))((void*)slot_presets_real, text); build(); return; }
    u32 f = row_folder[row_at(CONTROLLER())];
    folders[f].state = GONE;
    changes = changes + 1;
    build();
    FN(void (*)(u32, FwText*), 0x8fc60014u)(list_side ? 1u : 2u, text);
}

// A folder's name by the disk's rule for a sub folder: a-z 0-9 _ -, sixteen at most.
static void folder_name(char* out, const char* typed) {
    u32 n = 0;
    for (; *typed && n < (u32)FNAME - 1u; ++typed) {
        char k = *typed;
        if (k >= 'A' && k <= 'Z') k = (char)(k + 32);
        if (k == ' ' || k == '#' || k == '.') k = '_';
        if ((k >= 'a' && k <= 'z') || (k >= '0' && k <= '9') || k == '_' || k == '-') out[n++] = k;
    }
    out[n] = 0;
}
static bool taken_in(u32 folder, const char* name, u32 but) {
    for (u32 p = 0; p < (u32)PRESETS; ++p) if (p != but && presets[p].state == LIVE && presets[p].folder == folder && same(presets[p].name, name)) return true;
    return false;
}
static void renamed(u32 c, bool folder) {
    FwText text;
    FN(void (*)(FwText*, u32), 0x8c0bd220u)(&text, c + ENTRY);       // the text typed, its last spaces off
    u32 r = row_at(c), at = child_at(c);
    if (list == (u32)SOUNDS) {
        if (folder) {
            char old[64];
            put(old, 0, sizeof old, chars(&row[r].name));
            FN(void (*)(u32, const char*, const char*), 0x8d4fe3dcu)(list_side == 0u, old, chars(&text));
            build();
            TO_ROW(c, &text);
        } else if (at < children(&row[r])) {
            FN(void (*)(u32, u32, FwText*), 0x8d4ff18cu)(list_side == 0u, pool->sound[(row[r].begin + at)->id & 0xffffu], &text);
            build();
            TO_CHILD(c, &text);
        }
    } else if (folder) {
        char name[FNAME];
        folder_name(name, chars(&text));
        bool clash = !name[0];
        for (u32 i = 0; i < (u32)FOLDERS; ++i)
            if (i != row_folder[r] && folders[i].state != FREE_PLACE && folders[i].side == list_side && (same(folders[i].name, name) || same(folders[i].disk, name))) clash = true;
        if (!clash) {
            put(folders[row_folder[r]].name, 0, FNAME, name);
            changes = changes + 1;
            build();
            FwText now;
            char far[LONG];
            write_name(&now, name, far);
            TO_ROW(c, &now);
        }
    } else if (at < children(&row[r])) {
        u32 p = (row[r].begin + at)->id & 0xffffu;
        char name[NAME];
        put(name, 0, NAME, chars(&text));
        for (u32 i = 0; name[i]; ++i) if (name[i] == '/' || name[i] < ' ' || name[i] > '~') name[i] = '-';
        if (name[0] && name[0] != '.' && !taken_in(presets[p].folder, name, p)) {
            put(presets[p].name, 0, NAME, name);
            changes = changes + 1;
            build();
            FwText now;
            char far[LONG];
            write_name(&now, name, far);
            TO_CHILD(c, &now);
        }
    }
    end_text(&text);
}
// The browser's own handling of a name (0x8c0bfb70) with our writes behind it: the same text entry, the same rules.
static u32 name_key(u32 c, u32 key) {
    if (!FN(u32 (*)(u32), 0x8c0bec14u)(c)) return 0;                // a row whose names are not the owner's
    void* browser = BROWSER();
    u32 folder = FN(u32 (*)(u32), 0x8c0bece0u)(c);                  // empty: its own name is the one edited
    W(c + 0x50u) = folder ? 0x21u : 0x78u;
    FN(VPU, 0x8c0bd1e8u)((void*)(c + ENTRY), FN(u32 (*)(void*), folder ? 0x8fc32122u : 0x8fc32158u)(browser));
    switch (FN(u32 (*)(u32, u32), 0x8c0bd7d4u)(c + ENTRY, key)) {
    case 0: {
        FwText text;
        FN(void (*)(FwText*, u32), folder ? 0x8c0beb6cu : 0x8c0beb04u)(&text, c);
        FN(void (*)(u32, FwText*), 0x8c0bd6bcu)(c + ENTRY, &text);
        end_text(&text);
        W(c + 0x54u) = c + 8u;
        FN(void (*)(void*, u32, u32), 0x8fc31facu)(browser, 1, folder);
        B(c + 0x58u) = (u8)folder;
        return 1; }
    case 1:
        folder = B(c + 0x58u);
        renamed(c, folder != 0u);
        FN(void (*)(void*, u32, u32), 0x8fc31facu)(browser, 0, folder);
        settle(c);
        return 1;
    case 2: FN(void (*)(void*, u32, u32), 0x8fc31facu)(browser, 0, 0); return 1;
    case 3: return 1;
    }
    return 0;
}

static void drop(u32 c) {
    u32 r = row_at(c);
    if (list == (u32)SOUNDS) {
        FwText* held = (FwText*)(c + LIFTED);
        if (held->length == 0u || (row[r].factory & 1u)) return;
        FwText out;
        empty_text(&out);
        FN(void (*)(FwText*, u32, FwText*, FwRow*), 0x8d4ff4c8u)(&out, list_side == 0u, held, &row[r]);
        held->length = 0;
        if (held->room >= 16u) held->out[0] = 0; else held->in[0] = 0;
        if (out.length != 0u) { build(); TO_CHILD(c, &out); CARRIED(); }
        end_text(&out);
        return;
    }
    if (lifted == 0u) return;
    u32 p = lifted - 1u, f = row_folder[r];
    lifted = 0;
    if (presets[p].state != LIVE || presets[p].side != list_side || presets[p].folder == f || taken_in(f, presets[p].name, p)) return;
    presets[p].folder = (u8)f;
    changes = changes + 1;
    build();
    FwText now;
    write_name(&now, presets[p].name, 0);
    TO_CHILD(c, &now);
    CARRIED();
}
static void create(u32 c) {                                         // "user", then "user1" and on, as the unit names them
    char name[FNAME], path[64];
    for (u32 n = 0; n < 100u; ++n) {
        if (n == 0u) put(name, 0, FNAME, "user"); else PRINT(name, FNAME, "user%i", n);
        if (list == (u32)SOUNDS) {
            u32 at = put(path, 0, sizeof path, list_side ? "user/drum_presets/" : "user/synth_presets/");
            at = put(path, at, sizeof path, name);
            if (IS_FOLDER(path)) continue;
            put(path, at, sizeof path, "/");
            if (!MAKE_FOLDERS(path)) return;
            SOUNDS_READ(list_side);
        } else {
            if (find_folder(list_side, name) >= 0) continue;
            if (add_folder(list_side, name, NEW_ONE) < 0) { bool full = true; for (u32 i = 0; i < (u32)FOLDERS; ++i) if (folders[i].state == FREE_PLACE) full = false; if (full) return; continue; }
            changes = changes + 1;
        }
        build();
        FwText now;
        write_name(&now, name, 0);
        TO_ROW(c, &now);
        settle(c);
        return;
    }
}

extern "C" u32 slot_presets_key(u32 c, const u32* record) {
    if (!ours()) return unit_key(c, record);
    u32 key = record[0];
    if (list == (u32)SLOTS && key == 9u && B(c + DELETING) != 0u && rows_in(&rows) == 1u && row[0].begin == row[0].end) {
        // The last folder goes: a list of nothing the browser cannot show. Out of it, as a mode key goes.
        FwText text;
        char far[LONG];
        write_name(&text, folders[row_folder[0]].name, far);
        NOT_DELETING(c);
        folders[row_folder[0]].state = GONE;
        changes = changes + 1;
        FN(void (*)(u32, FwText*), 0x8fc60014u)(list_side ? 1u : 2u, &text);
        MODE_SWITCH(observer.mode);
        return 1;
    }
    if (name_key(c, key)) return 1;
    if (key == 10u && list == (u32)SLOTS) {
        FwRow* r = &row[row_at(c)];
        u32 at = child_at(c);
        if (at < children(r)) { lifted = ((r->begin + at)->id & 0xffffu) + 1u; CARRIED(); }
        return 1;
    }
    if (key == 11u) { drop(c); settle(c); return 1; }
    u32 answer = unit_key(c, record);
    if (ours() && MODE() == MODE_BROWSER && B(c + EDITING) == 0u) settle(c);
    return answer;
}
extern "C" u32 slot_presets_shift_key(u32 c, const u32* record) {
    if (!ours() || record[0] != 6u) return unit_shift_key(c, record);
    create(c);
    return 1;
}
extern "C" void slot_presets_turn(u32 c, u32 knob, int turn) {
    if (!ours() || B(c + EDITING) != 0u) { unit_turn(c, knob, turn); return; }
    if (B(c + DELETING) != 0u) NOT_DELETING(c);                     // a deletion not confirmed was for the one left now
    u32 r = row_at(c);
    if (list == (u32)SLOTS) { unit_turn(c, knob, turn); if (row_at(c) != r) B(c + CHOSEN) = 1; return; }   // its first preset is loaded: chosen, then
    if (knob == 0u) {
        turning = ROW_TURNING;
        unit_turn(c, knob, turn);
        turning = NOT_TURNING;
        if (row_at(c) == r) return;
        if (on_engine(c)) land(c);
        else settle(c);
        return;
    }
    if (!on_engine(c)) { unit_turn(c, knob, turn); return; }
    if (children(&row[r]) == 0u) return;
    int steps = (int)(short)turn >> 10;
    if (B(c + CHOSEN) == 0u) {                                      // none chosen yet: a row's worth of steps takes the first
        push = push + steps < 0 ? 0 : push + steps;
        if (push < 4) return;
        push = 0;
        KNOB_SET(c + KNOB_CHILD, child_at(c));
        B(c + CHOSEN) = 1;
        pick_child(c);
        show(c);
    } else if (steps < 0 && W(c + KNOB_CHILD + 0x10) == 0u) {       // against the first: back to the engine itself
        push -= steps;
        if (push < 4) return;
        push = 0;
        B(c + CHOSEN) = 0;
        unit_pick(3, row_engine[r]);
        show(c);
    } else {
        push = 0;
        turning = CHILD_TURNING;
        unit_turn(c, knob, turn);
        turning = NOT_TURNING;
    }
}

// ---- The keys held, on the key thread -------------------------------------------------------------------------------
//
// The unit counts a slot key held at every pass of its key loop: the popup SAVING, then its save (0x8c0cdebc). A slot's
// goes to us. T1 held is told to that count as the key of the slot in play, and its save goes on to the unit's own.
static volatile u32 t1_held;
static u32 t1_told;                                                 // the slot told for T1, from 1
// A slot change is met by the frame function, which first writes the sequencer left: until then that one would go on, on the
// new slot. So as a slot's key goes down the word its player asks at every step is cleared (the key may come on the audio
// thread: no call). The key loop's next pass switches it off as the unit does, or, where the new slot has the same type and
// a note held goes on, lets it play again once the new slot's is there.
#define SEQ_PLAYS(side) B((side) ? 0x84d1ccc8u : 0x84d1ccc9u)
static volatile u32 live_slot[2];                                   // the slot whose sequencer the unit plays, from 1; 0 not known yet
static volatile u32 muted[2];                                       // switched off here: whether it was on is in kept.on
static volatile u32 hushed[2];                                      // the word cleared, the rest to come
enum { KIND_OFF = 0xff };
static volatile u8 kinds[16];                                       // a slot's sequencer as last left: its type from 1, off, 0 not known
static bool leaves(u32 side, u32 slot) { return slot < 8u && live_slot[side] != 0u && live_slot[side] != slot + 1u && SEQ_ON(side) != 0u; }
static void mute() {
    if (MODE_WORD > 1u) return;
    u32 side = SIDE, slot = SLOT(side);
    if (leaves(side, slot)) {
        if (seq_ask != 0u) return;
        if (kinds[side * 8u + slot] == (u8)(SEQ_PICKED(side) + 1u)) { hushed[side] = 1; SEQ_PLAYS(side) = 0; return; }
        muted[side] = 1;                                            // first: the frame function asks it after SEQ_ON
        FN(VPU, 0x8c0c11b8u)((void*)MANAGER, 0);
        hushed[side] = 0;
    } else if (hushed[side] != 0u && seq_ask == 0u) { hushed[side] = 0; SEQ_PLAYS(side) = SEQ_ON(side); }   // the new slot's is there, or the slot did not change
}
extern "C" int slot_presets_input(const Op1fInput* e) OP1F_NAMED("slot_presets_input");
extern "C" int slot_presets_input(const Op1fInput* e) {
    if (e->what == (u32)OP1F_DOWN && (e->mode <= 1u || e->mode == 7u) && MODE_WORD <= 1u && seq_ask == 0u) {
        u32 side = SIDE, slot = e->key >= 45u && e->key <= 47u ? e->key - 45u : e->key >= 16u && e->key <= 20u ? e->key - 13u : 8u;
        if (leaves(side, slot)) { hushed[side] = 1; SEQ_PLAYS(side) = 0; return 0; }
    }
    if (e->what == (u32)OP1F_DOWN && e->key == 44u) { flush_ask = 1; return 0; }
    if (e->key != 6u || e->what == (u32)OP1F_TURN) return 0;
    if (e->what == (u32)OP1F_DOWN && e->mode <= 1u) { t1_held = 1; return OP1F_SEEN; }
    t1_held = 0;
    return e->what == (u32)OP1F_UP ? 1 : 0;
}
static u32 row_of_type(const char* name) {                          // a sequencer's number in the unit's catalogue, for its list's cursor
    u32 found = NONE;
    for (u32 id = 0; id < 40u && found == NONE; ++id) {
        Json j;
        JSON_MAKE(&j, 0);
        if (TYPE_OF_ROW(id, &j) && JSON_HAS(&j, "type") && same(JSON_CHARS(JSON_AT(&j, "type")), name)) found = id;
        JSON_END(&j);
    }
    return found;
}
extern "C" u32 slot_presets_tick() {
    bool on = t1_held != 0u && MODE() <= 1u && !SHIFT();
    if (on && t1_told == 0u) { u32 slot = SLOT(SIDE); B(HELD + slot) = 1; t1_told = slot + 1u; }
    if (!on && t1_told != 0u) { B(HELD + t1_told - 1u) = 0; t1_told = 0; }
    if (tape_write != 0u) { tape_write = 0; NOTIFY((void*)FN(U0, 0x8c0c1dd0u)()); }
    if (seq_ask != 0u) {
        if (SIDE == seq_side) {
            u32 side = seq_side, type = seq_type;
            if (SEQ_PICKED(side) != type) {
                if (SEQ_PICKED(side) == (u32)SKETCH) sketch_rests();
                u32 id = row_of_type(SEQ_NAME(type));
                if (id != NONE) W(0x8401010cu + side * 4u) = id;
                FN(VPU, 0x8c0c14c4u)((void*)MANAGER, type);
            }
            if ((SEQ_ON(side) != 0u) != (seq_on != 0u)) FN(VPU, 0x8c0c11b8u)((void*)MANAGER, seq_on);
        } else seq_missed = seq_missed | 1u << seq_side;
        seq_ask = 0;
    }
    mute();
    return FN(U0, slot_presets_room_tick)();
}
extern "C" void slot_presets_save(u32 slot) {
    if (t1_told != 0u || !scanned || slot > 7u) { FN(void (*)(u32), slot_presets_room_save)(slot); return; }
    save_place = SIDE * 8u + slot;
    save_ask = save_ask + 1;
    W(HELD) = 0; W(HELD + 4u) = 0; B(HELD + 8u) = 0;                 // as the unit's own save ends: the key is done with
}

// ---- The sequencers' data, on the display thread --------------------------------------------------------------------

static u32 object_of(u32 seq, u32 side) {                           // the getter makes both sides' at its first call
    switch (seq) {
    case PATTERN: FN(U0, 0x8fc9d988u)(); return side ? 0x84d201dcu : 0x84d20040u;
    case FINGER: FN(U0, 0x8fc9bed8u)(); return side ? 0x84d1ecb4u : 0x84d1e560u;
    case SKETCH: FN(U0, 0x8fc95b08u)(); return side ? 0x84d16548u : 0x84d122d4u;
    case ARPEGGIO: FN(U0, 0x8fc9a7e4u)(); return side ? 0x84d1dbc0u : 0x84d1db98u;
    case ENDLESS: { FN(U0, 0x8fc93348u)(); u32 slot = W(0x84ca9814u + side * 4u) & 3u; return (side ? 0x84cdc644u : 0x84ca99a4u) + slot * 0xcb28u; }
    }
    return 0;
}
// The name the unit stores a sequencer's data under. ENDLESS's own function names its copies.
static const char* stored_name(u32 seq, u32 side, u32 object, FwText* text) {
    text->room = 0;
    if (seq != (u32)ENDLESS) return STORED[seq][side];
    FN(void (*)(FwText*, u32, u32), 0x8fc92aa6u)(text, object, W(object + 0xcb24));
    return text->room >= 16u ? text->out : text->in;
}

static void number_in(Json* j, const char* key, int n) { Json v; JSON_NUMBER(&v, n); JSON_SET(JSON_AT(j, key), &v); JSON_END(&v); }
static int number_of(Json* j, const char* key) { return JSON_INT(JSON_AT(j, key)); }
static u32 kind(const void*);
static bool list_of(Json* j, const char* key, u32 size) { return JSON_HAS(j, key) && kind(JSON_AT(j, key)) == 6u && JSON_SIZE(JSON_AT(j, key)) == size; }

// TOMBOLA keeps nothing but two knobs in the unit's file. Its preset holds the three knobs, the turn and the balls' notes.
enum : u32 { GRAVITY = 0x08018d9cu, SPEED = 0x08018db8u, BOUNCE = 0x08018dd4u, KNOB_FLOAT = 0xc };
enum : u32 { HEXAGON = 0x84d1cd84u, BY_HAND = 0x8490bbc8u, BALL_IN = 0x84d1ce98u, BALL_BODY = 0x84d1ce58u, BALL_NOTE = 0x84d1da44u };
#define TOMBOLA_TAKE(h) FN(VP, 0x8fc99aa0u)(h)
#define TOMBOLA_GIVE(h) FN(VP, 0x8fc98534u)(h)

static bool tombola_save(Json* out) {
    u32 h[4];
    JSON_MAKE(out, 7);
    Json balls;
    JSON_MAKE(&balls, 6);
    TOMBOLA_TAKE(h);
    number_in(out, "gravity", (int)W(GRAVITY + KNOB_FLOAT));
    number_in(out, "bounce", (int)W(BOUNCE + KNOB_FLOAT));
    number_in(out, "speed", (int)W(SPEED + KNOB_FLOAT));
    number_in(out, "turn", (int)W(W(HEXAGON) + 0x48));
    number_in(out, "by_hand", (int)B(BY_HAND));
    for (u32 i = 0; i < 16u; ++i) if (B(BALL_IN + i) != 0u) {
        Json n;
        JSON_NUMBER(&n, (int)W(BALL_NOTE + i * 20u));
        JSON_PUSH(&balls, &n);
        JSON_END(&n);
    }
    TOMBOLA_GIVE(h);
    JSON_SET(JSON_AT(out, "balls"), &balls);
    JSON_END(&balls);
    return true;
}
static void tombola_knob(u32 knob, int bits) { W(knob + KNOB_FLOAT) = (u32)bits; NOTIFY((void*)knob); }
static bool tombola_load(Json* j) {
    if (kind(j) != 7u || !JSON_HAS(j, "gravity") || !JSON_HAS(j, "bounce") || !JSON_HAS(j, "speed") || !JSON_HAS(j, "turn") || !JSON_HAS(j, "balls")) return false;
    u32 h[4];
    typedef u32 (*FloatFn)(u32);
    const void* balls = JSON_AT(j, "balls");
    u32 many = JSON_SIZE(balls);
    if (many > 16u) many = 16;
    tombola_knob(GRAVITY, number_of(j, "gravity"));
    tombola_knob(BOUNCE, number_of(j, "bounce"));
    tombola_knob(SPEED, number_of(j, "speed"));
    FN(FloatFn, 0x8fc68378u)(FN(FloatFn, 0x8c0b6b78u)(GRAVITY));     // the page's pictures of the knobs, as its controller sets them
    FN(FloatFn, 0x8fc6840cu)(FN(FloatFn, 0x8c0b6b78u)(BOUNCE));
    FN(FloatFn, 0x8fc68364u)(W(SPEED + KNOB_FLOAT));
    TOMBOLA_TAKE(h);
    FN(VPU, 0x8fc985ccu)(h, W(GRAVITY + KNOB_FLOAT));
    FN(VPU, 0x8fc98590u)(h, W(BOUNCE + KNOB_FLOAT));
    FN(FloatFn, 0x8fc99154u)(W(SPEED + KNOB_FLOAT));
    FN(VPU, 0x8fc98724u)(h, JSON_HAS(j, "by_hand") && number_of(j, "by_hand") ? 1u : 0u);
    u32 hexagon = W(HEXAGON);
    W(hexagon + 0x48) = (u32)number_of(j, "turn");
    W(hexagon + 0x8c) = 0;
    *(volatile u16*)hexagon = (u16)(*(volatile u16*)hexagon & ~8u);  // awake
    for (u32 i = 0; i < 16u; ++i) if (B(BALL_IN + i) != 0u) {        // every ball out, as the unit puts one out that fell
        u32 body = W(BALL_BODY + i * 4u);
        FN(FloatFn, 0x8fc99c66u)(BALL_NOTE + i * 20u);               // its note ended
        *(volatile u16*)body = (u16)(*(volatile u16*)body | 8u);
        W(body + 0x8c) = 0;
        for (u32 w = 0x40; w <= 0x54u; w += 4u) W(body + w) = 0;
        u32 to[2] = { FN(u32 (*)(int), 0x04021854u)(1000 + (int)i), 0x447a0000u };
        FN(void (*)(u32, const u32*, u32), 0x8c07930cu)(body, to, 0);
        B(BALL_IN + i) = 0;
    }
    TOMBOLA_GIVE(h);
    for (u32 i = 0; i < many; ++i) {
        int note = JSON_INT(JSON_ITEM(balls, i));
        if (note >= 0 && note < 128) FN(int (*)(u32, int, int), 0x8fc99d78u)(0x84d1d73cu, note, 0);   // a ball, as a key gives one
    }
    return true;
}

static bool take(u32 seq, u32 side, Json* out) {                    // the sequencer's data as JSON; the caller ends it
    if (seq == (u32)TOMBOLA) return tombola_save(out);
    JSON_MAKE(out, 0);
    u32 object = object_of(seq, side);
    if (object == 0u) return false;
    FwText text;
    const char* key = stored_name(seq, side, object, &text);
    FN(VP, W(W(object) + 8))((void*)object);                        // the unit's own save, into its document
    bool got = STORE_GET("sequencers", key, out) != 0;
    end_text(&text);
    return got;
}
static u32 kind(const void* j) { return ((const volatile u8*)j)[4]; }    // the library's: 1 to 3 numbers, 4 text, 5 yes or no, 6 list, 7 object
static bool number(Json* j, const char* key) { if (!JSON_HAS(j, key)) return false; u32 k = kind(JSON_AT(j, key)); return k >= 1u && k <= 3u; }
static bool whole(u32 seq, Json* j) {                               // the unit's loads stop the unit where a member is missing
    if (kind(j) != 7u) return false;
    switch (seq) {
    case PATTERN: return number(j, "swing") && number(j, "length") && number(j, "start") && list_of(j, "notes", 16);
    case FINGER: return number(j, "swing") && number(j, "pm") && list_of(j, "length", 14) && list_of(j, "notes", 896);
    case SKETCH: return number(j, "length") && JSON_HAS(j, "points") && kind(JSON_AT(j, "points")) == 4u && number_of(j, "length") >= 0 && number_of(j, "length") <= 1024;
    case ARPEGGIO: return number(j, "timing") && number(j, "length") && number(j, "octave");
    case ENDLESS: return number(j, "timing") && number(j, "swing") && JSON_HAS(j, "steps") && (kind(JSON_AT(j, "steps")) == 6u || kind(JSON_AT(j, "steps")) == 0u) &&   // no step: the unit writes null
        number(j, "euclidean_offset");
    }
    return false;
}
static bool give(u32 seq, u32 side, Json* j) {                      // JSON into the sequencer, through the unit's own load
    if (seq == (u32)TOMBOLA) return tombola_load(j);
    u32 object = object_of(seq, side), scratch = (u32)op1f_memory(CARD, 1);
    if (object == 0u || !whole(seq, j) || (seq == (u32)ENDLESS && scratch == 0u)) return false;
    FwText text;
    bool set = STORE_SET("sequencers", stored_name(seq, side, object, &text), j) != 0;
    end_text(&text);
    if (!set) return false;
    typedef void (*LoadFn)(u32, u32);
    switch (seq) {
    case PATTERN:
        FN(LoadFn, 0x8fc9d7d0u)(object, side == 0u);
        if (JSON_HAS(j, "pm")) W(object + 0x194) = (u32)number_of(j, "pm");   // the unit writes it and never reads it
        break;
    case FINGER: FN(LoadFn, 0x8fc9bd0cu)(object, side == 0u); break;
    case SKETCH: FN(LoadFn, 0x8fc95978u)(object, side == 0u); break;
    case ARPEGGIO: FN(LoadFn, 0x8fc9a668u)(object, side == 0u); break;
    case ENDLESS: {
        // Its load adds steps behind the last one: it is run on a copy, and the steps are put under the player at once.
        copy((void*)scratch, (const void*)object, 0x30);
        copy((void*)(scratch + 0xcb1c), (const void*)(object + 0xcb1c), 12);
        W(scratch + 0xcb1c) = 0;
        W(scratch + 0x18) = 0;
        FN(VP, 0x8fc92f88u)((void*)scratch);
        u32 steps = W(scratch + 0xcb1c);
        if (steps < W(object + 0xcb1c)) W(object + 0xcb1c) = steps;
        copy((void*)(object + 0x30), (const void*)(scratch + 0x30), steps * 0x34u);
        copy((void*)(object + 0x1c), (const void*)(scratch + 0x1c), 20);
        W(object + 0x18) = 0;
        W(object + 0xcb1c) = steps;
        break; }
    }
    NOTIFY((void*)object);
    return true;
}

// A sequencer with nothing in it: no note, its settings as on a new unit.
static bool empty(u32 seq, u32 side) {
    if (seq == (u32)FINGER) {                                       // 14 patterns of 32 steps of two notes, each a note and how hard: as its load leaves them
        u32 object = object_of(seq, side);
        for (u32 i = 0; i < 896u; ++i) { B(object + 0x10 + i * 2u) = 0xff; B(object + 0x11 + i * 2u) = 0x7f; }
        for (u32 i = 0; i < 14u; ++i) W(object + 0x710 + i * 4u) = 16;
        W(object + 0x748) = 50;
        W(object + 0x74c) = 1;
        NOTIFY((void*)object);
        return true;
    }
    Json j, list, v;
    JSON_MAKE(&j, 7);
    JSON_MAKE(&list, 6);
    const char* key = 0;
    if (seq != (u32)TOMBOLA) number_in(&j, "swing", 50);
    switch (seq) {
    case PATTERN:                                                   // without "version": a number a row, a bit a step
        for (u32 i = 0; i < 16u; ++i) { JSON_NUMBER(&v, 0); JSON_PUSH(&list, &v); JSON_END(&v); }
        key = "notes";
        number_in(&j, "length", 16); number_in(&j, "start", 0); number_in(&j, "pm", 2);
        break;
    case ENDLESS:
        key = "steps";
        number_in(&j, "timing", 24); number_in(&j, "playmode", 2); number_in(&j, "euclidean", 0); number_in(&j, "euclidean_offset", 0);
        break;
    case TOMBOLA:
        key = "balls";
        number_in(&j, "gravity", 0x41a00000); number_in(&j, "bounce", 0x3f5eb852); number_in(&j, "speed", 0); number_in(&j, "turn", 0);
        break;
    case SKETCH:
        JSON_TEXT(&v, ""); JSON_SET(JSON_AT(&j, "points"), &v); JSON_END(&v);
        number_in(&j, "length", 0); number_in(&j, "gridtype", 0); number_in(&j, "speed", 2);
        break;
    case ARPEGGIO:
        number_in(&j, "length", 12); number_in(&j, "octave", 1); number_in(&j, "op", 0); number_in(&j, "skip", 1); number_in(&j, "sm", 0); number_in(&j, "timing", 48);
        break;
    }
    if (key != 0) JSON_SET(JSON_AT(&j, key), &list);
    bool done = give(seq, side, &j);
    JSON_END(&list);
    JSON_END(&j);
    return done;
}

// A sequencer as a file: its type, whether it is on, its data where it is one of the unit's own.
static int own_type(const char* name) {
    for (u32 i = 0; i < (u32)NATIVE; ++i) if (same(OWN[i], name)) return (int)i;
    return -1;
}
static int type_named(const char* name) {                           // also another pack's, while it is on the unit
    int own = own_type(name);
    if (own >= 0) return own;
    FwText text;
    TEXT_MAKE(&text, name);
    u32 type = SEQ_TYPE(&text);
    end_text(&text);
    const char* back = SEQ_NAME(type);                              // a name not known answers ENDLESS
    return back != 0 && same(back, name) ? (int)type : -1;
}
static bool is_on(u32 side);
static bool capture(u32 side, const char* path, u32 type) {
    const char* name = SEQ_NAME(type);
    if (name == 0) return false;
    Json out, v;
    JSON_MAKE(&out, 7);
    JSON_TEXT(&v, name);
    JSON_SET(JSON_AT(&out, "type"), &v);
    JSON_END(&v);
    number_in(&out, "on", is_on(side) ? 1 : 0);
    int own = own_type(name);
    if (own >= 0 && own != (int)HOLD) {
        if (take((u32)own, side, &v)) JSON_SET(JSON_AT(&out, "data"), &v);
        JSON_END(&v);
    }
    u32 words[12];
    for (u32 i = 0; i < 12u; ++i) words[i] = 0;
    FwText* text = (FwText*)words;
    MAKE_FOLDERS(path);
    TEXT_MAKE(text, path);
    bool done = JSON_WRITE(text, &out) != 0;                        // the unit's own writer: a spare file, then renamed
    end_text(text);
    JSON_END(&out);
    if (!done) op1f_log(2, LOG, __LINE__, "'%s' not written", path);
    return done;
}
static void on_asked(u32 side, u32 on);
static u32 applied;                                                 // the type of the last one, as a bit; none for another pack's
static bool apply(u32 side, const char* path, bool aside = false) {   // aside: its data alone, the one in play stays;                    // false: no such file, or none of ours
    if (FILE_SIZE(path) <= 0) return false;
    Json j;
    JSON_MAKE(&j, 0);
    bool done = false;
    if (JSON_FILE(path, &j) && kind(&j) == 7u && JSON_HAS(&j, "type") && kind(JSON_AT(&j, "type")) == 4u) {
        const char* name = JSON_CHARS(JSON_AT(&j, "type"));
        int type = type_named(name), own = own_type(name);
        if (type < 0) op1f_log(2, LOG, __LINE__, "the sequencer '%s' is not on the unit", name);
        else {
            if (own >= 0 && own != (int)HOLD && JSON_HAS(&j, "data")) done = give((u32)own, side, (Json*)JSON_AT(&j, "data")); else done = true;
            applied = own >= 0 && own != (int)HOLD ? 1u << (u32)own : 0u;
            if (aside) { JSON_END(&j); return done; }
            seq_side = side;
            seq_type = (u32)type;
            seq_on = number(&j, "on") && number_of(&j, "on") != 0 ? 1u : 0u;
            on_asked(side, seq_on);
            seq_ask = 1;                                            // last: the key thread looks at it first
            KEY_THREAD_WAKE();
        }
    }
    JSON_END(&j);
    return done;
}

// ---- The files, on the display thread -------------------------------------------------------------------------------

// What each slot plays: the slot preset, and its sequencer. `own` 0: the slot has none, which is a sequencer off with nothing
// in it. `file` is the tape whose files hold it, 0 one of version 1; `types` the types with a file beside the one in play. All sixteen are kept in slots.bin, and by tape in t<id>.bin.
struct Plays { u16 file; u8 own, types; char folder[20], name[NAME]; };
struct Kept {
    u32 mark;
    u16 tape, next;                                                 // the tape's id, 0 none; the last id given
    u8 live[2], on[2];                                              // the slot whose sequencer the unit plays, from 1; is it on
    u16 since[16];                                                  // the tape a slot's sound came with
    Plays slot[16];
    u8 full[2], used[2];                                            // types with something in the unit's memory; those of them the slot in play used since their file
};
// A slot may play what came with another tape than the one loaded: tape recall's PER TAPE off, or a tape changed before its
// sounds came. Written on, it is `LOOSE`: files of its own, no tape's, so nothing a tape keeps is written over. When a tape
// brings its sounds again, the slot's go to the tape they were written on.
enum { LOOSE = 0xffff };
static u16 loose_of[16];                                            // that tape; 0 not known
static u32 sounds_came, sounds_ms;                                  // since the tape was loaded: a sound it brought; when the last came, or the tape
enum { STALE = 0x80 };                                              // in the file's `on`: the unit still plays another tape's there (since version 6)
enum { KEPT_2 = sizeof(Kept) - 4 };                                 // version 2's ends before `full`
struct Kept1 { u32 mark; u8 own[2], live[2]; char folder[16][20], name[16][NAME]; };   // version 1
struct ByTape { u32 mark; Plays slot[16]; };
enum : u32 { MARK_1 = 0x31505453u, MARK_2 = 0x32505453u, MARK = 0x33505453u, MARK_TAPE = 0x54505453u };
static_assert(sizeof(Plays) == 48 && sizeof(Kept1) == 712, "the files as written");
static const char TAPE_KEY[] = "slot_presets_tape";
static Kept kept;
static ByTape here;                                                 // the loaded tape's own file, as read when it was loaded
static u32 loaded_kept[16], kept_dirty;
static u32 stale[2];                                                // the slot that plays was given the tape's: what plays is nobody's any more
static u32 wake_on[2];                                              // at the start the unit has the sequencer off: on again where a slot's was

static bool path_in(char* out, u32 folder, const char* file) { return op1f_path(CARD, folder, file, out, 96) >= 0; }
static void preset_file(char* out, u32 p, bool now, const char* tail) {   // <folder>/<name><tail>, as on the disk or as it shall be
    const Preset* q = &presets[p];
    u32 at = put(out, 0, 64, now ? folders[q->folder].disk : folders[q->in].disk);
    at = put(out, at, 64, "/");
    at = put(out, at, 64, now ? q->name : q->disk);
    put(out, at, 64, tail);
}
static bool preset_seq(char* path, u32 p) {
    char file[64];
    preset_file(file, p, false, "");
    if (!path_in(path, presets[p].side, file)) return false;
    put(path, length(path), 96, ".seq");
    return true;
}
static bool live_path(char* path, u32 side, u32 whose) {
    char file[32];
    u32 tape = kept.slot[side * 8u + whose - 1u].file;
    if (tape != 0u) PRINT(file, sizeof file, "t%i-%s-%i.json", tape, side ? "drum" : "synth", whose);
    else PRINT(file, sizeof file, "%s-%i.json", side ? "drum" : "synth", whose);
    return path_in(path, PLACE_SEQS, file);
}

// The sequencer that plays put aside, and another's brought: each slot has its own, or none. The unit's memory holds one of
// each type a side, so a slot's other types come and go too: one a frame, behind the one in play.
enum : u32 { ALL_TYPES = (1u << HOLD) - 1u };
static bool is_on(u32 side) { bool on = SEQ_ON(side) != 0u; return muted[side] != 0u ? kept.on[side] != 0u : on; }
static u32 pend[2];                                                 // types in the memory that are not yet the slot's in play
static u32 picked_was[2], picked_since[2], now_ms;
static void on_asked(u32 side, u32 on) { kept.on[side] = (u8)on; kept_dirty = 1; }   // known before it is so: the slot may be left first
static bool any_own() { for (u32 i = 0; i < 16u; ++i) if (kept.slot[i].own != 0u) return true; return false; }
static u32 picked_bit(u32 side) { u32 t = SEQ_PICKED(side); return t < (u32)HOLD ? 1u << t : 0u; }
static u32 lowest(u32 bits) { u32 t = 0; while (!(bits >> t & 1u)) ++t; return t; }
static u32 tape_untold;                                             // the id is not with the tape yet
static void need_tape() {                                           // a slot has something to keep: the tape gets an id
    if (kept.tape != 0u) return;
    kept.next = (u16)(kept.next + 1u);
    kept.tape = kept.next;
    tape_untold = 1;
    for (u32 i = 0; i < 16u; ++i) kept.since[i] = kept.tape;
    kept_dirty = 1;
}
static bool type_path(char* path, u32 i, u32 type) {                // a slot's type that is not in play
    char file[40];
    PRINT(file, sizeof file, "t%i-%s-%i-%s.json", kept.slot[i].file, i >> 3 ? "drum" : "synth", (i & 7u) + 1u, OWN[type]);
    return path_in(path, PLACE_SEQS, file);
}
static void bring_type(u32 side, u32 t) {                           // one type of the slot in play into the memory, or emptied
    u32 i = side * 8u + kept.live[side] - 1u, bit = 1u << t;
    char path[96];
    pend[side] &= ~bit;
    if (t == (u32)TOMBOLA && SEQ_PICKED(side ^ 1u) == (u32)TOMBOLA) return;   // the unit has one, for both sides
    bool got = (kept.slot[i].types & bit) != 0u && type_path(path, i, t) && apply(side, path, true);
    if (!got) empty(t, side);
    u8 full = (u8)(got ? kept.full[side] | bit : kept.full[side] & ~bit);
    if (full != kept.full[side]) { kept.full[side] = full; kept_dirty = 1; }
}
static void keep_type(u32 side, u32 t) {                            // one type the slot used, not in play now, into its file
    u32 i = side * 8u + kept.live[side] - 1u, bit = 1u << t;
    char path[96];
    kept.used[side] = (u8)(kept.used[side] & ~bit);
    kept_dirty = 1;
    if (type_path(path, i, t) && capture(side, path, t)) kept.slot[i].types = (u8)(kept.slot[i].types | bit);
}
static void files_of(u32 i, u32 tape) {                             // the slot's files go by this tape from now on
    if (kept.slot[i].file == tape) return;
    u32 side = i >> 3;
    if (kept.live[side] == (i & 7u) + 1u) {                         // all of them to be written again
        while (pend[side] & kept.slot[i].types) bring_type(side, lowest(pend[side] & kept.slot[i].types));
        kept.used[side] = (u8)(kept.used[side] | kept.slot[i].types);
    }
    kept.slot[i].file = (u16)tape;
    kept_dirty = 1;
}
static bool same_files(const char* a, const char* b);
static bool foreign(u32 i) { return kept.since[i] != kept.tape && kept.since[i] != (u32)LOOSE; }
static void loosen(u32 i) {                                         // the slot in play of a side
    loose_of[i] = now_ms - sounds_ms < 5000u ? kept.since[i] : kept.tape;   // just after a change of tape it is still the old one's
    files_of(i, LOOSE);
    kept.since[i] = LOOSE;
    kept_dirty = 1;
    op1f_log(3, LOG, __LINE__, "%s slot %i: written on, no tape's for now", i >> 3 ? "drum" : "synth", (i & 7u) + 1u);
}
static void loosen_changed(u32 side) {                              // another tape's that plays: loose once it is not as its file has it
    u32 i = side * 8u + kept.live[side] - 1u;
    char was[96], is[96];
    if (!foreign(i)) return;
    if (live_path(was, side, kept.live[side]) && path_in(is, PLACE_SEQS, "now.json") && capture(side, is, SEQ_PICKED(side)) && same_files(was, is)) return;
    loosen(i);
}
static void keep_live(u32 side, bool as_it_came = false) {          // the one that plays now, into its files
    u32 whose = kept.live[side], i = side * 8u + whose - 1u;
    char path[96];
    if (whose == 0u || kept.slot[i].own == 0u) return;              // none
    need_tape();
    if (!as_it_came) {
        loosen_changed(side);
        if (foreign(i)) return;                                     // as it was: its tape's files have it
    }
    files_of(i, kept.since[i]);                                     // the tape its sound came with, which is not always the one loaded
    while (kept.used[side] & ~picked_bit(side)) keep_type(side, lowest(kept.used[side] & ~picked_bit(side)));
    kinds[i] = is_on(side) ? (u8)(SEQ_PICKED(side) + 1u) : (u8)KIND_OFF;
    if (live_path(path, side, whose)) capture(side, path, SEQ_PICKED(side));
}
static void leave_for(u32 side, u32 whose) {                        // the one that plays now kept; `whose` plays from here on
    if (stale[side] != 0u) stale[side] = 0; else if (kept.live[side] == whose) return; else keep_live(side);
    kept.live[side] = (u8)whose;
    live_slot[side] = whose;
    muted[side] = 0;
    kept.used[side] = 0;
    pend[side] = kept.full[side] | kept.slot[side * 8u + whose - 1u].types;
    wake_on[side] = 0;
    kept_dirty = 1;
}
static void in_play(u32 side) {                                     // the type just brought is the one in play
    pend[side] &= ~applied;
    kept.full[side] = (u8)(kept.full[side] | applied);
    kept.used[side] = (u8)(kept.used[side] | applied);
    kept_dirty = 1;
}
static void give_own(u32 side, u32 slot) {                          // a slot preset loaded or saved: it is this tape's
    u32 i = side * 8u + slot;
    need_tape();
    if (kept.live[side] != slot + 1u || stale[side] != 0u) leave_for(side, slot + 1u);
    if (kept.slot[i].own == 0u) { kept.slot[i].own = 1; kept.slot[i].types = 0; }
    files_of(i, kept.tape);
    kept.since[i] = kept.tape;
}
static void follow_slot() {
    u32 side = SIDE;
    if (seq_missed != 0u && seq_ask == 0u) {                        // the side changed under a switch: brought again when it is back
        u32 missed = seq_missed;
        seq_missed = 0;
        for (u32 k = 0; k < 2u; ++k) if (missed >> k & 1u) { stale[k] = 1; kept_dirty = 1; }
    }
    if (MODE_WORD > 1u || seq_ask != 0u || want[side] != 0u) return;
    u32 slot = SLOT(side), whose = slot + 1u;
    Plays* q = &kept.slot[side * 8u + slot];
    if (whose != kept.live[side] || stale[side] != 0u) {
        leave_for(side, whose);
        char path[96];
        applied = 0;
        if (q->own != 0u && live_path(path, side, whose) && apply(side, path)) in_play(side);
        else {                                                      // none: off, and nothing in it
            seq_side = side; seq_type = ENDLESS; seq_on = 0;
            kept.on[side] = 0;
            seq_ask = 1;
            KEY_THREAD_WAKE();
        }
        return;
    }
    live_slot[side] = whose;
    if (wake_on[side] != 0u || muted[side] != 0u) {                 // the start; or left and back within a frame
        wake_on[side] = 0;
        muted[side] = 0;
        if (kept.on[side] == 0u) return;
        seq_side = side; seq_type = SEQ_PICKED(side); seq_on = 1;
        seq_ask = 1;
        KEY_THREAD_WAKE();
        return;
    }
    u8 on = SEQ_ON(side) != 0u ? 1 : 0;
    if (muted[side] != 0u || SLOT(side) != slot) return;            // left just now
    if (on != kept.on[side]) { kept.on[side] = on; kept_dirty = 1; }
    if (q->own == 0u && (on != 0u || SEQ_PICKED(side) != (u32)ENDLESS)) {   // its owner gives it one
        need_tape();
        q->own = 1;
        q->types = 0;
        q->file = kept.since[side * 8u + slot];
        if (foreign(side * 8u + slot)) loosen(side * 8u + slot);
        kept_dirty = 1;
    }
    if (SEQ_PICKED(side) != picked_was[side]) { picked_was[side] = SEQ_PICKED(side); picked_since[side] = now_ms; }
    u32 bit = picked_bit(side);
    if (pend[side] != 0u) { bring_type(side, pend[side] & bit ? SEQ_PICKED(side) : lowest(pend[side])); return; }
    if (q->own == 0u) return;
    if (bit & ~kept.used[side]) { kept.used[side] = (u8)(kept.used[side] | bit); kept.full[side] = (u8)(kept.full[side] | bit); kept_dirty = 1; }
    if ((kept.used[side] & ~bit) != 0u && now_ms - picked_since[side] > 500u) {   // not while the owner looks through the types
        loosen_changed(side);
        if (foreign(side * 8u + slot)) return;
        files_of(side * 8u + slot, kept.since[side * 8u + slot]);
        keep_type(side, lowest(kept.used[side] & ~bit));
    }
}

static void load_wanted(u32 side) {
    u32 w = want[side], slot = want_slot[side];
    if (w == 0u) return;
    if (presets[w - 1u].state != LIVE) { want[side] = 0; return; }
    if (seq_ask != 0u) return;
    static u32 asked[2];                                            // the sound is on its way: only the sequencer is left
    char file[64], path[96];
    if (asked[side] != w) {
        preset_file(file, w - 1u, false, "");
        int got = op1f_sound_load(CARD, side, file, side ? OP1F_KEEP_DRUM : OP1F_KEEP_SYNTH, slot);
        if (got == 0) return;                                       // not now: at the next frame
        if (got < 0) { op1f_log(2, LOG, __LINE__, "'%s' not loaded (%i)", file, got); want[side] = 0; return; }
        asked[side] = w;
        kept.since[side * 8u + slot] = kept.tape;                   // the load is ours, not the tape's
    }
    if (SIDE == side && MODE_WORD <= 1u && SLOT(side) == slot) {
        bool moved = kept.live[side] != slot + 1u || stale[side] != 0u;
        give_own(side, slot);
        applied = 0;
        if (preset_seq(path, w - 1u) && apply(side, path)) in_play(side);
        else if (moved) stale[side] = 1;                            // a preset without one: what the slot has
    }
    asked[side] = 0;
    kept_dirty = 1;
    if (want[side] == w) want[side] = 0;
}

// A free place and a free name for a new preset, or -1. The names are the unit's for a sound it saves: year-day#number.
static int new_place(u32 side, char* name) {
    const int* now = FN(const int* (*)(), 0x8fca82a8u)();
    int place = -1;
    for (u32 p = 0; p < (u32)PRESETS && place < 0; ++p) if (presets[p].state == FREE_PLACE) place = (int)p;
    if (place < 0) return -1;
    for (int n = 1; n < 100; ++n) {
        PRINT(name, NAME, "%i-%03i#%02i", now[5] + 1900, now[7] + 1, n);
        bool taken = false;
        for (u32 p = 0; p < (u32)PRESETS && !taken; ++p)
            taken = presets[p].state != FREE_PLACE && presets[p].side == side && (same(presets[p].name, name) || same(presets[p].disk, name));
        if (!taken) return place;
    }
    return -1;
}
static u32 save_seen, save_since;
static void save(const Op1fFrame* now) {
    if (save_seen == save_ask) { save_since = now->ms; return; }
    u32 at_slot = save_place, side = at_slot >> 3, slot = at_slot & 7u;
    if (SIDE == side && SLOT(side) == slot && now->ms - save_since < 2000u && (kept.live[side] != slot + 1u || stale[side] != 0u || seq_ask != 0u || pend[side] != 0u)) return;   // its sequencer is on its way
    char name[NAME], file[64], path[96];
    int at = new_place(side, name), folder = at < 0 ? -1 : add_folder(side, "snapshot", LIVE), got = -1;
    if (folder >= 0) {
        put(file, put(file, 0, 64, "snapshot/"), 64, name);
        got = op1f_sound_save(CARD, side, file, side ? OP1F_KEEP_DRUM : OP1F_KEEP_SYNTH, slot, 0);
        if (got == 0 && now->ms - save_since < 5000u) return;       // not now (a knob just turned, a load under way): at the next frame
    }
    save_seen = save_ask;
    if (got == 1) {
        Preset* p = &presets[at];
        put(p->name, 0, NAME, name);
        put(p->disk, 0, NAME, name);
        p->side = (u8)side;
        p->folder = p->in = (u8)folder;
        if (preset_seq(path, (u32)at)) capture(side, path, SEQ_PICKED(side));
        p->state = LIVE;
        loaded[at_slot] = (u32)at + 1u;
        if (SLOT(side) == slot) give_own(side, slot);
        claims = claims | 1u << at_slot;
        kept_dirty = 1;
        op1f_log(3, LOG, __LINE__, "%s slot %i saved as '%s'", side ? "drum" : "synth", slot + 1u, file);
        SAVED();
        return;
    }
    op1f_log(2, LOG, __LINE__, "%s slot %i not saved (%i)", side ? "drum" : "synth", slot + 1u, got);
    SAVE_FULL(slot, side == 0u);
}

static u32 scan_step, scan_side, scan_folder;
enum { LISTED = 53248 };                                            // the names of a folder, three files a preset: read into the sequencers' memory
static void find_loaded(u32 i) {                                    // the preset a slot's names stand for, if it is still there
    Plays* q = &kept.slot[i];
    q->folder[FNAME - 1] = 0; q->name[NAME - 1] = 0;
    loaded[i] = 0;
    int f = q->name[0] ? find_folder(i >> 3, q->folder) : -1;
    for (u32 p = 0; f >= 0 && p < (u32)PRESETS; ++p) if (presets[p].state == LIVE && presets[p].folder == (u32)f && same(presets[p].name, q->name)) loaded[i] = p + 1u;
    loaded_kept[i] = loaded[i];
}
static void clear(void* what, u32 bytes) { u8* k = (u8*)what; for (u32 i = 0; i < bytes; ++i) k[i] = 0; }
static void adopt(u32 k) {                                          // what the unit has now is the slot in play's, the types that are not in play too
    if (kept.live[k] == 0u || kept.live[k] > 8u) { kept.live[k] = (u8)(SLOT(k) + 1u); kept.on[k] = 0; }
    kept.slot[k * 8u + kept.live[k] - 1u].own = 1;
    kept.full[k] = ALL_TYPES;
    kept.used[k] = ALL_TYPES & ~(1u << TOMBOLA);
    kept_dirty = 1;
}
static void read_kept() {
    if (op1f_read(CARD, PLACE_SEQS, "slots.bin", &kept, sizeof kept) != (int)sizeof kept || kept.mark != MARK) {
        bool second = op1f_read(CARD, PLACE_SEQS, "slots.bin", &kept, KEPT_2) == (int)KEPT_2 && kept.mark == MARK_2;
        Kept1 old;
        bool first = !second && op1f_read(CARD, PLACE_SEQS, "slots.bin", &old, sizeof old) == (int)sizeof old && old.mark == MARK_1;
        if (!second) clear(&kept, sizeof kept);
        kept.mark = MARK;
        for (u32 i = 0; first && i < 16u; ++i) {
            kept.slot[i].own = old.own[i >> 3] >> (i & 7u) & 1u;
            old.folder[i][FNAME - 1] = 0; old.name[i][NAME - 1] = 0;
            put(kept.slot[i].folder, 0, FNAME, old.folder[i]);
            put(kept.slot[i].name, 0, NAME, old.name[i]);
        }
        for (u32 k = 0; first && k < 2u; ++k) { kept.live[k] = old.live[k]; kept.on[k] = 1; }
        for (u32 i = 0; i < 16u; ++i) kept.slot[i].types = 0;
        for (u32 k = 0; k < 2u; ++k) adopt(k);
        kept_dirty = 1;
    }
    for (u32 k = 0; k < 2u; ++k) if (kept.on[k] & STALE) { kept.on[k] = (u8)(kept.on[k] & ~STALE); stale[k] = 1; }   // the side was not opened since the tape came: what the unit plays is not its slot's
    for (u32 i = 0; i < 16u; ++i) find_loaded(i);
    for (u32 k = 0; k < 2u; ++k) { if (kept.live[k] == 0u || kept.live[k] > 8u) adopt(k); wake_on[k] = 1; }   // 0: version 3 with its option on SHARED
}
static void write_names() {
    for (u32 i = 0; i < 16u; ++i) {
        u32 p = loaded[i];
        put(kept.slot[i].folder, 0, FNAME, p != 0u ? folders[presets[p - 1u].folder].name : "");
        put(kept.slot[i].name, 0, NAME, p != 0u ? presets[p - 1u].name : "");
    }
}
static void write_kept() {
    for (u32 i = 0; i < 16u; ++i) if (loaded[i] != loaded_kept[i]) { loaded_kept[i] = loaded[i]; kept_dirty = 1; }
    if (kept_dirty == 0u) return;
    write_names();
    static Kept out;
    copy(&out, &kept, sizeof out);
    for (u32 k = 0; k < 2u; ++k) if (stale[k] != 0u) out.on[k] = (u8)(out.on[k] | STALE);
    if (op1f_write(CARD, PLACE_SEQS, "slots.bin", &out, sizeof out) > 0) kept_dirty = 0;
}

// A tape loaded, and the sounds it brings.
extern "C" int op1f_tape_aside(void) OP1F_NAMED("op1f_tape_aside") __attribute__((weak));
static volatile u32 tape_told, slots_told;                          // noted by `changed`, done by the frame
extern "C" void slot_presets_changed(unsigned where, unsigned which, unsigned how) OP1F_NAMED("slot_presets_changed");
extern "C" void slot_presets_changed(unsigned where, unsigned which, unsigned how) {
    if (where == (unsigned)OP1F_KEEP_TAPE) { if (how == (unsigned)OP1F_KEPT_LOADED || how == (unsigned)OP1F_KEPT_MADE) tape_told = how; return; }
    if (how != (unsigned)OP1F_KEPT_LOADED || which > 7u) return;
    slots_told = slots_told | 1u << ((where == (unsigned)OP1F_KEEP_DRUM ? 8u : 0u) + which);
}
static void tape_file(char* file, u32 tape) { PRINT(file, 32, "t%i.bin", tape); }
static void read_tape(u32 tape) {
    char file[32];
    tape_file(file, tape);
    if (tape == 0u || op1f_read(CARD, PLACE_SEQS, file, &here, sizeof here) != (int)sizeof here || here.mark != MARK_TAPE) clear(&here, sizeof here);
}
static void write_tape(u32 tape, bool as_read) {                    // a slot whose sound never came while the tape was loaded: as it was read
    static ByTape out;
    char file[32];
    out.mark = MARK_TAPE;
    for (u32 i = 0; i < 16u; ++i) copy(&out.slot[i], as_read || kept.since[i] != tape ? &here.slot[i] : &kept.slot[i], sizeof(Plays));
    tape_file(file, tape);
    op1f_write(CARD, PLACE_SEQS, file, &out, sizeof out);
}
// ---- A tape's sequencers in one file: sequencers.json ----------------------------------------------------------------
//
// {"slot presets":5,"synth-1":{..},"synth-1-finger":{..},"synth-1-preset":"folder/name",...}: each object is one of our own
// files as it stands, so nothing is parsed on the way out, and on the way in only cut where the brackets say.
#define OPEN_FILE(path, mode) FN(int (*)(const char*, const char*), 0x8fcba988u)((path), (mode))
#define READ_FILE(to, bytes, h) FN(int (*)(void*, int, int, int), 0x8fcba954u)((to), 1, (int)(bytes), (h))
#define WRITE_FILE(from, bytes, h) FN(int (*)(const void*, int, int, int), 0x8fcba8c0u)((from), 1, (int)(bytes), (h))
#define CLOSE_FILE(h) FN(void (*)(int), 0x8fcba8acu)(h)
#define REMOVE_FILE(path) FN(int (*)(const char*), 0x8fcbefb4u)(path)
enum { PLACES = 8, PIECE = 4096, PIECE_MOST = 256 * 1024 };
static const char ROOT[] = "user/pf/slot-seq/", SHOWN[] = "sequencers.json";
static u32 ids[PLACES], ids_there, ids_at = PLACES, ids_known;      // the id of the tape at each place; the place to ask next
static char piece[PIECE];

static void slot_key(char* out, u32 i, const char* tail) {          // synth-1, synth-1-finger
    PRINT(out, 40, "%s-%i", i >> 3 ? "drum" : "synth", (i & 7u) + 1u);
    if (tail != 0) { u32 at = put(out, length(out), 40, "-"); put(out, at, 40, tail); }
}
static void slot_file(char* out, u32 tape, const char* key) {       // our own file of that key
    if (tape != 0u) PRINT(out, 96, "%st%i-%s.json", ROOT, tape, key);
    else PRINT(out, 96, "%s%s.json", ROOT, key);
}
static bool text_out(int h, const char* text) { int n = (int)length(text); return WRITE_FILE(text, n, h) == n; }
static bool file_out(int h, const char* key, const char* path) {    // ,"key":{the file}; a file not there is left out
    int size = FILE_SIZE(path);
    if (size < 2 || size > (int)PIECE_MOST) return true;
    int from = OPEN_FILE(path, "rb");
    if (from < 0) return true;
    bool good = text_out(h, ",\n\"") && text_out(h, key) && text_out(h, "\":");
    for (int left = size; good && left > 0;) {
        int n = left < (int)PIECE ? left : (int)PIECE;
        good = READ_FILE(piece, n, from) == n && WRITE_FILE(piece, n, h) == n;
        left -= n;
    }
    CLOSE_FILE(from);
    return good;
}
static bool pack_up(const ByTape* t, const char* path) {
    MAKE_FOLDERS(path);
    int h = OPEN_FILE(path, "w+b");
    if (h < 0) return false;
    char key[40], file[96], name[64];
    bool good = text_out(h, "{\"slot presets\":5");
    for (u32 i = 0; good && i < 16u; ++i) {
        const Plays* q = &t->slot[i];
        if (q->own != 0u) {
            slot_key(key, i, 0);
            slot_file(file, q->file, key);
            good = file_out(h, key, file);
            for (u32 k = 0; good && k < (u32)HOLD; ++k) if (q->types >> k & 1u) {
                slot_key(key, i, OWN[k]);
                slot_file(file, q->file, key);
                good = file_out(h, key, file);
            }
        }
        if (good && q->name[0] != 0) {
            slot_key(key, i, "preset");
            put(name, put(name, put(name, 0, 64, q->folder), 64, "/"), 64, q->name);
            for (char* c = name; *c; ++c) if (*c == '"' || *c == '\\' || (u8)*c < 0x20u) *c = '_';
            good = text_out(h, ",\n\"") && text_out(h, key) && text_out(h, "\":\"") && text_out(h, name) && text_out(h, "\"");
        }
    }
    good = good && text_out(h, "}\n");
    CLOSE_FILE(h);
    if (!good) REMOVE_FILE(path);
    return good;
}
static void tape_now(ByTape* out) {                                 // the loaded tape's: a slot whose sound never came, as it was read
    out->mark = MARK_TAPE;
    for (u32 i = 0; i < 16u; ++i) copy(&out->slot[i], kept.since[i] != kept.tape ? &here.slot[i] : &kept.slot[i], sizeof(Plays));
}

// The way in, a piece a frame.
static struct { int h, out; u32 tape, left, depth, state, text, back, at, size; char key[40], value[64], path[96]; const char* from; u32 type, slot; bool good; ByTape got; } in;
enum { IN_NONE, IN_OPEN, IN_KEY, IN_COLON, IN_VALUE, IN_OBJECT, IN_WORD, IN_REST, IN_DONE };
static char in_out[PIECE];
static u32 in_out_at;
static void in_flush() { if (in_out_at != 0u && in.out >= 0 && WRITE_FILE(in_out, in_out_at, in.out) != (int)in_out_at) in.good = false; in_out_at = 0; }
static void in_put(char c) { if (in_out_at == (u32)PIECE) in_flush(); in_out[in_out_at++] = c; ++in.size; }
static bool in_known() {                                            // the key is one of ours: in.slot, in.type (NATIVE: the one in play, NATIVE + 1: the preset's name)
    char key[40];
    for (u32 i = 0; i < 16u; ++i) for (u32 k = 0; k < (u32)NATIVE + 2u; ++k) if (k != (u32)HOLD) {
        slot_key(key, i, k < (u32)HOLD ? OWN[k] : k == (u32)NATIVE ? 0 : "preset");
        if (same(key, in.key)) { in.slot = i; in.type = k; return true; }
    }
    return false;
}
static void in_piece_end() {
    in_flush();
    if (in.out < 0) return;
    CLOSE_FILE(in.out);
    in.out = -1;
    if (!in.good || in.size > (u32)PIECE_MOST) { REMOVE_FILE(in.path); in.good = true; return; }
    Plays* q = &in.got.slot[in.slot];
    q->file = (u16)in.tape;
    if (in.type == (u32)NATIVE) q->own = 1; else q->types = (u8)(q->types | 1u << in.type);
}
static void in_name() {                                             // "folder/name"
    Plays* q = &in.got.slot[in.slot];
    u32 cut = 0;
    while (in.value[cut] != 0 && in.value[cut] != '/') ++cut;
    if (in.value[cut] == 0 || cut >= (u32)FNAME) return;
    in.value[cut] = 0;
    put(q->folder, 0, FNAME, in.value);
    put(q->name, 0, NAME, in.value + cut + 1u);
}
static void in_char(char c) {
    if (in.text != 0u) {                                            // inside a text
        if (in.state == (u32)IN_OBJECT) in_put(c);
        if (in.back != 0u) { in.back = 0; return; }
        if (c == '\\') { in.back = 1; return; }
        if (c != '"') {
            if (in.state == (u32)IN_KEY && in.at + 1u < sizeof in.key) in.key[in.at++] = c;
            if (in.state == (u32)IN_VALUE && in.at + 1u < sizeof in.value) in.value[in.at++] = c;
            return;
        }
        in.text = 0;
        if (in.state == (u32)IN_KEY) { in.key[in.at] = 0; in.state = IN_COLON; }
        else if (in.state == (u32)IN_VALUE) { in.value[in.at] = 0; if (in_known() && in.type == (u32)NATIVE + 1u) in_name(); in.state = IN_REST; }
        return;
    }
    if (in.state == (u32)IN_OBJECT) {
        in_put(c);
        if (c == '"') in.text = 1;
        else if (c == '{' || c == '[') ++in.depth;
        else if ((c == '}' || c == ']') && --in.depth == 0u) { in_piece_end(); in.state = IN_REST; }
        return;
    }
    if (c == ' ' || c == '\n' || c == '\r' || c == '\t') return;
    switch (in.state) {
    case IN_OPEN: in.state = c == '{' ? (u32)IN_KEY : (u32)IN_DONE; break;
    case IN_KEY: if (c == '"') { in.text = 1; in.at = 0; } else in.state = IN_DONE; break;
    case IN_COLON: in.state = c == ':' ? (u32)IN_VALUE : (u32)IN_DONE; break;
    case IN_VALUE:
        if (c == '"') { in.text = 1; in.at = 0; }
        else if (c == '{' || c == '[') {
            in.depth = 1; in.size = 0; in_out_at = 0; in.good = true; in.out = -1;
            in.state = IN_OBJECT;
            if (c == '{' && in_known() && in.type <= (u32)NATIVE) {
                slot_file(in.path, in.tape, in.key);
                in.out = OPEN_FILE(in.path, "w+b");
            }
            in_put(c);
        } else in.state = IN_WORD;
        break;
    case IN_WORD: case IN_REST: if (c == ',') in.state = IN_KEY; else if (c == '}') in.state = IN_DONE; break;
    }
}
static void in_begin(const char* path, u32 tape) {
    clear(&in, sizeof in);
    in.from = path;
    in.tape = tape;
    in.out = -1;
    in.got.mark = MARK_TAPE;
    int size = FILE_SIZE(path);
    in.left = size > 0 ? (u32)size : 0u;
    in.h = size > 0 ? OPEN_FILE(path, "rb") : -1;
    in.state = in.h >= 0 ? (u32)IN_OPEN : (u32)IN_DONE;
}
static bool in_step() {                                             // true: all there
    for (u32 round = 0; round < 4u && in.state != (u32)IN_DONE; ++round) {
        u32 n = in.left < (u32)PIECE ? in.left : (u32)PIECE;
        if (n == 0u || READ_FILE(piece, n, in.h) != (int)n) { in.state = IN_DONE; break; }
        in.left -= n;
        for (u32 i = 0; i < n && in.state != (u32)IN_DONE; ++i) in_char(piece[i]);
    }
    if (in.state != (u32)IN_DONE) return false;
    if (in.out >= 0) { CLOSE_FILE(in.out); in.out = -1; REMOVE_FILE(in.path); }   // cut short: what was whole is kept
    if (in.h >= 0) CLOSE_FILE(in.h);
    in.h = -1;
    return true;
}

// The MTP mode's thread, from slot_presets.s: while it is open our frame function does nothing.
static void place_file(char* out, const char* kind, u32 place) { PRINT(out, 96, "%s%s%i.json", ROOT, kind, place); }
static u32 adding;                                                  // the folder's builder asks; every other search is the computer's
extern "C" void slot_presets_shown(void* folder, u32 number) OP1F_NAMED("slot_presets_shown");
extern "C" void slot_presets_shown(void* folder, u32 number) {      // a tape's folder is filled; its number from 1
    static ByTape t;
    u32 place = number - 1u;
    if (folder == 0 || !ids_known || place >= (u32)PLACES) return;
    u32 id = ids[place];
    char path[96];
    place_file(path, "in", place);
    bool waits = FILE_SIZE(path) > 0;                               // brought before, and the tape not loaded since: that one
    if (id == 0u && !waits) return;
    if (waits) {}
    else if (id == kept.tape) tape_now(&t);
    else {
        PRINT(path, sizeof path, "%st%i.bin", ROOT, id);
        int h = FILE_SIZE(path) == (int)sizeof t ? OPEN_FILE(path, "rb") : -1;
        bool good = h >= 0 && READ_FILE(&t, sizeof t, h) == (int)sizeof t && t.mark == MARK_TAPE;
        if (h >= 0) CLOSE_FILE(h);
        if (!good) return;
    }
    place_file(path, "out", place);
    if (!waits && !pack_up(&t, path)) return;
    adding = waits ? 2u : 1u;
    FN(void* (*)(void*, const char*), 0x8fcaed68u)(folder, SHOWN);  // which asks slot_presets_found for the file
    adding = 0;
}
extern "C" void* slot_presets_found(void* behaviour, const char* name) OP1F_NAMED("slot_presets_found");
extern "C" void* slot_presets_found(void* behaviour, const char* name) {
    if (behaviour == 0 || name == 0 || !same(name, SHOWN)) return 0;
    int place = FN(int (*)(void*), 0x8fcbaebcu)(behaviour);
    if (place < 0 || place >= (int)PLACES) return 0;
    char path[96];
    place_file(path, adding == 1u ? "out" : "in", (u32)place);
    if (adding == 0u) {                                             // brought by the computer: a place for it first
        MAKE_FOLDERS(path);
        int h = OPEN_FILE(path, "w+b");
        if (h < 0) return 0;
        CLOSE_FILE(h);
    }
    void* object = FN(void* (*)(u32), 0x8d4e63bcu)(0x40);
    if (object != 0) FN(void (*)(void*, const char*), 0x8fcbabb8u)(object, path);
    return object;
}

static bool same_files(const char* a, const char* b) {
    static char other[PIECE];
    int size = FILE_SIZE(a);
    if (size <= 0 || FILE_SIZE(b) != size) return false;
    int x = OPEN_FILE(a, "rb"), y = OPEN_FILE(b, "rb");
    bool good = x >= 0 && y >= 0;
    for (int left = size; good && left > 0;) {
        int n = left < (int)PIECE ? left : (int)PIECE;
        good = READ_FILE(piece, n, x) == n && READ_FILE(other, n, y) == n;
        for (int k = 0; good && k < n; ++k) good = piece[k] == other[k];
        left -= n;
    }
    if (x >= 0) CLOSE_FILE(x);
    if (y >= 0) CLOSE_FILE(y);
    return good;
}
static void copy_file(const char* from, const char* to) {
    int size = FILE_SIZE(from);
    int x = size > 0 && size <= (int)PIECE_MOST ? OPEN_FILE(from, "rb") : -1, y = x >= 0 ? OPEN_FILE(to, "w+b") : -1;
    bool good = y >= 0;
    for (int left = size; good && left > 0;) {
        int n = left < (int)PIECE ? left : (int)PIECE;
        good = READ_FILE(piece, n, x) == n && WRITE_FILE(piece, n, y) == n;
        left -= n;
    }
    if (x >= 0) CLOSE_FILE(x);
    if (y >= 0) CLOSE_FILE(y);
    if (y >= 0 && !good) REMOVE_FILE(to);
}
static void copy_slot(u32 i, Plays* q, u32 tape) {                  // the slot's files once more, as this tape's
    char key[40], from[96], to[96];
    if (q->own == 0u || q->file == tape) return;
    for (u32 k = 0; k <= (u32)HOLD; ++k) if (k == (u32)HOLD || (q->types >> k & 1u)) {
        slot_key(key, i, k == (u32)HOLD ? 0 : OWN[k]);
        slot_file(from, q->file, key);
        slot_file(to, tape, key);
        copy_file(from, to);
    }
    q->file = (u16)tape;
}
static void settle_loose(u32 i) {                                   // to the tape it was written on, whose sounds are being changed for others
    static ByTape of;
    char file[32];
    u32 tape = loose_of[i];
    loose_of[i] = 0;
    if (tape == 0u || kept.slot[i].own == 0u) return;
    write_names();
    Plays q;
    copy(&q, &kept.slot[i], sizeof q);
    copy_slot(i, &q, tape);
    if (tape == kept.tape) { here.mark = MARK_TAPE; copy(&here.slot[i], &q, sizeof q); return; }
    tape_file(file, tape);
    if (op1f_read(CARD, PLACE_SEQS, file, &of, sizeof of) != (int)sizeof of || of.mark != MARK_TAPE) { clear(&of, sizeof of); of.mark = MARK_TAPE; }
    copy(&of.slot[i], &q, sizeof q);
    op1f_write(CARD, PLACE_SEQS, file, &of, sizeof of);
    op1f_log(3, LOG, __LINE__, "%s slot %i: what was written goes to tape %i", i >> 3 ? "drum" : "synth", (i & 7u) + 1u, tape);
}
static bool per_tape_off() {                                        // tape recall's setting, as the base keeps it; asked only where a tape is made
    static const char LINE[] = "tape recall/PER TAPE=0";
    int size = FILE_SIZE("user/pf/.options"), h = size > 0 && size <= (int)PIECE ? OPEN_FILE("user/pf/.options", "rb") : -1;
    if (h < 0) return false;
    bool good = READ_FILE(piece, size, h) == size, found = false;
    CLOSE_FILE(h);
    for (int at = 0; good && !found && at + (int)sizeof LINE - 1 <= size; ++at) {
        u32 n = 0;
        while (LINE[n] != 0 && piece[at + (int)n] == LINE[n]) ++n;
        found = LINE[n] == 0;
    }
    return found;
}

static u32 number_in_text(const char* text, int got) {
    u32 id = 0;
    for (int i = 0; i < got && i < 5 && text[i] >= '0' && text[i] <= '9'; ++i) id = id * 10u + (u32)(text[i] - '0');
    return id > 60000u ? 0u : id;
}
static void ids_again() { ids_at = 0; ids_there = 0; }
static void ids_step() {                                            // a place a frame: each reads a tape's file
    if (ids_at >= (u32)PLACES) return;
    char text[32], path[96];
    Op1fTapePlace at;
    at.places = at.there = at.loaded = 0;
    int got = op1f_tape_place(CARD, ids_at, TAPE_KEY, &at, text, sizeof text);
    if (got == OP1F_NOT_NOW) return;
    ids[ids_at] = at.loaded ? kept.tape : at.there ? number_in_text(text, got) : 0u;
    if (at.there) ids_there |= 1u << ids_at;
    else { place_file(path, "in", ids_at); if (FILE_SIZE(path) >= 0) REMOVE_FILE(path); }   // its tape was taken off again
    if (++ids_at == (u32)PLACES) ids_known = 1;
}
static int loaded_place() {                                         // -1 not now, PLACES none
    for (u32 p = 0; p < (u32)PLACES; ++p) {
        Op1fTapePlace at;
        at.places = at.there = at.loaded = 0;
        if (op1f_tape_place(CARD, p, 0, &at, 0, 0) == OP1F_NOT_NOW) return -1;
        if (at.loaded) return (int)p;
    }
    return PLACES;
}

static u32 tape_known;                                              // the first tape was met
static u32 bringing, bring_all;                                     // a file taken apart; the tape is the one that was loaded: for all its slots at once
static u32 bring_files;                                             // the tape's own slots, whose files are another tape's: copies for this one
static u32 bring_keep;                                              // a copy: the tape it was made from
static ByTape shared;                                               // those slots, as they were
static u32 disk_was;
static char bring_path[96];
static void flush() {                                               // what plays now, into its files
    for (u32 s = 0; s < 2u; ++s) if (kept.live[s] != 0u && stale[s] == 0u && seq_ask == 0u) keep_live(s);
    write_names();
}
static void new_id() { kept.next = (u16)(kept.next + 1u); kept.tape = kept.next; tape_untold = 1; kept_dirty = 1; }
static bool follow_tape() {                                         // false: not now, and nothing after it either
    if (bringing != 0u) {
        if (!in_step()) return false;
        bringing = 0;
        REMOVE_FILE(bring_path);
        if (bring_files != 0u) {
            char key[40], path[96];
            for (u32 i = 0; i < 16u; ++i) {
                Plays* q = &shared.slot[i];
                if (q->own == 0u || q->file == kept.tape) continue;
                slot_key(key, i, 0);
                slot_file(path, q->file, key);
                if (in.got.slot[i].own == 0u && FILE_SIZE(path) > 0) continue;   // not copied: as it was, and again when the tape is loaded
                q->file = kept.tape;
                q->types = in.got.slot[i].types;
                if (kept.since[i] == kept.tape && kept.slot[i].own != 0u) { kept.slot[i].file = q->file; kept.slot[i].types = q->types; }
            }
            copy(&in.got, &shared, sizeof shared);
        }
        copy(&here, &in.got, sizeof here);
        write_tape(kept.tape, true);
        u32 many_own = 0, left_as = 0;
        for (u32 i = 0; i < 16u; ++i) {
            many_own += here.slot[i].own;
            if (bring_all == 0u || bring_files != 0u) continue;
            if (bring_keep != 0u && kept.since[i] != bring_keep) { left_as |= 1u << i; continue; }   // a copy made while the slot played what is not its tape's
            kept.since[i] = kept.tape;
            copy(&kept.slot[i], &here.slot[i], sizeof(Plays));
            find_loaded(i);
        }
        for (u32 k = 0; k < 2u; ++k) if (bring_all != 0u && bring_files == 0u && (kept.live[k] == 0u || !(left_as >> (k * 8u + kept.live[k] - 1u) & 1u))) stale[k] = 1;
        bring_files = 0;
        kept_dirty = 1;
        op1f_log(3, LOG, __LINE__, "tape %i: %i sequencer(s) taken from a file", kept.tape, many_own);
    }
    u32 how = tape_told;
    if (how != 0u && &op1f_tape_aside != 0 && op1f_tape_aside() != 0) { tape_told = how = 0; }   // one beside the tape: its sounds do not come
    if (how != 0u) {
        char text[32];
        int got = op1f_value_get(CARD, OP1F_KEEP_TAPE, 0, TAPE_KEY, text, sizeof text), place = loaded_place();
        if (got == OP1F_NOT_NOW || place < 0) return false;
        u32 id = number_in_text(text, got);
        tape_told = 0;
        if (id > kept.next) { kept.next = (u16)id; kept_dirty = 1; }
        bool fresh = how == (u32)OP1F_KEPT_MADE && id == 0u;        // a new tape
        bool twin = how == (u32)OP1F_KEPT_MADE && id != 0u;         // a copy, with the id of the tape it was made from
        for (u32 p = 0; id != 0u && p < (u32)PLACES; ++p) if ((int)p != place && ids[p] == id) twin = true;   // or brought beside its original
        place_file(bring_path, "in", (u32)place);
        bool brought = FILE_SIZE(bring_path) > 0;
        if (fresh && brought) { REMOVE_FILE(bring_path); brought = false; }
        u32 was = kept.tape;
        if (tape_known == 0u && id == 0u && !brought) {             // the start: the last tape, its id not written, or from version 1
            if (kept.tape == 0u && any_own()) need_tape();
            tape_untold = kept.tape != 0u;
            read_tape(kept.tape);
        } else if (id != kept.tape || twin || brought) {
            if (kept.tape != 0u) {                                  // the tape left keeps what its slots play
                flush();
                for (u32 i = 0; i < 16u; ++i) if (kept.since[i] == (u32)LOOSE && sounds_came == 0u) loose_of[i] = (u16)kept.tape;
                if (how == (u32)OP1F_KEPT_MADE && !per_tape_off()) for (u32 i = 0; i < 16u; ++i) if (kept.since[i] == (u32)LOOSE && loose_of[i] == kept.tape) {
                    copy_slot(i, &kept.slot[i], kept.tape);         // the one just made begins as this one is
                    kept.since[i] = kept.tape;
                    loose_of[i] = 0;
                }
                write_tape(kept.tape, false);
            }
            sounds_came = 0;
            sounds_ms = now_ms;
            read_tape(id);
            tape_untold = 0;
            kept.tape = (u16)id;
            if (brought || (twin && here.mark == MARK_TAPE)) {
                if (!brought) { PRINT(bring_path, sizeof bring_path, "%scopy.json", ROOT); pack_up(&here, bring_path); }
                new_id();
                in_begin(bring_path, kept.tape);
                bringing = 1;
                bring_all = id == was || tape_known == 0u;
                bring_keep = !brought && tape_known != 0u ? was : 0u;
            } else if (twin || (id == 0u && any_own())) new_id();
            if (fresh) for (u32 i = 0; i < 16u; ++i) kept.since[i] = kept.tape;   // it begins with what plays
            kept_dirty = 1;
            op1f_log(3, LOG, __LINE__, "tape %i%s: %s", kept.tape, brought ? " from the computer" : twin ? ", a copy" : "", here.mark == MARK_TAPE ? "it keeps its slots" : "nothing kept with it");
        } else if (tape_known == 0u) read_tape(id);
        tape_known = 1;
        if (bringing == 0u && kept.tape != 0u) {                    // made from another tape, by this version or by one before it
            u32 others = 0;
            tape_now(&shared);
            for (u32 i = 0; i < 16u; ++i) if (shared.slot[i].own != 0u && shared.slot[i].file != kept.tape) ++others;
            PRINT(bring_path, sizeof bring_path, "%scopy.json", ROOT);
            if (others != 0u && pack_up(&shared, bring_path)) {
                in_begin(bring_path, kept.tape);
                bringing = bring_files = 1;
                op1f_log(3, LOG, __LINE__, "tape %i: files of its own for %i slot(s)", kept.tape, others);
            }
        }
        ids_again();
        if (bringing != 0u) return false;
    }
    if (tape_untold != 0u) {
        char text[12];
        PRINT(text, sizeof text, "%i", kept.tape);
        int answer = op1f_value_set(CARD, OP1F_KEEP_TAPE, 0, TAPE_KEY, text);
        if (answer == OP1F_NOT_NOW) return true;
        tape_untold = 0;
        ids_again();
        if (answer < 0) op1f_log(2, LOG, __LINE__, "the tape did not take its id (%i)", answer);
        else { tape_write = 1; KEY_THREAD_WAKE(); }
    }
    return true;
}
static bool computer_left() {                                       // the MTP mode ended: a file for the tape that is loaded all along; false: not now
    int place = loaded_place();
    if (place < 0) return false;
    char path[96];
    place_file(path, "in", (u32)place);
    if (place < (int)PLACES && FILE_SIZE(path) > 0 && tape_told == 0u) tape_told = OP1F_KEPT_LOADED;
    ids_again();
    return true;
}
static void own_pick(u32 i) {                                       // the owner put a sound on it himself: the slot is this tape's, with what it plays
    if (kept.live[i >> 3] == (i & 7u) + 1u && stale[i >> 3] == 0u) files_of(i, kept.tape); else copy_slot(i, &kept.slot[i], kept.tape);
    kept.since[i] = kept.tape;
    loose_of[i] = 0;
}
static void follow_sounds() {                                       // a sound on a slot: the owner's own pick, or the tape's
    u32 mine = claims, told = slots_told;
    if (mine != 0u) { claims = claims & ~mine; for (u32 i = 0; i < 16u; ++i) if ((mine >> i & 1u) && kept.since[i] != kept.tape) own_pick(i); kept_dirty = 1; }
    if (told == 0u) return;
    slots_told = slots_told & ~told;
    for (u32 i = 0; i < 16u; ++i) if ((told >> i & 1u) && kept.since[i] != kept.tape) {
        if (kept.live[i >> 3] == (i & 7u) + 1u && stale[i >> 3] == 0u && seq_ask == 0u) keep_live(i >> 3, true);
        if (kept.since[i] == (u32)LOOSE) settle_loose(i);
        sounds_came = 1;
        sounds_ms = now_ms;
        kept.since[i] = kept.tape;
        if (here.mark == MARK_TAPE) copy(&kept.slot[i], &here.slot[i], sizeof(Plays)); else clear(&kept.slot[i], sizeof(Plays));
        find_loaded(i);
        if (kept.live[i >> 3] == (i & 7u) + 1u) stale[i >> 3] = 1;
        kept_dirty = 1;
        op1f_log(3, LOG, __LINE__, "%s slot %i: tape %i's, %s", i >> 3 ? "drum" : "synth", (i & 7u) + 1u, kept.tape, kept.slot[i].own ? "with its sequencer" : "no sequencer");
    }
}
static void scan() {                                                // the names on the disk, one folder a frame
    char* listed = (char*)op1f_memory(CARD, 1);
    if (listed == 0) return;                                        // not given yet; never given: the unit stays as it is
    if (scan_step == 0u) {
        int got = op1f_folders(CARD, scan_side, listed, LISTED);
        if (got == OP1F_NOT_NOW) return;
        const char* s = listed;
        for (int i = 0; i < got; ++i) { add_folder(scan_side, s, LIVE); s += length(s) + 1u; }
        if (++scan_side == 2u) scan_step = 1;
        return;
    }
    while (scan_folder < (u32)FOLDERS && folders[scan_folder].state != LIVE) ++scan_folder;
    if (scan_folder < (u32)FOLDERS) {
        const Folder* f = &folders[scan_folder];
        int got = op1f_list_in(CARD, f->side, f->name, listed, LISTED);
        if (got == OP1F_NOT_NOW) return;
        const char* s = listed;
        u32 place = 0;
        for (int i = 0; i < got; ++i) {
            u32 n = length(s);
            if (n > 5u && n - 5u < (u32)NAME && same(s + n - 5u, ".json")) {
                while (place < (u32)PRESETS && presets[place].state != FREE_PLACE) ++place;
                if (place == (u32)PRESETS) break;
                Preset* p = &presets[place];
                put(p->name, 0, n - 4u, s);
                put(p->disk, 0, n - 4u, s);
                p->side = f->side;
                p->folder = p->in = (u8)scan_folder;
                p->state = LIVE;
            }
            s += n + 1u;
        }
        ++scan_folder;
        return;
    }
    read_kept();
    op1f_log(3, LOG, __LINE__, "%i synth and %i drum slot presets on the disk", many(0), many(1));
    scanned = 1;
}

// The disk brought in line with the names: files removed, folders made, files moved or renamed, folders renamed, removed.
static bool move(u32 side, const char* from, const char* to, const char* tail) {
    char a[96], b[96];
    if (!path_in(a, side, from) || !path_in(b, side, to)) return false;
    put(a, length(a), 96, tail);
    put(b, length(b), 96, tail);
    return FILE_SIZE(a) < 0 || RENAME(a, b) != 0;
}
static void remove_tail(u32 side, const char* file, const char* tail) {
    char name[64];
    put(name, put(name, 0, 64, file), 64, tail);
    op1f_remove(CARD, side, name);
}
static u32 changes_seen;
static void follow() {
    char from[64], to[64], path[96];
    bool again = false;
    for (u32 i = 0; i < (u32)PRESETS; ++i) if (presets[i].state == GONE) {
        preset_file(from, i, false, "");
        remove_tail(presets[i].side, from, ".json");
        remove_tail(presets[i].side, from, ".raw");
        remove_tail(presets[i].side, from, ".seq");
        op1f_log(3, LOG, __LINE__, "'%s' deleted", from);
        presets[i].state = FREE_PLACE;
    }
    for (u32 i = 0; i < (u32)FOLDERS; ++i) if (folders[i].state == NEW_ONE && path_in(path, folders[i].side, 0)) {
        u32 at = put(path, length(path), 96, folders[i].disk);
        put(path, at, 96, "/");
        MAKE_FOLDERS(path);
        folders[i].state = LIVE;
    }
    for (u32 i = 0; i < (u32)PRESETS; ++i) {
        Preset* p = &presets[i];
        if (p->state != LIVE || (same(p->name, p->disk) && p->folder == p->in)) continue;
        bool clear = true;                                          // a file still to be moved may hold that name: later, then
        for (u32 k = 0; k < (u32)PRESETS; ++k) if (k != i && presets[k].state != FREE_PLACE && presets[k].in == p->folder && same(presets[k].disk, p->name)) clear = false;
        if (!clear) { again = true; continue; }
        preset_file(from, i, false, "");
        preset_file(to, i, true, "");
        bool made = move(p->side, from, to, ".raw") && move(p->side, from, to, ".seq") && move(p->side, from, to, ".json");
        op1f_log(made ? 3 : 2, LOG, __LINE__, "'%s' moved to '%s': %s", from, to, made ? "done" : "failed");
        put(p->disk, 0, NAME, p->name);
        p->in = p->folder;
        kept_dirty = 1;
    }
    for (u32 i = 0; i < (u32)FOLDERS; ++i) {
        Folder* f = &folders[i];
        if (f->state == GONE) {
            int got = op1f_remove_folder(CARD, f->side, f->disk);
            op1f_log(got == 0 ? 3 : 2, LOG, __LINE__, "folder '%s' removed (%i)", f->disk, got);
            f->state = FREE_PLACE;
        } else if (f->state == LIVE && !same(f->name, f->disk)) {
            char other[96];
            if (!path_in(path, f->side, 0) || !path_in(other, f->side, 0)) continue;
            put(path, length(path), 96, f->disk);
            put(other, length(other), 96, f->name);
            int made = RENAME(path, other);
            op1f_log(made ? 3 : 2, LOG, __LINE__, "folder '%s' renamed '%s': %s", f->disk, f->name, made ? "done" : "failed");
            put(f->disk, 0, FNAME, f->name);
            kept_dirty = 1;
        }
    }
    if (again) --changes_seen;
}

extern "C" void slot_presets_frame(const Op1fFrame* now) OP1F_NAMED("slot_presets_frame");
extern "C" void slot_presets_frame(const Op1fFrame* now) {
    if (pool == 0) pool = (Pool*)op1f_memory(CARD, 0);
    if (now->disk != 0u) { disk_was = 1; return; }
    if (!scanned) { scan(); return; }
    if (disk_was != 0u) { if (!computer_left()) return; disk_was = 0; }
    if (!follow_tape()) return;
    ids_step();
    follow_sounds();
    if (changes_seen != changes) { changes_seen = changes; follow(); }
    load_wanted(0);
    load_wanted(1);
    now_ms = now->ms;
    follow_slot();
    save(now);
    if (flush_ask != 0u && seq_ask == 0u) { flush_ask = 0; flush(); kept_dirty = 1; }
    write_kept();
}
