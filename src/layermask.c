/* Which parts of the screen each layer has to draw, from layer 0 to layer 7 (LIKELY front to back).
 *
 * STRONGLY SUPPORTED: that the __asm was __asm: 32 routines, one per bit offset, stand in the middle of the function with labels, end in ret,
 * share its variables and are called through a table that the function fills on its first call. C cannot say that. */
#include <windows.h>
#include <string.h>

typedef struct LayerMask {              /* one layer while the lines are being cleared */
    void *shift;                        /* 0x00: the routine for its bit offset */
    int *grid;                          /* 0x04 */
    unsigned int *masks;                /* 0x08 */
    int col;                            /* 0x0c */
    int unused;                         /* 0x10 */
    int upper;                          /* 0x14: screen lines from the upper row of tiles */
    int lower;                          /* 0x18: from the row below it */
    unsigned int mask;                  /* 0x1c */
} LayerMask;
typedef struct Line { unsigned int bits[26]; } Line;

extern void *shift_452750[32];          /* 0x452750 */
extern unsigned char byte_452748;       /* 0x452748 */
extern int vp_h_470f70;                 /* 0x470f70 */
extern int vp_w_471080;                 /* 0x471080 */
extern int screen_height;               /* 0x4db258 */
extern int vp_cols_452710;              /* 0x452710 */
extern int layer_offy_46edc0[8];        /* 0x46edc0 */
extern int layer_offx_46ede0[8];        /* 0x46ede0 */
extern unsigned char layer_vis_46eda8[8]; /* 0x46eda8 */
extern unsigned short (*layer_words)[4]; /* 0x46ef20 */
extern int layer_grid_46ef40[8][256];   /* 0x46ef40 */
extern unsigned int layer_masks_4710a0[8][32][32]; /* 0x4710a0 */
extern unsigned char tile_type_4a2aad[]; /* 0x4a2aad */
extern unsigned char tile_flag_4a8be4[]; /* 0x4a8be4 */
extern unsigned int *tile_alt_4ab3e4[]; /* 0x4ab3e4 */

/* 0x412f70: the masks of all layers for this frame
 *
 * `rows` has a bit for each pixel of 32 screen lines that is still open. For each tile of each layer, front to back, the routine takes the
 * tile's solid pixels out of it; when nothing was open where the tile has pixels, the bit of that line in layer_masks_4710a0 becomes 0 and the
 * tile is not drawn there. `any` loses the columns that a wholly solid tile has closed, so that later layers skip them.
 * LIKELY: a mistake in the original: the last byte of `full` is shifted by the width & 3, not & 7. It shows only at a width that is not a
 * multiple of 8. */
