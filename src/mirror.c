#include <windows.h>

extern unsigned char tile_flip_4a26ad[]; /* 0x4a26ad */
typedef struct TilesetInfo {
    char pad_0000[0x404];
    unsigned char flag[0x800];          /* 0x0404 */
    unsigned char *gfx[0x800];          /* 0x0c04 */
    unsigned char *alt[0x800];          /* 0x2c04 */
} TilesetInfo;
extern TilesetInfo tset_info_4a87e0;    /* 0x4a87e0 */
void *pool_alloc(int pool, int size);
void *pool_begin(int pool, int size);
void pool_end(int pool, int size);

/* 0x410cf0: make a mirrored copy, number + 0x400, of each tile the level uses mirrored: its pixels, its line masks and its runs
 *
 * The __asm turns the 32 bits of each mask round through the carry flag */
void tiles_mirror(void)
{
    int cnt;
    unsigned char *q;
    int j;
    int x;
    int k;
    unsigned char *p;
    int i;
    int y;
    unsigned char *d;
    unsigned char n, sum;

    for (i = 0; i < 1024; i++) {
        if (tile_flip_4a26ad[i]) {
            j = i | 0x400;

            tset_info_4a87e0.flag[j] = tset_info_4a87e0.flag[i];
            d = pool_alloc(0, 1024);
            tset_info_4a87e0.gfx[j] = d;
            p = tset_info_4a87e0.gfx[i] + 31;
            for (y = 32; y; y--) {
                for (x = 32; x; x--)
                    *d++ = *p--;
                p += 64;
            }
            tset_info_4a87e0.alt[j] = q = pool_begin(0, 4096);
            p = tset_info_4a87e0.alt[i];
            __asm {
                mov esi, p
                mov edi, q
                xor ecx, ecx
            L1:
                mov eax, [esi]
                xor cl, cl
            L2:
                nop
                add eax, eax
                rcr ebx, 1
                add eax, eax
                rcr ebx, 1
                add eax, eax
                rcr ebx, 1
                add eax, eax
                rcr ebx, 1
                add eax, eax
                rcr ebx, 1
                add eax, eax
                rcr ebx, 1
                add eax, eax
                rcr ebx, 1
                add eax, eax
                rcr ebx, 1
                add cl, 64
                mov [edi], ebx
                jae L2
                add edi, 4
                add esi, 4
                add ch, 8
                jae L1
                mov p, esi
                mov q, edi
            }
            for (y = 32; y; y--) {
                n = *p++;
                sum = 0;
                *q++ = n;
                cnt = n * 2;
                for (k = 0; k < cnt; k++)
                    sum += p[k];
                if (n) {
                    *q++ = 32 - sum;
                    for (k = cnt - 1; k > 0; k--)
                        *q++ = p[k];
                }
                p += cnt;
            }
            pool_end(0, q - tset_info_4a87e0.alt[j]);
        }
    }
}
