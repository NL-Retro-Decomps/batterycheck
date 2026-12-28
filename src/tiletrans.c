extern int pitch_4526f8;                /* 0x4526f8 */
extern int dword_4db224;                /* 0x4db224: bits per pixel */
extern unsigned char *tile_gfx_4a93e4[]; /* 0x4a93e4 */
extern unsigned char *tile_alt_4ab3e4[]; /* 0x4ab3e4 */
extern unsigned char trans_lut_4c58e0[256][256]; /* 0x4c58e0 */

/* 0x414cb0: draw a translucent tile, clipped as in tile_block_draw: by the pixels when a side is cut off, else by the runs
 *
 * STRONGLY SUPPORTED: that the inner loop was __asm: it builds the table index in cl and ch and counts in dh and dl */
void tile_draw_translucent(unsigned char *dst, int yclip, int yoff, int xclip, int xoff, int x, int tile)
{
    unsigned char *src = tile_gfx_4a93e4[tile];
    unsigned char *runs = tile_alt_4ab3e4[tile] + 128;
    int rows = 32;

    if (yclip == -1) {
        rows = 32 - yoff;
        src += yoff * 32;
        while (yoff--)
            runs += *runs * 2 + 1;
    } else if (yclip == 1) {
        rows = yoff;
    }
    if (xclip != 0 && (xclip != -1 || xoff > 0) && (xclip != 1 || xoff < 32)) {
        int w = 32;

        if (xclip == -1) {
            w = 32 - xoff;
            dst += dword_4db224 == 16 ? xoff * 2 : xoff;
            src += xoff;
        } else if (xclip == 1) {
            w = xoff;
        }
        while (rows--) {
            unsigned char *next = dst + pitch_4526f8;
            unsigned char *next_src = src + 32;
            int n;

            for (n = w; n; n--) {
                if (*src)
                    *dst = trans_lut_4c58e0[*src][*dst];
                dst++;
                src++;
            }
            dst = next;
            src = next_src;
        }
    } else {
        while (rows--) {
            unsigned char *next = dst + pitch_4526f8;

            __asm {
                mov esi, runs
                mov ebx, src
                mov dl, [esi]
                inc esi
                test dl, dl
                je L19
                mov edi, dst
                xor eax, eax
                xor ecx, ecx
            L17:
                mov al, [esi]
                mov dh, [esi+1]
                add esi, 2
                add ebx, eax
                test dh, dh
                je L19
                add edi, eax
            L18:
                mov cl, [edi]
                mov ch, [ebx]
                inc ebx
                inc edi
                mov cl, byte ptr trans_lut_4c58e0[ecx]
                dec dh
                mov [edi-1], cl
                jg L18
                dec dl
                jg L17
            L19:
                mov runs, esi
            }
            dst = next;
            src += 32;
        }
    }
}
