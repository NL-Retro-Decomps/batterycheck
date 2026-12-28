/* heap.c: Memory.
 * Battery Check (1998), rebuilt to compile to Battery.exe's bytes. Each function has its address above it. */

/* The order of the includes and of the functions is ours: the compiler's code depends on it (docs/MATCHING.md). */
#include "structs.h"
#include "anims.h"
#include "files.h"
#include "sound.h"
#include "level.h"
#include "menu.h"
#include "heap.h"
#include "display.h"
#include "startup.h"
#include "objects.h"
#include "netnode.h"
#include "masks.h"
#include "screen.h"
#include "input.h"
#include "layers.h"
#include "events.h"
#include "particles.h"
#include "dialogs.h"
#include "window.h"
#include "player.h"
#include "stubs.h"
#include "behaviours.h"
#include "helpers.h"

/* 0x42aa40: end pool allocation in mem_pools[idx]: take size (rounded up to 8) from the saved slot */
void pool_end(unsigned char idx, int size)
{
    Pool454970 *p = &mem_pools[idx];
    int slot = pool_slot[idx];

    p->free_size[slot] -= (size + 7) & ~7;
    pool_drop_small(&mem_pools[idx], slot);
}

/* 0x41cf40: allocate (block 0) or resize, zero-filled; fatal on failure */
HLOCAL mem_resize(HLOCAL block, unsigned int size)
{
    HLOCAL p;

    if (block == 0)
        p = LocalAlloc(LMEM_ZEROINIT, size);
    else
        p = LocalReAlloc(block, size, LMEM_MOVEABLE | LMEM_ZEROINIT);
    if (p == 0)
        error_dialog("Could not resize memory block %08X to %u Kb (%u bytes)\nError code %d",
                     block, (size + 512) >> 10, size, GetLastError());
    return p;
}

/* 0x41cfa0 */
HLOCAL mem_release(HLOCAL p)
{
    return LocalFree(p);
}

/* 0x42a350 */
void mem_shutdown(void)
{
    if (mem_mutex)
        CloseHandle(mem_mutex);
    mem_mutex = 0;
    if (mem_heap)
        mem_release(mem_heap);
    mem_4561b8 = 0;
}

/* 0x42a390 */
void *mem_alloc1(unsigned int size)
{
    return mem_alloc(1, size);
}

/* 0x42a3a0 */
void mem_free1(void *p)
{
    mem_free_tagged(1, p, 1);
}

/* 0x42a7d0 */
unsigned int mem_get_heap_size(void)
{
    return mem_heap_size;
}

/* 0x42a7e0: bytes in free blocks */
unsigned int mem_free_total(void)
{
    MemBlock *b;
    unsigned int n;

    n = 0;
    for (b = mem_blocks; b; b = b->next)
        if (!b->tag)
            n += b->size;
    return n;
}

/* 0x42a800: the largest free block */
unsigned int mem_free_largest(void)
{
    MemBlock *b;
    unsigned int n;

    n = 0;
    for (b = mem_blocks; b; b = b->next)
        if (!b->tag && b->size > n)
            n = b->size;
    return n;
}

/* 0x42aab0: shrink all blocks in mem_pools[idx] to used size and reset count */
void pool_trim(unsigned char idx)
{
    int i;
    Pool454970 *p = &mem_pools[idx];

    for (i = 0; i < p->count; i++) {
        int used = p->total_size[i] - p->free_size[i];
        mem_resize_block(p->ptr[i], used, used);
    }
    p->count = 0;
}

/* 0x42a9e0: begin pool allocation in mem_pools[idx], saving slot and offset */
void *pool_begin(unsigned char idx, int size)
{
    Pool454970 *p = &mem_pools[idx];
    void *ret = pool_take(idx, size);
    int slot = pool_last_slot;
    int off = pool_last_offset;

    pool_slot[idx] = slot;
    pool_off[idx] = off;
    p->free_size[slot] = p->total_size[slot] - off;
    return ret;
}

