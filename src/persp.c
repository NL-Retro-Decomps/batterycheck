/* cflags: /Od /Oi */
/* The textured background in perspective.
 *
 * CONFIRMED: compiled without optimization: it saves registers it does not need, jumps to jumps, and reads every variable from the stack.
 * There a variable's place in the stack follows a hash of its name, so the names here are chosen to give the game's order. They fit; they are
 * not known to be the original ones. The game's frame has room for two more variables than are used: `rel` and `nxt`. */
#include <stdlib.h>
#include <windows.h>

typedef struct LevelLayers { char pad_00[0x138]; int autox[8]; int autoy[8]; } LevelLayers;
extern LevelLayers lvl_layers_4a1513;   /* 0x4a1513 */
extern int dword_4db260;                /* 0x4db260 */
extern int dword_4db264;                /* 0x4db264 */
extern int game_ticks;                  /* 0x4b11c0 */
extern int layer_scrollx_46eee0[8];     /* 0x46eee0 */
extern int layer_scrolly_46eea0[8];     /* 0x46eea0 */
extern int vp_h_470f70;                 /* 0x470f70 */
extern int vp_w_471080;                 /* 0x471080 */
extern int layer_masks_4710a0[8][32][32]; /* 0x4710a0 */
extern int persp_shade_4af560[];        /* 0x4af560 */
extern unsigned char tex_bg_4b1400[];   /* 0x4b1400 */
extern unsigned char shade_4d5900[];    /* 0x4d5900 */
extern const __int64 persp_step_446400; /* 0x446400 */
int fixmul(int a, int b);
void persp_shade_build(void);

/* 0x40d2b0: draw a layer as a floor and a ceiling with the 256 x 256 texture tex_bg_4b1400, two screen lines at a time
 *
 * Only where the layer's masks have a bit, 32 pixels per bit. The distance is 0x3c0000 / (lines from the middle + 8). 16 texels are read per
 * 32 pixels; the second line is the first one with 1 added and subtracted in turn.
 * STRONGLY SUPPORTED: that the inner part was __asm: it uses rcr, rol and MMX, which this compiler does not write by itself. */
