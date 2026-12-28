/* masks.h: Level masks: what is solid. The variables with their address, then the functions. */

/* declared here, not at the top: see GOTCHAS (declaration count) */
extern unsigned short **layer_rows;      /* 0x46ee6c: per row, words of 4 tiles */
extern int last_event;           /* 0x4b00f0 */
extern unsigned int *tile_mask[]; /* 0x4ad3e4 */
int mask_solid_at(int x, int y);
int mask_floor_distance(int x, int y, int h);
int mask_solid_row(int x, int w, int y);