/* 0x42a830: allocate from mem_pools[idx] and compact slot if < 32 bytes remain */
void *pool_alloc(unsigned char idx, int size)
{
    void *ret = pool_take(idx, size);
    int slot = pool_last_slot;
    Pool454970 *p = &mem_pools[idx];

    if (p->free_size[slot] < 32) {
        int i;
        for (i = slot; i < p->count - 1; i++) {
            p->free_size[i] = p->free_size[i + 1];
            p->total_size[i] = p->total_size[i + 1];
            p->ptr[i] = p->ptr[i + 1];
        }
        p->count--;
    }
    return ret;
}

/* 0x42a970: free all tagged blocks for pool idx and reset mem_pools[idx].count */
void pool_free_all(int idx)
{
    MemBlock *b = mem_blocks;
    unsigned char tag = (unsigned char)(idx | 0x80);

    while (b) {
        if ((unsigned char)b->tag == tag)
            mem_free_tagged(tag, (char *)b + 0x10, 1);
        b = b->next;
    }
    mem_pools[idx & 0xff].count = 0;
}

/* 0x42a0c0: dump memory pools and linked list of heap blocks to battery.log */
void mem_dump(void)
{
    MemBlock *b = mem_blocks;
    MemBlock *prev = 0;

    if (heap_dumping)
        return;
    heap_dumping = 1;
    WaitForSingleObject(heap_mutex_4561b0, INFINITE);
    log_printf("MEM: Pools dump");
    log_printf("");
    {
        int i;
        for (i = 0; i < 16; i++) {
            if (mem_pools[i].count) {
                int j;
                log_printf("MEM: -- Pool %2u ---- %2u Blocks ------------", i, mem_pools[i].count);
                for (j = 0; j < mem_pools[i].count; j++)
                    log_printf("MEM: Block %2u @ %08Xh, Size %6u, Free space %6u",
                               j, mem_pools[i].ptr[j], mem_pools[i].total_size[j], mem_pools[i].free_size[j]);
                log_printf("");
            }
        }
    }
    log_printf("MEM: Memory Linked-List Dump");
    log_printf("");
    while (b) {
        log_printf("MEM: Block %08X Size %8u Flags %02X Previous %08X Next %08X",
                   b, b->size, (unsigned char)b->tag, b->prev, b->next);
        if (b->prev != prev
            || (char *)b + b->size > (char *)heap_end
            || ((unsigned int)b->next & 7)
            || (b->next && (char *)b + b->size > (char *)b->next)) {
            log_printf("MEM: Block corrupted, stopping memory dump");
            break;
        }
        prev = b;
        b = b->next;
    }
    ReleaseMutex(heap_mutex_4561b0);
    heap_dumping = 0;
}

/* 0x42a4a0: free a heap block and merge it with free neighbours */
void mem_free_tagged(int tag, void *p, int flag)
{
    if (p) {
        MemBlock *b;
        WaitForSingleObject(heap_mutex_4561b0, INFINITE);
        b = (MemBlock *)p - 1;
        b->tag = 0;
        b->size = (char *)b->next - (char *)b - sizeof(MemBlock);
        if (b->prev && b->prev->tag == 0) {
            b->prev->next = b->next;
            b->next->prev = b->prev;
            b->prev->size = (char *)b->next - (char *)b->prev - sizeof(MemBlock);
            b = b->prev;
        }
        if (b->next && b->next->tag == 0) {
            b->next = b->next->next;
            b->next->prev = b;
            b->size = (char *)b->next - (char *)b - sizeof(MemBlock);
        }
        ReleaseMutex(heap_mutex_4561b0);
    }
}