void layer_masks_make(void)
{
    unsigned char flip = byte_452748 == 0;
    int ymax;
    LayerMask layers[8];
    Line rows[32];
    Line full;
    Line any;
    unsigned int see1[4];
    unsigned int see2[4];
    int tile1[4];
    int tile2[4];
    int i;
    int y;
    int k;
    int n;
    int out1;
    int r;
    int out2;
    int skip1;
    int s;
    int skip2;
    unsigned int *runs2;

    n = (vp_h_470f70 + 31) >> 5;
    ymax = n * 32 - 32;
    __asm {
        cmp shift_452750[0], 0
        jne ready
        mov shift_452750[0], offset S0
        mov shift_452750[4], offset S1
        mov shift_452750[8], offset S2
        mov shift_452750[12], offset S3
        mov shift_452750[16], offset S4
        mov shift_452750[20], offset S5
        mov shift_452750[24], offset S6
        mov shift_452750[28], offset S7
        mov shift_452750[32], offset S8
        mov shift_452750[36], offset S9
        mov shift_452750[40], offset S10
        mov shift_452750[44], offset S11
        mov shift_452750[48], offset S12
        mov shift_452750[52], offset S13
        mov shift_452750[56], offset S14
        mov shift_452750[60], offset S15
        mov shift_452750[64], offset S16
        mov shift_452750[68], offset S17
        mov shift_452750[72], offset S18
        mov shift_452750[76], offset S19
        mov shift_452750[80], offset S20
        mov shift_452750[84], offset S21
        mov shift_452750[88], offset S22
        mov shift_452750[92], offset S23
        mov shift_452750[96], offset S24
        mov shift_452750[100], offset S25
        mov shift_452750[104], offset S26
        mov shift_452750[108], offset S27
        mov shift_452750[112], offset S28
        mov shift_452750[116], offset S29
        mov shift_452750[120], offset S30
        mov shift_452750[124], offset S31
        jmp ready
    S0:
        mov ebx, s
        add edi, 4
        cmp skip1, 1
        je A4
    A1:
        mov eax, [esi]
        mov ecx, [edi]
        and eax, ecx
        add esi, 4
        xor ecx, eax
        cmp eax, 1
        adc edx, edx
        mov [edi], ecx
        add edi, 104
        dec ebx
        jne A1
        mov esi, runs2
        mov ebx, r
        mov out1, edx
        and ebx, skip2
        mov edx, 0ffffffffh
        je A3
    A2:
        mov eax, [esi]
        mov ecx, [edi]
        and eax, ecx
        add esi, 4
        xor ecx, eax
        cmp eax, 1
        adc edx, edx
        mov [edi], ecx
        add edi, 104
        dec ebx
        jne A2
    A3:
        mov out2, edx
        ret
    A4:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A5
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        mov ebx, r
        lea edi, [edi + eax*4]
        jmp A2
    A5:
        ret
    S1:
        cmp skip1, 1
        je A9
    A6:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 1
        mov ebx, [esi]
        shr ebx, 31
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A6
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A8
    A7:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 1
        mov ebx, [esi]
        shr ebx, 31
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A7
    A8:
        mov out2, edx
        ret
    A9:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A10
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A7
    A10:
        ret
    S2:
        cmp skip1, 1
        je A14
    A11:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 2
        mov ebx, [esi]
        shr ebx, 30
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A11
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A13
    A12:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 2
        mov ebx, [esi]
        shr ebx, 30
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A12
    A13:
        mov out2, edx
        ret
    A14:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A15
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A12
    A15:
        ret
    S3:
        cmp skip1, 1
        je A19
    A16:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 3
        mov ebx, [esi]
        shr ebx, 29
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A16
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A18
    A17:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 3
        mov ebx, [esi]
        shr ebx, 29
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A17
    A18:
        mov out2, edx
        ret
    A19:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A20
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A17
    A20:
        ret
    S4:
        cmp skip1, 1
        je A24
    A21:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 4
        mov ebx, [esi]
        shr ebx, 28
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A21
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A23
    A22:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 4
        mov ebx, [esi]
        shr ebx, 28
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A22
    A23:
        mov out2, edx
        ret
    A24:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A25
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A22
    A25:
        ret
    S5:
        cmp skip1, 1
        je A29
    A26:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 5
        mov ebx, [esi]
        shr ebx, 27
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A26
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A28
    A27:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 5
        mov ebx, [esi]
        shr ebx, 27
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A27
    A28:
        mov out2, edx
        ret
    A29:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A30
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A27
    A30:
        ret
    S6:
        cmp skip1, 1
        je A34
    A31:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 6
        mov ebx, [esi]
        shr ebx, 26
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A31
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A33
    A32:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 6
        mov ebx, [esi]
        shr ebx, 26
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A32
    A33:
        mov out2, edx
        ret
    A34:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A35
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A32
    A35:
        ret
    S7:
        cmp skip1, 1
        je A39
    A36:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 7
        mov ebx, [esi]
        shr ebx, 25
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A36
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A38
    A37:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 7
        mov ebx, [esi]
        shr ebx, 25
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A37
    A38:
        mov out2, edx
        ret
    A39:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A40
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A37
    A40:
        ret
    S8:
        cmp skip1, 1
        je A44
    A41:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 8
        mov ebx, [esi]
        shr ebx, 24
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A41
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A43
    A42:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 8
        mov ebx, [esi]
        shr ebx, 24
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A42
    A43:
        mov out2, edx
        ret
    A44:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A45
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A42
    A45:
        ret
    S9:
        cmp skip1, 1
        je A49
    A46:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 9
        mov ebx, [esi]
        shr ebx, 23
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A46
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A48
    A47:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 9
        mov ebx, [esi]
        shr ebx, 23
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A47
    A48:
        mov out2, edx
        ret
    A49:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A50
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A47
    A50:
        ret
    S10:
        cmp skip1, 1
        je A54
    A51:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 10
        mov ebx, [esi]
        shr ebx, 22
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A51
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A53
    A52:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 10
        mov ebx, [esi]
        shr ebx, 22
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A52
    A53:
        mov out2, edx
        ret
    A54:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A55
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A52
    A55:
        ret
    S11:
        cmp skip1, 1
        je A59
    A56:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 11
        mov ebx, [esi]
        shr ebx, 21
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A56
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A58
    A57:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 11
        mov ebx, [esi]
        shr ebx, 21
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A57
    A58:
        mov out2, edx
        ret
    A59:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A60
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A57
    A60:
        ret
    S12:
        cmp skip1, 1
        je A64
    A61:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 12
        mov ebx, [esi]
        shr ebx, 20
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A61
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A63
    A62:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 12
        mov ebx, [esi]
        shr ebx, 20
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A62
    A63:
        mov out2, edx
        ret
    A64:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A65
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A62
    A65:
        ret
    S13:
        cmp skip1, 1
        je A69
    A66:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 13
        mov ebx, [esi]
        shr ebx, 19
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A66
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A68
    A67:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 13
        mov ebx, [esi]
        shr ebx, 19
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A67
    A68:
        mov out2, edx
        ret
    A69:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A70
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A67
    A70:
        ret
    S14:
        cmp skip1, 1
        je A74
    A71:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 14
        mov ebx, [esi]
        shr ebx, 18
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A71
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A73
    A72:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 14
        mov ebx, [esi]
        shr ebx, 18
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A72
    A73:
        mov out2, edx
        ret
    A74:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A75
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A72
    A75:
        ret
    S15:
        cmp skip1, 1
        je A79
    A76:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 15
        mov ebx, [esi]
        shr ebx, 17
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A76
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A78
    A77:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 15
        mov ebx, [esi]
        shr ebx, 17
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A77
    A78:
        mov out2, edx
        ret
    A79:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A80
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A77
    A80:
        ret
    S16:
        cmp skip1, 1
        je A84
    A81:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 16
        mov ebx, [esi]
        shr ebx, 16
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A81
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A83
    A82:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 16
        mov ebx, [esi]
        shr ebx, 16
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A82
    A83:
        mov out2, edx
        ret
    A84:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A85
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A82
    A85:
        ret
    S17:
        cmp skip1, 1
        je A89
    A86:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 17
        mov ebx, [esi]
        shr ebx, 15
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A86
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A88
    A87:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 17
        mov ebx, [esi]
        shr ebx, 15
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A87
    A88:
        mov out2, edx
        ret
    A89:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A90
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A87
    A90:
        ret
    S18:
        cmp skip1, 1
        je A94
    A91:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 18
        mov ebx, [esi]
        shr ebx, 14
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A91
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A93
    A92:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 18
        mov ebx, [esi]
        shr ebx, 14
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A92
    A93:
        mov out2, edx
        ret
    A94:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A95
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A92
    A95:
        ret
    S19:
        cmp skip1, 1
        je A99
    A96:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 19
        mov ebx, [esi]
        shr ebx, 13
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A96
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A98
    A97:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 19
        mov ebx, [esi]
        shr ebx, 13
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A97
    A98:
        mov out2, edx
        ret
    A99:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A100
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A97
    A100:
        ret
    S20:
        cmp skip1, 1
        je A104
    A101:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 20
        mov ebx, [esi]
        shr ebx, 12
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A101
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A103
    A102:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 20
        mov ebx, [esi]
        shr ebx, 12
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A102
    A103:
        mov out2, edx
        ret
    A104:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A105
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A102
    A105:
        ret
    S21:
        cmp skip1, 1
        je A109
    A106:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 21
        mov ebx, [esi]
        shr ebx, 11
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A106
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A108
    A107:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 21
        mov ebx, [esi]
        shr ebx, 11
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A107
    A108:
        mov out2, edx
        ret
    A109:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A110
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A107
    A110:
        ret
    S22:
        cmp skip1, 1
        je A114
    A111:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 22
        mov ebx, [esi]
        shr ebx, 10
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A111
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A113
    A112:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 22
        mov ebx, [esi]
        shr ebx, 10
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A112
    A113:
        mov out2, edx
        ret
    A114:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A115
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A112
    A115:
        ret
    S23:
        cmp skip1, 1
        je A119
    A116:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 23
        mov ebx, [esi]
        shr ebx, 9
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A116
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A118
    A117:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 23
        mov ebx, [esi]
        shr ebx, 9
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A117
    A118:
        mov out2, edx
        ret
    A119:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A120
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A117
    A120:
        ret
    S24:
        cmp skip1, 1
        je A124
    A121:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 24
        mov ebx, [esi]
        shr ebx, 8
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A121
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A123
    A122:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 24
        mov ebx, [esi]
        shr ebx, 8
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A122
    A123:
        mov out2, edx
        ret
    A124:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A125
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A122
    A125:
        ret
    S25:
        cmp skip1, 1
        je A129
    A126:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 25
        mov ebx, [esi]
        shr ebx, 7
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A126
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A128
    A127:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 25
        mov ebx, [esi]
        shr ebx, 7
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A127
    A128:
        mov out2, edx
        ret
    A129:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A130
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A127
    A130:
        ret
    S26:
        cmp skip1, 1
        je A134
    A131:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 26
        mov ebx, [esi]
        shr ebx, 6
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A131
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A133
    A132:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 26
        mov ebx, [esi]
        shr ebx, 6
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A132
    A133:
        mov out2, edx
        ret
    A134:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A135
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A132
    A135:
        ret
    S27:
        cmp skip1, 1
        je A139
    A136:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 27
        mov ebx, [esi]
        shr ebx, 5
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A136
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A138
    A137:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 27
        mov ebx, [esi]
        shr ebx, 5
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A137
    A138:
        mov out2, edx
        ret
    A139:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A140
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A137
    A140:
        ret
    S28:
        cmp skip1, 1
        je A144
    A141:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 28
        mov ebx, [esi]
        shr ebx, 4
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A141
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A143
    A142:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 28
        mov ebx, [esi]
        shr ebx, 4
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A142
    A143:
        mov out2, edx
        ret
    A144:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A145
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A142
    A145:
        ret
    S29:
        cmp skip1, 1
        je A149
    A146:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 29
        mov ebx, [esi]
        shr ebx, 3
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A146
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A148
    A147:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 29
        mov ebx, [esi]
        shr ebx, 3
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A147
    A148:
        mov out2, edx
        ret
    A149:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A150
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A147
    A150:
        ret
    S30:
        cmp skip1, 1
        je A154
    A151:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 30
        mov ebx, [esi]
        shr ebx, 2
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A151
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A153
    A152:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 30
        mov ebx, [esi]
        shr ebx, 2
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A152
    A153:
        mov out2, edx
        ret
    A154:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A155
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A152
    A155:
        ret
    S31:
        cmp skip1, 1
        je A159
    A156:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 31
        mov ebx, [esi]
        shr ebx, 1
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, s
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov s, ebx
        test ebx, ebx
        jne A156
        mov esi, runs2
        mov eax, r
        mov out1, edx
        and eax, skip2
        mov edx, 0ffffffffh
        je A158
    A157:
        mov eax, [esi]
        mov ecx, [edi]
        shl eax, 31
        mov ebx, [esi]
        shr ebx, 1
        and eax, ecx
        xor ecx, eax
        add esi, 4
        mov [edi], ecx
        mov ecx, [edi+4]
        and ebx, ecx
        add edi, 104
        or eax, ebx
        xor ecx, ebx
        mov ebx, r
        mov [edi-100], ecx
        dec ebx
        cmp eax, 1
        adc edx, edx
        mov r, ebx
        test ebx, ebx
        jne A157
    A158:
        mov out2, edx
        ret
    A159:
        mov ebx, s
        mov esi, runs2
        cmp ebx, 32
        mov edx, 0ffffffffh
        mov out1, edx
        je A160
        shl ebx, 3
        add edi, ebx
        lea eax, [ebx + ebx*2]
        lea edi, [edi + eax*4]
        jmp A157
    A160:
        ret
    ready:
    }
    for (i = 0; i < 8; i++) {
        layers[i].unused = 0;
        layers[i].upper = layer_offy_46edc0[i] & 31;
        if (layers[i].upper == 0)
            layers[i].upper = 32;
        layers[i].lower = 32 - layers[i].upper;
        layers[i].grid = layer_grid_46ef40[i];
        layers[i].masks = layer_masks_4710a0[i][0];
        layers[i].shift = shift_452750[layer_offx_46ede0[i] & 31];
        layers[i].col = (-layer_offx_46ede0[i] >> 5) < 0 ? 0 : -layer_offx_46ede0[i] >> 5;
        layers[i].mask = -1 << (layer_offx_46ede0[i] & 31);
        if (layers[i].mask == -1)
            layers[i].mask = 0;
    }
    n = vp_w_471080 >> 3;
    memset(full.bits, 0, 104);
    memset(&full.bits[1], 0xff, n);
    ((unsigned char *)&full.bits[1])[n] = 0xff >> (vp_w_471080 & 3);
    for (y = 0; y <= ymax; y += 32) {
        int lay;

        n = min(32, screen_height - y);
        for (i = 0; i < n; i++)
            memcpy(&rows[i], &full, sizeof full);
        for (; i < 32; i++)
            memset(&rows[i], 0, sizeof(Line));
        memcpy(&any, &full, sizeof full);
        for (lay = 0; lay < 8; lay++) {
            unsigned int mask2;
            int *grid;
            LayerMask *l;
            unsigned int *masks;
            unsigned int *any_x;
            unsigned int *rows_x;
            int x;
            unsigned int mask1;

            l = &layers[lay];
            masks = l->masks;
            grid = l->grid;
            rows_x = rows[0].bits - l->col;
            any_x = any.bits - l->col;
            mask1 = l->mask;
            mask2 = ~mask1;
            x = l->col;

            if (layer_vis_46eda8[lay]) {
                int c;

                for (c = 0; c < vp_cols_452710; c++, grid++) {
                    int t1 = grid[0];
                    int t2 = grid[8];

                    if ((t1 | t2) == 0) {
                        x += 4;
                        x &= ~3;
                    } else {
                        unsigned short *p1 = layer_words[t1];
                        unsigned short *p2 = layer_words[t2];
                        int *pa, *pb;

                        for (k = 0; k < 4; k++) {
                            int a = p1[k];
                            int b = p2[k];
                            unsigned char f1 = flip && tile_type_4a2aad[a & 0x3ff] == 1;
                            unsigned char f2 = flip && tile_type_4a2aad[b & 0x3ff] == 1;

                            see1[k] = f1 ? -1 : 0;
                            see2[k] = f2 ? -1 : 0;
                            tile1[k] = f1 ? 0 : a;
                            tile2[k] = f2 ? 0 : b;
                        }
                        pa = c ? tile1 - x : tile1;
                        pb = c ? tile2 - x : tile2;
    __asm {
        jmp L2
    L1:
        mov ebx, masks
        mov eax, x
        inc eax
        xor ecx, ecx
        mov x, eax
        test eax, 3
        mov [ebx+eax*4-4], ecx
        je done
    L2:
        mov edi, any_x
        mov ebx, x
        mov edx, mask1
        mov ecx, pa
        mov esi, [edi+ebx*4]
        and edx, esi
        mov esi, l
        je L8
    L3:
        mov edx, pb
        mov eax, [ecx+ebx*4]
        xor ecx, ecx
        mov ebx, [edx+ebx*4]
        mov edx, 0ffffffffh
        cmp eax, 1
        adc ecx, ecx
        cmp ebx, 1
        adc edx, 0
        mov skip1, ecx
        add ecx, edx
        jg L1
        mov cl, byte ptr tile_flag_4a8be4[eax]
        mov skip2, edx
        and cl, byte ptr tile_flag_4a8be4[ebx]
        jne L4
        mov edx, [esi+20]
        mov ecx, tile_alt_4ab3e4[ebx*4]
        mov ebx, [esi+24]
        mov runs2, ecx
        mov ecx, [esi]
        mov esi, tile_alt_4ab3e4[eax*4]
        mov eax, masks
        mov s, edx
        mov edx, x
        mov edi, rows_x
        lea edi, [edi + edx*4]
        mov r, ebx
        lea esi, [esi + ebx*4]
        mov edx, [eax+edx*4]
        xor edx, 0ffffffffh
        call ecx
        mov edx, x
        mov ecx, masks
        inc edx
        mov eax, out1
        mov ebx, out2
        mov x, edx
        xor eax, 0ffffffffh
        xor ebx, 0ffffffffh
        mov [ecx+edx*4-4], eax
        mov [ecx+edx*4+124], ebx
        test edx, 3
        jne L2
        jmp done
    L4:
        mov esi, any_x
        mov edi, rows_x
        mov ecx, x
        mov s, 32
        mov edx, mask2
        mov eax, mask1
        lea edi, [edi + ecx*4]
        and [esi+ecx*4+4], eax
        and [esi+ecx*4], edx
        test eax, eax
        je L6
    L5:
        mov eax, mask1
        mov ecx, [edi]
        mov ebx, mask2
        and eax, ecx
        mov esi, [edi+4]
        xor ecx, eax
        mov [edi], ecx
        and ebx, esi
        or eax, ebx
        xor esi, ebx
        mov [edi+4], esi
        add edi, 104
        cmp eax, 1
        mov ebx, s
        adc edx, edx
        dec ebx
        mov s, ebx
        jne L5
        mov edi, masks
        mov eax, x
        lea edi, [edi + eax*4]
        mov esi, l
        xor edx, 0ffffffffh
        inc eax
        mov ebx, [edi]
        mov ecx, [esi+20]
        shl ebx, cl
        mov ecx, [esi+24]
        mov esi, edx
        mov x, eax
        shr edx, cl
        mov eax, 1
        shl eax, cl
        or ebx, edx
        mov [edi], ebx
        dec eax
        and esi, eax
        mov ebx, x
        mov [edi+128], esi
        test ebx, 3
        jne L2
        jmp done
    L6:
        add edi, 4
        mov esi, 8
        xor ebx, ebx
        nop
    L7:
        mov eax, [edi]
        mov ecx, [edi+104]
        mov [edi], ebx
        cmp eax, 1
        adc edx, edx
        cmp ecx, 1
        adc edx, edx
        mov [edi+104], ebx
        mov eax, [edi+208]
        mov ecx, [edi+312]
        mov [edi+208], ebx
        cmp eax, 1
        adc edx, edx
        cmp ecx, 1
        adc edx, edx
        mov [edi+312], ebx
        add edi, 416
        dec esi
        jne L7
        mov edi, masks
        mov eax, x
        lea edi, [edi + eax*4]
        mov esi, l
        xor edx, 0ffffffffh
        inc eax
        mov ebx, [edi]
        mov ecx, [esi+20]
        shl ebx, cl
        mov ecx, [esi+24]
        mov esi, edx
        mov x, eax
        shr edx, cl
        mov eax, 1
        shl eax, cl
        or ebx, edx
        mov [edi], ebx
        dec eax
        and esi, eax
        mov ebx, x
        mov [edi+128], esi
        test ebx, 3
        jne L2
        jmp done
    L8:
        mov edx, mask2
        mov eax, [edi+ebx*4+4]
        and edx, eax
        jne L3
        inc ebx
        mov edi, masks
        mov x, ebx
        mov ecx, [esi+20]
        xor edx, edx
        mov eax, [edi+ebx*4-4]
        shl eax, cl
        mov [edi+ebx*4-4], eax
        mov [edi+ebx*4+124], edx
        test ebx, 3
        jne L2
    done:
    }

                        for (k = 0; k < 4; k++) {
                            masks[c * 4 + k] |= see1[k];
                            masks[c * 4 + k + 32] |= see2[k];
                        }
                    }
                }
                l->masks += 32;
                l->grid += 8;
            }
        }
    }
    for (i = 0; i < 8; i++) {
        unsigned int *p = layers[i].masks;
        int up = layers[i].upper;

        for (n = vp_cols_452710 * 4; n; n--)
            *p++ <<= up;
    }
}
