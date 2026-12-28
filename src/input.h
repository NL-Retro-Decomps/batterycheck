/* input.h: Input. The variables with their address, then the functions. */

extern int key_queue_read;              /* 0x453be4 */
extern int key_queue_count;             /* 0x453bdc */
extern char key_queue[256];             /* 0x453448 */
extern int key2_queue_read;             /* 0x453be8 */
extern int key2_queue_count;            /* 0x453be0 */
extern short key2_queue[256];           /* 0x4537c0 */
extern int key_set;                 /* 0x4b11d4 */
extern int joystick_found;              /* 0x4b11d8 */
extern char joystick_enabled;           /* 0x44b874 */
extern char keys_held[0x400];         /* 0x4db2c0 */
extern HHOOK kbd_hook;           /* 0x453788 */
extern LRESULT CALLBACK keyboard_hook(int, WPARAM, LPARAM); /* 0x41f810 */
extern JoyState joy_prev[];      /* 0x453018 */
extern int win_w;                /* 0x4533a0 */
extern int win_h;                /* 0x4533a4 */
extern int mouse_x;              /* 0x44b9f0 */
extern int mouse_y;              /* 0x44b9f4 */
extern int mouse_buttons;        /* 0x452e80 */
extern int mouse_prev;           /* 0x453c10 */
extern int mouse_head;           /* 0x452e84 */
extern int mouse_tail;           /* 0x452e88 */
extern MouseEvent mouse_queue[64]; /* 0x452e8c */
char key_queue_pop(void);
short key2_queue_pop(void);
char joystick_present(UINT n);
void joystick_init(void);
int action_held(int unused, int ctrl);
void keyboard_hook_install(void);
unsigned char joystick_poll(int joy_id, JoyState *out);
void mouse_message(unsigned int wParam, unsigned int lParam);
int joystick_action_held(int player, int action);
LRESULT CALLBACK keyboard_hook(int code, WPARAM wParam, LPARAM lParam);