/* 0x42a3c0: allocate size bytes, zeroed, from the smallest free block that fits; split off the rest */
void *mem_alloc(int tag, unsigned int size)
{
    MemBlock *b = mem_blocks;
    MemBlock *best = 0;
    unsigned int best_size = 0xffffffff;
    unsigned int n = (size + 7) & ~7;

    WaitForSingleObject(heap_mutex_4561b0, INFINITE);
    while (b) {
        if (b->tag == 0 && b->size >= n && b->size < best_size) {
            best_size = b->size;
            best = b;
        }
        b = b->next;
    }
    if (best) {
        void *p = best + 1;
        best->tag = tag;
        best->size = size;
        memset(p, 0, size);
        if ((char *)best->next - (char *)best - n - sizeof(MemBlock) >= 0x18) {
            MemBlock *r = (MemBlock *)((char *)best + n + sizeof(MemBlock));
            r->next = best->next;
            r->prev = best;
            best->next->prev = r;
            r->tag = 0;
            r->size = (char *)best->next - (char *)r - sizeof(MemBlock);
            best->next = r;
        }
        ReleaseMutex(heap_mutex_4561b0);
        return p;
    }
    ReleaseMutex(heap_mutex_4561b0);
    error_dialog("memAlloc() Amnesia Error: Out of memory");
    return 0;
}

/* 0x42a530: resize a heap block in place, up to the next used block; returns the new size */
int mem_resize_block(void *p, int size, int need)
{
    MemBlock *b = (MemBlock *)p - 1;
    unsigned int old = b->size;

    if (old != size) {
        MemBlock *n;
        MemBlock *r;
        unsigned int left;
        WaitForSingleObject(heap_mutex_4561b0, INFINITE);
        for (n = b->next; n->tag == 0; n = n->next)
            ;
        if ((unsigned int)size < old) {
            b->size = size;
            r = (MemBlock *)((char *)b + ((size + 7) & ~7) + sizeof(MemBlock));
            left = (char *)n - (char *)r;
            if (left >= 0x18) {
                r->tag = 0;
                r->next = n;
                r->prev = b;
                n->prev = r;
                if (b)
                    b->next = r;
                r->size = left - sizeof(MemBlock);
            }
            ReleaseMutex(heap_mutex_4561b0);
            return size;
        }
        left = (char *)n - (char *)p;
        if (left < (unsigned int)need)
            return old;
        if (left < (unsigned int)size)
            size = left;
        b->size = size;
        memset((char *)b + old, 0, size - old);
        r = (MemBlock *)((char *)b + ((size + 7) & ~7) + sizeof(MemBlock));
        left = (char *)n - (char *)r;
        if (left >= 0x18) {
            r->tag = 0;
            r->next = n;
            r->prev = b;
            n->prev = r;
            if (b)
                b->next = r;
            r->size = left - sizeof(MemBlock);
        }
        ReleaseMutex(heap_mutex_4561b0);
    }
    return size;
}

/* 0x42a620: free a heap block and take the best fit again, moving the bytes and zeroing what is new */
void *mem_realloc(void *p, unsigned int size)
{
    MemBlock *b = mem_blocks;
    MemBlock *best = 0;
    unsigned int best_size = 0xffffffff;
    MemBlock *old = (MemBlock *)p - 1;
    unsigned int n = (size + 7) & ~7;
    unsigned int old_size;
    unsigned char grow;

    if (!p)
        error_dialog("memReAlloc() can't resize NULL memory block");
    old_size = old->size;
    if (old_size == size)
        return p;
    grow = old_size < size;
    WaitForSingleObject(heap_mutex_4561b0, INFINITE);
    mem_free_tagged(1, p, 0);
    while (b) {
        if (b->tag == 0 && b->size >= n && b->size < best_size) {
            best_size = b->size;
            best = b;
        }
        b = b->next;
    }
    if (best) {
        best->tag = 1;
        best->size = size;
        if ((char *)best->next - (char *)best - n - sizeof(MemBlock) >= 0x18) {
            MemBlock *r = (MemBlock *)((char *)best + n + sizeof(MemBlock));
            r->next = best->next;
            r->prev = best;
            best->next->prev = r;
            r->tag = 0;
            r->size = (char *)best->next - (char *)r - sizeof(MemBlock);
            best->next = r;
        }
        if (old != best) {
            if (grow) {
                fast_memcpy(best + 1, old + 1, old_size);
                memset((char *)(best + 1) + old_size, 0, size - old_size);
            } else {
                fast_memcpy(best + 1, old + 1, size);
            }
        } else if (grow) {
            memset((char *)(best + 1) + old_size, 0, size - old_size);
        }
        ReleaseMutex(heap_mutex_4561b0);
        return best + 1;
    }
    ReleaseMutex(heap_mutex_4561b0);
    error_dialog("Amnesia Error: Out of memory");
    return 0;
}