void layer_draw_persp_mmx(int layer, int player)
{
    int map_y;
    int dy;
    int middle;
    int sy;
    int top;
    int y;
    int w;
    int x0;
    unsigned char *dest;
    int time;
    int pitch32;

    dest = (unsigned char *)dword_4db264;
    pitch32 = dword_4db260 << 5;
    map_y = 0;
    time = game_ticks << 16;
    x0 = layer_scrollx_46eee0[4] + fixmul(time, lvl_layers_4a1513.autox[layer]);
    sy = layer_scrolly_46eea0[4] + fixmul(time, lvl_layers_4a1513.autoy[layer]);
    middle = vp_h_470f70 / 2;
    top = -middle;
    w = (vp_w_471080 + 31) >> 5;
    persp_shade_build();
    y = 0;
    dy = top;
    while (y < vp_h_470f70) {
        int yend;
        int m;
        int du;
        int *maskp;
        int i;
        int v;
        int u;
        int du32;
        int w2;
        int bits;
        int light;

        maskp = layer_masks_4710a0[layer][map_y];
        map_y++;
        yend = y + 32;
        for (i = w - 1; i >= 0; i--)
            if (maskp[i])
                goto draw;
        y = yend;
        dy += 32;
        dest += pitch32;
        continue;
    draw:
        for (; y < yend; y += 2, dy += 2, dest += dword_4db260 * 2) {
            int ya;
            int dist;

            m = 0;
            for (i = w - 1; i >= 0; i--) {
                m += m;
                if (maskp[i] & 0xc0000000)
                    m++;
                maskp[i] <<= 2;
            }
            ya = abs(dy);
            dist = 0x3c0000 / (ya + 8);
            light = persp_shade_4af560[y] >> 1;
            __asm {
        mov edi, vp_w_471080
        mov esi, x0
        shr edi, 1
        mov ecx, dy
        imul edi, dist
        imul ecx, dist
        shl ecx, 5
        sub esi, edi
        mov u, esi
        add ecx, sy
        mov v, ecx
        mov eax, dist
        mov ebx, eax
        shl ebx, 5
        mov du, eax
        mov du32, ebx
            }
            {
                unsigned char line_buf[17];
                int dstep;
                int prev;
                int x;
                unsigned char *d2;
                int cu;
                int acc;
                int offs[16];
                unsigned char *d;

                bits = m;
                w2 = vp_w_471080;
                d = dest;
                d2 = dest + dword_4db260;
                prev = 0;
                dstep = du << 1;
                acc = dstep + 0x8000;
                for (i = 0; i < 16; i++) {
                    cu = acc >> 16;
                    acc += dstep;
                    offs[i] = cu - prev;
                    prev = cu;
                }
                __asm {
    L1:
        mov edi, u
        mov eax, bits
        shr eax, 1
        mov ebx, du32
        mov bits, eax
        jb L2
        add edi, ebx
        mov eax, d
        mov ebx, d2
        mov u, edi
        add eax, 32
        mov ecx, w2
        add ebx, 32
        mov d, eax
        sub ecx, 32
        mov d2, ebx
        mov w2, ecx
        jg L1
        jmp next
    L2:
        mov esi, v
        shr edi, 16
        xor eax, eax
        shr esi, 8
        mov ah, byte ptr light
        and esi, 0ff00h
        and edi, 255
        add esi, offset tex_bg_4b1400
        xor edx, edx
        xor ebx, ebx
        mov dl, [edi+esi]
        add edi, offs[0]
        mov bl, byte ptr shade_4d5900[eax+edx]
        and edi, 255
        xor edx, edx
        xor ecx, ecx
        mov dl, [edi+esi]
        add edi, offs[4]
        and edi, 255
        mov ch, byte ptr shade_4d5900[eax+edx]
        or ebx, ecx
        xor edx, edx
        shl ebx, 16
        mov dl, [edi+esi]
        add edi, offs[8]
        xor ecx, ecx
        and edi, 255
        mov cl, byte ptr shade_4d5900[eax+edx]
        or ebx, ecx
        xor edx, edx
        mov dl, [edi+esi]
        add edi, offs[12]
        and edi, 255
        xor ecx, ecx
        mov ch, byte ptr shade_4d5900[eax+edx]
        xor edx, edx
        or ebx, ecx
        mov dl, [edi+esi]
        rol ebx, 16
        add edi, offs[16]
        mov dword ptr line_buf[0], ebx
        and edi, 255
        xor ecx, ecx
        xor ebx, ebx
        mov cl, byte ptr shade_4d5900[eax+edx]
        xor edx, edx
        or ebx, ecx
        mov dl, [edi+esi]
        add edi, offs[20]
        xor ecx, ecx
        and edi, 255
        mov ch, byte ptr shade_4d5900[eax+edx]
        xor edx, edx
        or ebx, ecx
        mov dl, [edi+esi]
        shl ebx, 16
        add edi, offs[24]
        xor ecx, ecx
        and edi, 255
        mov cl, byte ptr shade_4d5900[eax+edx]
        xor edx, edx
        or ebx, ecx
        mov dl, [edi+esi]
        add edi, offs[28]
        xor ecx, ecx
        mov ch, byte ptr shade_4d5900[eax+edx]
        and edi, 255
        or ebx, ecx
        rol ebx, 16
        mov dword ptr line_buf[4], ebx
        xor edx, edx
        xor ebx, ebx
        mov dl, [edi+esi]
        add edi, offs[32]
        xor ecx, ecx
        and edi, 255
        mov cl, byte ptr shade_4d5900[eax+edx]
        or ebx, ecx
        xor edx, edx
        mov dl, [edi+esi]
        add edi, offs[36]
        and edi, 255
        xor ecx, ecx
        mov ch, byte ptr shade_4d5900[eax+edx]
        or ebx, ecx
        shl ebx, 16
        xor edx, edx
        mov dl, [edi+esi]
        add edi, offs[40]
        and edi, 255
        xor ecx, ecx
        mov cl, byte ptr shade_4d5900[eax+edx]
        xor edx, edx
        or ebx, ecx
        mov dl, [edi+esi]
        add edi, offs[44]
        xor ecx, ecx
        and edi, 255
        mov ch, byte ptr shade_4d5900[eax+edx]
        or ebx, ecx
        rol ebx, 16
        mov dword ptr line_buf[8], ebx
        xor edx, edx
        xor ebx, ebx
        mov dl, [edi+esi]
        add edi, offs[48]
        xor ecx, ecx
        and edi, 255
        mov cl, byte ptr shade_4d5900[eax+edx]
        or ebx, ecx
        xor edx, edx
        mov dl, [edi+esi]
        add edi, offs[52]
        and edi, 255
        xor ecx, ecx
        mov ch, byte ptr shade_4d5900[eax+edx]
        or ebx, ecx
        xor edx, edx
        shl ebx, 16
        mov dl, [edi+esi]
        add edi, offs[56]
        xor ecx, ecx
        and edi, 255
        mov cl, byte ptr shade_4d5900[eax+edx]
        or ebx, ecx
        xor edx, edx
        mov dl, [edi+esi]
        add edi, offs[60]
        and edi, 255
        xor ecx, ecx
        mov ch, byte ptr shade_4d5900[eax+edx]
        or ebx, ecx
        rol ebx, 16
        xor edx, edx
        mov dword ptr line_buf[12], ebx
        mov dl, [edi+esi]
        mov bl, byte ptr shade_4d5900[eax+edx]
        mov byte ptr line_buf[16], bl
        cmp w2, 32
        jl tail
        mov edi, d
        mov esi, d2
        movq mm0, qword ptr line_buf[0]
        pcmpeqd mm6, mm6
        movq mm1, qword ptr line_buf[1]
        psllw mm6, 15
        movq mm4, qword ptr line_buf[8]
        psrlw mm6, 8
        movq mm5, qword ptr line_buf[9]
        paddb mm1, mm0
        packuswb mm6, mm6
        paddb mm5, mm4
        psrlw mm1, 1
        por mm4, mm6
        psrlw mm5, 1
        por mm1, mm6
        por mm0, mm6
        movq mm3, mm1
        movq mm7, qword ptr persp_step_446400
        punpckhbw mm1, mm0
        punpcklbw mm0, mm3
        por mm5, mm6
        movq [edi], mm0
        movq mm3, mm5
        movq [edi+8], mm1
        punpckhbw mm5, mm4
        mov eax, du32
        mov ebx, u
        movq [edi+24], mm5
        punpcklbw mm4, mm3
        add ebx, eax
        lea ecx, [edi + 32]
        movq [edi+16], mm4
        paddb mm0, mm7
        mov u, ebx
        lea edx, [esi + 32]
        movq [esi], mm0
        paddb mm1, mm7
        mov d, ecx
        mov eax, w2
        movq [esi+8], mm1
        paddb mm4, mm7
        mov d2, edx
        sub eax, 32
        movq [esi+16], mm4
        paddb mm5, mm7
        mov w2, eax
        movq [esi+24], mm5
        jg L1
        jmp next
                }
            tail:
                {
                    int n;

                    n = 0;
                    for (x = 0; x < 16; x += 4)
                        *(unsigned int *)(line_buf + x) |= 0x80808080;
                    for (x = 0; x < w2 - 1; x += 2, n++) {
                        int rel;
                        int nxt;
                        unsigned char next;
                        unsigned char p1;
                        unsigned char b;

                        p1 = line_buf[n];
                        next = line_buf[n + 1];
                        b = (p1 + next) >> 1;
                        d[x] = p1;
                        d[x + 1] = b;
                        p1++;
                        d2[x] = p1;
                        b--;
                        d2[x + 1] = b;
                    }
                    u += du32;
                    d += 32;
                    d2 += 32;
                    w2 -= 32;
                }
            next:;
            }
        }
    }
    __asm emms
}
