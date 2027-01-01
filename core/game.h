// What the 3DS app sees of a recompiled game.
#pragma once
typedef struct {
    unsigned short *planes;      // 4 depth planes, 256x256 RGB5A1 each, rows 0-223 used
    unsigned char *bright;       // brightness 0-15 for each row; +16 when it is 512 columns wide (plane 0 = left half, plane 1 = right half)
    unsigned char *save;         // 8 KiB cartridge RAM
    short *sound;                // ring of 4096 stereo samples
    int *saveDirty, *soundHead, *planeUsed;
} GameView;
// first: an untouched copy of game 1, whose names go into game 2's credits (may be NULL). after: 1 when game 2 follows game 1's ending.
// Starting a game changes its image, so pass a copy.
void game_start(unsigned char *image, int size, unsigned short *planeMem, GameView *view, unsigned char *first, int after);
int game_over(void);                                // 1 once the ending has faded out
int game_load_state(const char *path);              // test support: a state exported by the PC tool
void game_redraw(void);                              // draw every line anew
int game_run_frame(int buttons, int skipPicture);   // 0 while running, otherwise a stop code
int game_pc(void);
int game_fallbacks(void);
int game_lines(void);
const int *game_rows(void); int game_frame(void); int game_night(void);
void game_options(int encounters, int exp, int money, int magnetite, int book, int skills, int gba, int fromIf, int wild, int vision, int coins);   // encounters: 0 normal, 1 half, 2 none, 3 double; gains: 0 normal, 1 twice, 2 four times, 3 half
int game_quick_size(void);                          // quick saves: bytes needed
void game_quick_write(unsigned char *to);
int game_quick_read(const unsigned char *from, int size);   // 0 and no change if the data is damaged
// The Repair Garage (extra.inc), while game_hall() is 2. may/make: 0 yes, 2 chips, 3 level, 4 money, 5 no room, 6 three already, 7 alignment, 8 it went wrong
int game_chips(void); int game_garage_chips(int id); int game_garage_fee(int id); int game_garage_old(int id); int game_garage_way(int id); int game_garage_may(int id); int game_garage_make(int id); int game_garage_reduce(int id); int game_garage_gift(void);
// The demon book. Two copies of 128 bytes, one for each of the games' save slots; keep them beside the save file.
unsigned char *game_book(void);
typedef struct { char name[24]; int id, level, met, takes[16]; } GameFoe;   // takes: per cent of the damage of each kind of attack, -1 reflected, -2 absorbed
int game_foes(GameFoe *out);                        // up to 4 kinds of enemies in the current battle; 0 outside battles
// The player's demons, fusion and the compendium. Demons and classes are numbers; 255 is the last demon that can be fused.
int game_party(int *ids);                            // up to 12 different demons
void game_demon_name(int id, char *to, int size); void game_class_name(int c, char *to, int size);
int game_demon_level(int id); int game_demon_class(int id); int game_class_first(int c); int game_demon_price(int id); int game_money(void); int game_hero_level(void);
int game_demon_takes(int id, int kind);              // as in GameFoe
int game_registered(int id);
int game_owned(int id);                              // with the player now
int game_extra_there(int id);                        // the same, whether the option is on or not
int game_extra(int id);                              // one of the GBA versions' demons, and the option is on
int game_extra_face(int id, unsigned short *px);     // its picture, 80x92 on a texture 128 wide; 0 if it is not one
int game_fuse(int a, int b);                         // the demon they make, or -1; +1024 when the game rolls dice for it. Order can matter
unsigned game_fuse_key(void);                        // changes when the answers may change
int game_buy(int id);                                // 0 = done, 1 = not now, 2 = already there, 3 = level too high, 4 = not enough money, 5 = no room
void game_wild_art(int on);                          // the pictures of wild.bin are in the image, from 0x21B000 or 0x298000 on
int game_special(void);                              // the Special items the player has, a bit each (core/wild.inc)
int game_hall(void); void game_hall_close(void);     // 1 after "Compendium" was chosen in a fusion master's menu, until it is closed. Give the game no buttons meanwhile
// Fusing with the skill choice on: after Yes the game waits until the app has asked which skills the new demon keeps. Give the game no buttons meanwhile.
typedef struct { char name[24]; int from, cost, on; } GameSkill;   // from: 0 = its own, 1-3 = a parent; cost in MP, 0 = none; on: 1 = the game itself would give it
int game_skill_ask(void); int game_skills(GameSkill *out);   // up to 24
int game_skill_most(void); int game_skill_demon(int from);   // how many it can keep; the new demon or a parent
void game_skill_done(const unsigned char *on);       // one byte for each skill
void game_skill_cancel(void);                        // no fusion: as if No had been the answer
// Test support: every n frames, stores checksums of work and video memory. They match the w and v values in the PC logs.
extern int game_plain;   // 1 = no changes to the story, for comparing with older logs
extern int game_check_every, game_check_frame;
extern unsigned long long game_check_work, game_check_video;
// The Debug page (debug.inc). ask: 1 = warp, 2 = fight a demon; 0 = it will happen soon, 1 = not while something else goes on, 2 = only inside
int game_debug_ask(int what, int x, int y, int map, int dir, int foe); int game_debug_waiting(void); void game_debug_stop(void);
void game_debug_set(int switches);                   // 1 HP and MP stay full, 2 enemies have 1 HP, 4 big EXP
int game_debug_heal(void); void game_debug_rich(void);
int game_debug_add(int id);                          // 0 = done, 1 = not now, 2 = already there, 5 = no room
int game_debug_demons(void);                         // how many there are, bosses included
int game_debug_areas(void);   // how many areas the game has
void game_debug_where(int *x, int *y, int *map, int *dir);
int game_debug_place(int i, int *x, int *y, int *map, int *dir);   // terminal i, from 1; 0 = no more
// Recent memories and objectives (memory.inc). Records from the oldest to the newest: length of the record (2 bytes), number of the
// talk (2), place (1, 0 = not known), then its text: 10 ends a line, 12 a page, 1 starts an answer. stamp changes with every change.
const unsigned char *game_memories(int *used, int *stamp);
enum { GAME_MEMORY_SLOTS = 33280 };
unsigned char *game_memory_slots(void);              // the copies for the two save slots; keep them beside the save file
int game_side(int i);                                // side objective i: 0 = never heard of, 1 = open, 2 = done, -1 = no more
int game_flag(int n);                                // one of the running game's story flags
int game_late_news(void);   // 1 = the bag was full and something waits for room, 2 = it is in the bag now, else 0
int game_vision_new(void);   // a Visionary Item of game 1 was just found: its number, else 0
void game_vision_all(void); void game_vision_bought(int first, int rest); int game_casino_coins(void); int game_casino_kind(void); int game_casino_add(int n); int game_garage_mend(int k); int game_vision_broken(int k); int game_vision_state(int i);
int game_begun(void);                                // the hero exists
void game_place_name(int place, char *to, int size);
// The dungeons of game 1 in real 3D (scene.inc). While game_scene returns 1 the corridor is missing from the planes: rows 7-118 are
// see-through where it was, and plane 0 holds only what is to be blended half and half over it.
typedef struct { int x, y, dir, steps, graphics, colours, lamps, planks, busy, near, cut, boards, mist, top, end, tall, door, opens, beams; } GameScene;   // place, direction (0 north, 1 east...), steps and bumps begun; the next two change when the textures do; the ceiling has lamps, as in offices
void game_scene_option(int on);                      // 2: every area, for tests
int game_scene(GameScene *s);
int game_scene_wall(int x, int y, int side);         // 0 none, 1 wall, 2 passage, 3 doorway; -1 when the square is not part of the map
void game_scene_numbers(void); int game_scene_touch(unsigned short *to);                       // reads the area's graphics; slow
void game_scene_texture(unsigned short *to, int far);   // 512x128 RGBA5551: four squares, see sceneNumbers; game 2 has them for 0-2 squares away
const unsigned short *game_scene_mist(void);         // 256x112, to be laid half and half over the view when mist is set (game 2, map 2)
void game_scene_light(int light[4]);                  // brightness of a wall after 0-3 squares
const int *game_scene_bend(void);                    // for each row of the screen the scroll of the corridor, 248 when it is straight
// The sharper picture (sharp.inc): with the option on the pieces of the view are in planes of their own while game_split is not 0
int game_mode(int y);   // the picture mode of a row (7: one turned and stretched picture)
void game_split_option(int on); int game_split(void); int game_page(void);
int game_tile(int x, int y);                         // the tile of the frames' layer there, as in video memory
const unsigned short *game_under(int y);             // a row of the panel without the windows on it
int game_split_panel(void);                          // game 1: the see-through panel with the moon is up