/* 0x42a8a0: take size bytes (rounded up to 8) from pool idx, adding a 128 KB block when none has room */
void *pool_take(int idx, int size)
{
    unsigned char tag = idx | 0x80;
    Pool454970 *p;
    int n, cnt, i;
    void *ret;

    size = (size + 7) & ~7;
    n = size;
    p = &mem_pools[idx];
    cnt = p->count;
    for (i = 0; i < cnt; i++)
        if (p->free_size[i] >= n)
            break;
    if (i < cnt) {
        int off = p->total_size[i] - p->free_size[i];
        pool_last_slot = i;
        pool_last_offset = off;
        ret = (char *)p->ptr[i] + off;
        p->free_size[i] -= n;
    } else {
        int sz = (n + 0x1ffff) & ~0x1ffff;
        ret = mem_alloc(tag, sz);
        p->ptr[cnt] = ret;
        p->total_size[cnt] = sz;
        p->free_size[cnt] = sz - n;
        p->count++;
        pool_last_slot = cnt;
        pool_last_offset = 0;
    }
    return ret;
}

/* 0x42a230: allocate the game's memory pool: one free block and an end block that is always used */
void mem_init(void)
{
    unsigned int size;

    mem_heap = mem_alloc_zero(heap_want);
    if (!mem_heap)
        error_dialog("Cannot allocate %u.%u MB memory pool", heap_want >> 20, heap_want / 104858 % 10);
    heap_left = heap_want;
    heap_mutex_4561b0 = CreateMutexA(0, TRUE, 0);
    heap_left -= 16;
    mem_blocks = heap_first = (MemBlock *)(((unsigned int)mem_heap + 15) & ~15);
    size = heap_left;
    heap_end = (char *)mem_blocks + size;
    mem_heap_size = size;
    heap_last = (MemBlock *)((char *)heap_end - 16);
    mem_blocks->next = heap_last;
    mem_blocks->prev = 0;
    mem_blocks->size = (char *)heap_last - (char *)mem_blocks - sizeof(MemBlock);
    mem_blocks->tag = 0;
    heap_last->next = 0;
    heap_last->prev = mem_blocks;
    heap_last->size = 0;
    heap_last->tag = 0x7f;
    memset(mem_pools, 0, 0x1840);
    ReleaseMutex(heap_mutex_4561b0);
}

/* 0x41ce20: get size bytes of zeroed memory from Windows; when there is none a dialog lets the user free some */
void *mem_alloc_zero(unsigned int size)
{
    void *p = LocalAlloc(LPTR, size);
    unsigned int t;
    unsigned char full;

    if (p)
        return p;
    log_printf("WIN: Could not allocate %u KB memory block, negotiating with user");
    t = timer_now_in();
    full = video_system == 5;
    if (full)
        display_suspend(0);
    size = DialogBoxParamA(app_instance, MAKEINTRESOURCE(0x8f), main_window, dlg_memory_proc, size);
    if (full)
        display_resume();
    timer_pause += timer_now_in() - t;
    if (size) {
        log_printf("WIN: Memory block succesfully allocated");
        return (void *)size;
    }
    log_printf("WIN: Amnesia Error: Out of memory, user canceled memory request");
    program_exit();
    return 0;
}
