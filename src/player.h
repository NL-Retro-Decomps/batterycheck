/* player.h: Player and camera. The variables with their address, then the functions. */

extern int flag_4b1120;                 /* 0x4b1120 */
extern int dword_4d7d00;                /* 0x4d7d00 */
extern int player_view_w;                 /* 0x4b0104 */
extern int player_view_h;                 /* 0x4b0100 */
extern int joystick_action_held(int, int);         /* 0x40f100 */
extern int dword_452280;                /* 0x452280 */
extern int save_h;               /* 0x4dabb0 */
extern int save_pixels;          /* 0x4c1400 */
extern int vp_bytes;             /* 0x4c5428 */
extern int vp_end;               /* 0x4b12e0 */
extern int save_w;               /* 0x4dac40 */
extern int pixel_shift;                  /* 0x4db220 */
extern void __fastcall layer_positions(int, int, int, RECT *); /* 0x414b80 */
extern void hud_draw(int);             /* 0x40beb0 */
void camera_move(int n);                                  /* 0x401000 */
void player_move(int n);                                  /* 0x40af90 */
void player_input_anim(int n);                                  /* 0x409f00
 *
 * differs: 43 rows: operand order of objects[k], the first random number held in edi, two store orders */
void player_reset(int n);
void player_tick(int n);
/* obj_stamper_long's declaration-count tie-break puts it at 5 rows (vs 105) here */
void obj_stamper_long(int n);
/* one more declaration keeps obj_stamper at 6 rows (declsweep: 94 at 0 and
 * 8 extra, 6 at 1-7); the count moved when obj_sucker_orange got its `draw:` label */
void obj_stamper(int n);
int player_object_overlap(Player *p, Object *o);                    /* 0x407cc0 */
int player_touch_object(int n, int a, int b);                     /* 0x40bd00 */
void player_check_touch(int n);
void player_level_reset(int n);
void player_draw(int n);
void player_death(int flag);
void player_find_start(int player_idx);
int player_floor_ahead(void);
void player_input_poll(int p_idx);
void player_anim_choose(Player *p);
int player_touch_object(int n, int a, int b);
void player_view_draw(int n);
void player_anim_set(Player *p, int a, int b);
int player_object_overlap(Player *p, Object *o);
void camera_move(int n);
void player_move(int n);
void player_input_anim(int n);
