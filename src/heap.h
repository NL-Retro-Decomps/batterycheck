/* heap.h: Memory. The variables with their address, then the functions.
 * The game's heap is one block from the system, split into tagged blocks. */

extern MemBlock *mem_blocks;            /* 0x454964 */
extern HANDLE mem_mutex;                /* 0x4561b0 */
extern unsigned int mem_heap_size;      /* 0x4561b4 */
extern int mem_4561b8;                  /* 0x4561b8 */
extern void *mem_heap;                  /* 0x4561bc */
extern Pool454970 mem_pools[];        /* 0x454970 */
extern int mem_resize_block(void *, int, int); /* 0x42a530 */
extern void *pool_take(int, int);       /* 0x42a8a0 */
extern int pool_last_slot;                /* 0x454958 */
extern int pool_last_offset;                /* 0x454960 */
extern int pool_slot[];          /* 0x4db1e0 */
extern int pool_off[];           /* 0x4db1a0 */
extern unsigned char heap_dumping; /* 0x4561c4 */
extern HANDLE heap_mutex_4561b0;        /* 0x4561b0 */
extern void *heap_end;           /* 0x45495c */
extern unsigned int heap_want;   /* 0x449ad0 */
extern unsigned int heap_left;   /* 0x4561c0 */
extern MemBlock *heap_first;     /* 0x4561b8 */
extern MemBlock *heap_last;      /* 0x454968 */
void *mem_alloc(int tag, unsigned int size);            /* 0x42a3c0 */
void mem_free_tagged(int tag, void *p, int flag);       /* 0x42a4a0 */
HLOCAL mem_resize(HLOCAL block, unsigned int size);
HLOCAL mem_release(HLOCAL p);
void mem_shutdown(void);
void *mem_alloc1(unsigned int size);
void mem_free1(void *p);
unsigned int mem_get_heap_size(void);
unsigned int mem_free_total(void);
unsigned int mem_free_largest(void);
void pool_trim(unsigned char idx);
void *pool_begin(unsigned char idx, int size);
void *pool_alloc(unsigned char idx, int size);
void pool_free_all(int idx);
void mem_dump(void);
void pool_end(unsigned char idx, int size);
void mem_free_tagged(int tag, void *p, int flag);
void *mem_alloc(int tag, unsigned int size);
int mem_resize_block(void *p, int size, int need);
void *pool_take(int idx, int size);
void mem_init(void);
void *mem_realloc(void *p, unsigned int size);
void *mem_alloc_zero(unsigned int size);
