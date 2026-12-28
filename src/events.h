/* events.h: Events: the level's event map. The variables with their address, then the functions.
 * The event map has one 32-bit word per tile: the low byte is the event, bits 8-9 the difficulty, parameter fields from bit 12 (the JJ2 layout: LIKELY). */

extern unsigned int **event_map_rows;   /* 0x470f74: one row pointer per y */
unsigned int event_difficulty(unsigned int x, unsigned int y);
int event_param(unsigned int x, unsigned int y, int pos, int bits);
unsigned int event_get(unsigned int x, unsigned int y);
void event_set(unsigned int x, unsigned int y, unsigned int word);
void event_spawn(unsigned int x, unsigned int y);
void events_init(int player);
