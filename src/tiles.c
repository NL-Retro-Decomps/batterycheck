/* cflags: /Od */
/* The tile routines of the software renderer (tile_block_draw) and of the MMX one (tile_block_draw_mmx), hand-written __asm in the original.
 *
 * STRONGLY SUPPORTED: that it was __asm in C functions compiled without optimization. A mask is shifted out through the carry flag and
 * registers are only half set before use, which the compiler never does; every function saves ebx, esi and edi and keeps stack slots for
 * locals it does not use, which /O2 does not; and the statements in front of the block are /Od code.
 *
 * Without optimization the compiler orders the locals by a hash of their names. All ten routines have the same list, so these names are a
 * set that gives the game's order; the original's names are unknown.
 *
 * mask has a bit for each line, the highest one the first: a line with a 0 bit is not drawn. tile_flag_4a8be4 is 1 for a
 * tile without holes. The others have runs in tile_alt_4ab3e4, from byte 128 on: for each line a count, then (skip, length) pairs, where
 * length 32 is a whole line. */

extern int pitch_4526f8;                /* 0x4526f8 */
extern unsigned char *tile_gfx_4a93e4[]; /* 0x4a93e4 */
extern unsigned char tile_flag_4a8be4[]; /* 0x4a8be4 */
extern void *tile_alt_4ab3e4[];         /* 0x4ab3e4 */

/* 0x411b60: draw a tile: the whole tile */
void tile_draw(int tile, char *dst, int mask)
{
    int b;
    int run;
    int odst;
    int src_start;
    int line_src;
    int line_runs;
    int ndst;
    int lines_left;

    __asm {
        mov edx, tile
        mov eax, 32
        mov edi, dst
        mov lines_left, eax
        mov esi, tile_gfx_4a93e4[edx*4]
        mov al, tile_flag_4a8be4[edx]
        mov edx, tile_alt_4ab3e4[edx*4]
        add edx, 128
        test al, al
        je L3
        mov eax, pitch_4526f8
        mov edx, 32
    L1:
        shl mask, 1
        jae L2
        mov ebx, [esi]
        mov ecx, [esi+4]
        mov [edi], ebx
        mov [edi+4], ecx
        mov ebx, [esi+8]
        mov ecx, [esi+12]
        mov [edi+8], ebx
        mov [edi+12], ecx
        mov ebx, [esi+16]
        mov ecx, [esi+20]
        mov [edi+16], ebx
        mov [edi+20], ecx
        mov ebx, [esi+24]
        mov ecx, [esi+28]
        mov [edi+24], ebx
        mov [edi+28], ecx
    L2:
        add edi, eax
        add esi, 32
        dec edx
        jne L1
        jmp done
    L3:
        mov ebx, pitch_4526f8
        lea ecx, [esi + 32]
        add ebx, edi
        xor eax, eax
        mov al, [edx]
        mov ndst, ebx
        lea ebx, [edx + eax*2 + 1]
        mov line_src, ecx
        inc edx
        shl mask, 1
        mov line_runs, ebx
        jae L5
        test eax, eax
        je L6
    L4:
        mov cl, [edx+1]
        xor ebx, ebx
        mov bl, [edx]
        add edx, 2
        and ecx, 31
        je L7
        add esi, ebx
        add edi, ebx
        mov ebx, ecx
        shr ecx, 2
        rep movsd
        mov ecx, ebx
        and ecx, 3
        rep movsb
        dec eax
        jne L4
    L5:
        mov edx, line_runs
        nop
    L6:
        mov ecx, lines_left
        mov esi, line_src
        dec ecx
        mov edi, ndst
        mov lines_left, ecx
        jne L3
        jmp done
    L7:
        mov ebx, [esi]
        mov eax, [esi+4]
        mov [edi], ebx
        mov [edi+4], eax
        mov ebx, [esi+8]
        mov eax, [esi+12]
        mov [edi+8], ebx
        mov [edi+12], eax
        mov ebx, [esi+16]
        mov eax, [esi+20]
        mov [edi+16], ebx
        mov [edi+20], eax
        mov ebx, [esi+24]
        mov eax, [esi+28]
        mov [edi+24], ebx
        mov [edi+28], eax
        jmp L6
    done:
    }
}

/* 0x411c80: draw a tile: without its first skip lines */
void tile_draw_clip_top(int skip, int tile, char *dst, int mask)
{
    int b;
    int num_rows = 32 - skip;
    int run;
    int odst;
    int src_start;
    int line_src;
    int line_runs;
    int ndst;
    int lines_left;

    __asm {
        mov edx, tile
        mov eax, num_rows
        mov edi, dst
        mov lines_left, eax
        mov esi, tile_gfx_4a93e4[edx*4]
        mov ecx, skip
        shl mask, cl
        shl ecx, 5
        mov al, tile_flag_4a8be4[edx]
        add esi, ecx
        mov edx, tile_alt_4ab3e4[edx*4]
        add edx, 128
        test al, al
        je L3
        mov eax, pitch_4526f8
        mov edx, num_rows
    L1:
        shl mask, 1
        jae L2
        mov ebx, [esi]
        mov ecx, [esi+4]
        mov [edi], ebx
        mov [edi+4], ecx
        mov ebx, [esi+8]
        mov ecx, [esi+12]
        mov [edi+8], ebx
        mov [edi+12], ecx
        mov ebx, [esi+16]
        mov ecx, [esi+20]
        mov [edi+16], ebx
        mov [edi+20], ecx
        mov ebx, [esi+24]
        mov ecx, [esi+28]
        mov [edi+24], ebx
        mov [edi+28], ecx
    L2:
        add edi, eax
        add esi, 32
        dec edx
        jne L1
        jmp done
    L3:
        mov ecx, skip
        xor eax, eax
        test ecx, ecx
        je L5
    L4:
        mov al, [edx]
        nop
        lea edx, [edx + eax*2 + 1]
        nop
        dec ecx
        jne L4
    L5:
        mov ebx, pitch_4526f8
        lea ecx, [esi + 32]
        add ebx, edi
        xor eax, eax
        mov al, [edx]
        mov ndst, ebx
        lea ebx, [edx + eax*2 + 1]
        mov line_src, ecx
        inc edx
        shl mask, 1
        mov line_runs, ebx
        jae L7
        test eax, eax
        je L8
    L6:
        mov cl, [edx+1]
        xor ebx, ebx
        mov bl, [edx]
        add edx, 2
        and ecx, 31
        je L9
        add esi, ebx
        add edi, ebx
        mov ebx, ecx
        shr ecx, 2
        rep movsd
        mov ecx, ebx
        and ecx, 3
        rep movsb
        dec eax
        jne L6
    L7:
        mov edx, line_runs
        nop
    L8:
        mov ecx, lines_left
        mov esi, line_src
        dec ecx
        mov edi, ndst
        mov lines_left, ecx
        jne L5
        jmp done
    L9:
        mov ebx, [esi]
        mov eax, [esi+4]
        mov [edi], ebx
        mov [edi+4], eax
        mov ebx, [esi+8]
        mov eax, [esi+12]
        mov [edi+8], ebx
        mov [edi+12], eax
        mov ebx, [esi+16]
        mov eax, [esi+20]
        mov [edi+16], ebx
        mov [edi+20], eax
        mov ebx, [esi+24]
        mov eax, [esi+28]
        mov [edi+24], ebx
        mov [edi+28], eax
        jmp L8
    done:
    }
}

/* 0x411dc0: draw a tile: only its first lines lines */
void tile_draw_clip_bottom(int lines, int tile, char *dst, int mask)
{
    int b;
    int run;
    int odst;
    int src_start;
    int line_src;
    int line_runs;
    int ndst;
    int lines_left;

    __asm {
        mov edx, tile
        mov eax, lines
        mov edi, dst
        mov lines_left, eax
        mov esi, tile_gfx_4a93e4[edx*4]
        mov al, tile_flag_4a8be4[edx]
        mov edx, tile_alt_4ab3e4[edx*4]
        add edx, 128
        test al, al
        je L3
        mov eax, pitch_4526f8
        mov edx, lines
    L1:
        shl mask, 1
        jae L2
        mov ebx, [esi]
        mov ecx, [esi+4]
        mov [edi], ebx
        mov [edi+4], ecx
        mov ebx, [esi+8]
        mov ecx, [esi+12]
        mov [edi+8], ebx
        mov [edi+12], ecx
        mov ebx, [esi+16]
        mov ecx, [esi+20]
        mov [edi+16], ebx
        mov [edi+20], ecx
        mov ebx, [esi+24]
        mov ecx, [esi+28]
        mov [edi+24], ebx
        mov [edi+28], ecx
    L2:
        add edi, eax
        add esi, 32
        dec edx
        jne L1
        jmp done
    L3:
        mov ebx, pitch_4526f8
        lea ecx, [esi + 32]
        add ebx, edi
        xor eax, eax
        mov al, [edx]
        mov ndst, ebx
        lea ebx, [edx + eax*2 + 1]
        mov line_src, ecx
        inc edx
        shl mask, 1
        mov line_runs, ebx
        jae L5
        test eax, eax
        je L6
    L4:
        mov cl, [edx+1]
        xor ebx, ebx
        mov bl, [edx]
        add edx, 2
        and ecx, 31
        je L7
        add esi, ebx
        add edi, ebx
        mov ebx, ecx
        shr ecx, 2
        rep movsd
        mov ecx, ebx
        and ecx, 3
        rep movsb
        dec eax
        jne L4
    L5:
        mov edx, line_runs
        nop
    L6:
        mov ecx, lines_left
        mov esi, line_src
        dec ecx
        mov edi, ndst
        mov lines_left, ecx
        jne L3
        jmp done
    L7:
        mov ebx, [esi]
        mov eax, [esi+4]
        mov [edi], ebx
        mov [edi+4], eax
        mov ebx, [esi+8]
        mov eax, [esi+12]
        mov [edi+8], ebx
        mov [edi+12], eax
        mov ebx, [esi+16]
        mov eax, [esi+20]
        mov [edi+16], ebx
        mov [edi+20], eax
        mov ebx, [esi+24]
        mov eax, [esi+28]
        mov [edi+24], ebx
        mov [edi+28], eax
        jmp L6
    done:
    }
}

/* 0x411ee0: draw a tile: lines lines from line skip on, without the first xoff columns */
void tile_draw_clip_left(int skip, int lines, int xoff, int tile, char *dst, int mask)
{
    int b;
    int run;
    int odst;
    int src_start;
    int width = 32 - xoff;
    int line_src;
    int line_runs;
    int ndst;
    int lines_left;

    __asm {
        mov edx, tile
        mov eax, lines
        mov edi, dst
        mov lines_left, eax
        mov esi, tile_gfx_4a93e4[edx*4]
        mov ecx, skip
        shl mask, cl
        shl ecx, 5
        mov al, tile_flag_4a8be4[edx]
        add esi, ecx
        mov edx, tile_alt_4ab3e4[edx*4]
        add edx, 128
        test al, al
        je L4
        mov ebx, xoff
        mov eax, pitch_4526f8
        mov edx, lines
        add edi, ebx
        add esi, ebx
    L1:
        shl mask, 1
        jae L2
        mov ecx, width
        mov src_start, esi
        shr ecx, 2
        mov odst, edi
        rep movsd
        mov ecx, width
        add src_start, 32
        and ecx, 3
        add odst, eax
        rep movsb
        mov esi, src_start
        mov edi, odst
        dec edx
        jne L1
        jmp L3
    L2:
        add esi, 32
        add edi, eax
        dec edx
        jne L1
    L3:
        jmp done
    L4:
        mov ecx, skip
        xor eax, eax
        test ecx, ecx
        je L6
    L5:
        mov al, [edx]
        nop
        lea edx, [edx + eax*2 + 1]
        nop
        dec ecx
        jne L5
    L6:
        mov ebx, pitch_4526f8
        lea ecx, [esi + 32]
        add ebx, edi
        xor eax, eax
        mov al, [edx]
        mov ndst, ebx
        lea ebx, [edx + eax*2 + 1]
        mov line_src, ecx
        inc edx
        shl mask, 1
        mov line_runs, ebx
        jae L9
        test eax, eax
        je L10
        mov ecx, xoff
        nop
        add edi, ecx
        add esi, ecx
    L7:
        dec al
        js L9
        mov ebx, [edx]
        add edx, 2
        sub cl, bl
        jle L11
        sub cl, bh
        jg L7
        neg cl
        mov ebx, ecx
        shr ecx, 2
        rep movsd
        mov ecx, ebx
        and ecx, 3
        rep movsb
        test al, al
        je L9
    L8:
        mov cl, [edx+1]
        xor ebx, ebx
        mov bl, [edx]
        add edx, 2
        add esi, ebx
        add edi, ebx
        mov ebx, ecx
        shr ecx, 2
        rep movsd
        mov ecx, ebx
        and ecx, 3
        rep movsb
        dec al
        jg L8
    L9:
        mov edx, line_runs
        nop
    L10:
        mov ecx, lines_left
        mov esi, line_src
        dec ecx
        mov edi, ndst
        mov lines_left, ecx
        jne L6
        jmp done
    L11:
        neg cl
        add edi, ecx
        add esi, ecx
        mov cl, bh
        mov ebx, ecx
        shr ecx, 2
        rep movsd
        mov ecx, ebx
        and ecx, 3
        rep movsb
        test al, al
        je L9
        jmp L8
    done:
    }
}

/* 0x412040: draw a tile: lines lines from line skip on, only the first cols columns */
void tile_draw_clip_right(int skip, int lines, int cols, int tile, char *dst, int mask)
{
    int b;
    int run;
    int odst;
    int src_start;
    int line_src;
    int line_runs;
    int ndst;
    int lines_left;

    __asm {
        mov edx, tile
        mov eax, lines
        mov edi, dst
        mov lines_left, eax
        mov esi, tile_gfx_4a93e4[edx*4]
        mov ecx, skip
        shl mask, cl
        shl ecx, 5
        mov al, tile_flag_4a8be4[edx]
        add esi, ecx
        mov edx, tile_alt_4ab3e4[edx*4]
        add edx, 128
        test al, al
        je L4
        mov eax, pitch_4526f8
        mov edx, lines
    L1:
        shl mask, 1
        jae L2
        mov ecx, cols
        mov src_start, esi
        shr ecx, 2
        mov odst, edi
        rep movsd
        mov ecx, cols
        add src_start, 32
        and ecx, 3
        add odst, eax
        rep movsb
        mov esi, src_start
        mov edi, odst
        dec edx
        jne L1
        jmp L3
    L2:
        add esi, 32
        add edi, eax
        dec edx
        jne L1
    L3:
        jmp done
    L4:
        mov ecx, skip
        xor eax, eax
        test ecx, ecx
        je L6
    L5:
        mov al, [edx]
        nop
        lea edx, [edx + eax*2 + 1]
        nop
        dec ecx
        jne L5
    L6:
        mov ebx, pitch_4526f8
        lea ecx, [esi + 32]
        add ebx, edi
        xor eax, eax
        mov al, [edx]
        mov ndst, ebx
        lea ebx, [edx + eax*2 + 1]
        mov line_src, ecx
        inc edx
        shl mask, 1
        mov line_runs, ebx
        jae L8
        test eax, eax
        je L9
        mov ah, byte ptr cols
        xor ecx, ecx
    L7:
        mov ebx, [edx]
        add edx, 2
        mov cl, bh
        and ebx, 31
        add edi, ebx
        add esi, ebx
        sub ah, bl
        jle L8
        sub ah, cl
        jle L10
        mov ebx, ecx
        shr ecx, 2
        rep movsd
        mov ecx, ebx
        and ecx, 3
        rep movsb
        dec al
        jne L7
    L8:
        mov edx, line_runs
        nop
    L9:
        mov ecx, lines_left
        mov esi, line_src
        dec ecx
        mov edi, ndst
        mov lines_left, ecx
        jne L6
        jmp done
    L10:
        add cl, ah
        mov ebx, ecx
        shr ecx, 2
        rep movsd
        mov ecx, ebx
        and ecx, 3
        rep movsb
        jmp L8
    done:
    }
}

/* 0x412720: draw a tile with MMX: the whole tile */
void tile_draw_mmx(int tile, char *dst, int mask)
{
    int b;
    int run;
    int odst;
    int src_start;
    int line_src;
    int line_runs;
    int ndst;
    int lines_left;

    __asm {
        mov edx, tile
        mov eax, 32
        mov edi, dst
        mov lines_left, eax
        mov esi, tile_gfx_4a93e4[edx*4]
        mov al, tile_flag_4a8be4[edx]
        mov edx, tile_alt_4ab3e4[edx*4]
        add edx, 128
        test al, al
        je L3
        mov eax, pitch_4526f8
        mov edx, 32
        mov ebx, mask
    L1:
        add ebx, ebx
        jae L2
        movq mm0, [esi]
        movq mm1, [esi+8]
        movq mm2, [esi+16]
        movq mm3, [esi+24]
        movq [edi], mm0
        movq [edi+8], mm1
        movq [edi+16], mm2
        movq [edi+24], mm3
    L2:
        add edi, eax
        add esi, 32
        dec edx
        jne L1
        jmp done
    L3:
        mov ebx, pitch_4526f8
        lea ecx, [esi + 32]
        add ebx, edi
        xor eax, eax
        mov al, [edx]
        mov ndst, ebx
        lea ebx, [edx + eax*2 + 1]
        mov line_src, ecx
        inc edx
        shl mask, 1
        mov line_runs, ebx
        jae L5
        test eax, eax
        je L6
        mov bl, [edx+1]
        lea edx, [edx + eax*2]
        cmp bl, 32
        jne L4
        movq mm0, [esi]
        movq mm1, [esi+8]
        movq mm2, [esi+16]
        movq mm3, [esi+24]
        movq [edi], mm0
        movq [edi+8], mm1
        movq [edi+16], mm2
        movq [edi+24], mm3
        jmp L6
    L4:
        movq mm0, [esi]
        pxor mm7, mm7
        movq mm3, [esi+8]
        movq mm1, mm0
        movq mm2, [edi]
        pcmpeqb mm1, mm7
        movq mm6, [esi+16]
        pand mm2, mm1
        por mm0, mm2
        movq mm4, mm3
        movq mm5, [edi+8]
        pcmpeqb mm4, mm7
        movq [edi], mm0
        movq mm1, mm6
        movq mm2, [edi+16]
        pcmpeqb mm1, mm7
        movq mm0, [esi+24]
        pand mm5, mm4
        por mm3, mm5
        pand mm2, mm1
        movq mm5, [edi+24]
        movq mm4, mm0
        movq [edi+8], mm3
        por mm6, mm2
        pcmpeqb mm4, mm7
        mov ecx, lines_left
        movq [edi+16], mm6
        pand mm5, mm4
        por mm0, mm5
        dec ecx
        mov esi, line_src
        mov lines_left, ecx
        movq [edi+24], mm0
        mov edi, ndst
        jne L3
        jmp done
    L5:
        mov edx, line_runs
        nop
    L6:
        mov ecx, lines_left
        mov esi, line_src
        dec ecx
        mov edi, ndst
        mov lines_left, ecx
        jne L3
    done:
    }
}

/* 0x412880: draw a tile with MMX: without its first skip lines */
void tile_draw_mmx_clip_top(int skip, int tile, char *dst, int mask)
{
    int b;
    int num_rows = 32 - skip;
    int run;
    int odst;
    int src_start;
    int line_src;
    int line_runs;
    int ndst;
    int lines_left;

    __asm {
        mov edx, tile
        mov eax, num_rows
        mov edi, dst
        mov lines_left, eax
        mov esi, tile_gfx_4a93e4[edx*4]
        mov ecx, skip
        shl mask, cl
        shl ecx, 5
        mov al, tile_flag_4a8be4[edx]
        add esi, ecx
        mov edx, tile_alt_4ab3e4[edx*4]
        add edx, 128
        test al, al
        je L3
        mov eax, pitch_4526f8
        mov edx, num_rows
        mov ebx, mask
    L1:
        add ebx, ebx
        jae L2
        movq mm0, [esi]
        movq mm1, [esi+8]
        movq mm2, [esi+16]
        movq mm3, [esi+24]
        movq [edi], mm0
        movq [edi+8], mm1
        movq [edi+16], mm2
        movq [edi+24], mm3
    L2:
        add edi, eax
        add esi, 32
        dec edx
        jne L1
        jmp done
    L3:
        mov ecx, skip
        xor eax, eax
        test ecx, ecx
        je L5
    L4:
        mov al, [edx]
        nop
        lea edx, [edx + eax*2 + 1]
        nop
        dec ecx
        jne L4
    L5:
        mov ebx, pitch_4526f8
        lea ecx, [esi + 32]
        add ebx, edi
        xor eax, eax
        mov al, [edx]
        mov ndst, ebx
        lea ebx, [edx + eax*2 + 1]
        mov line_src, ecx
        inc edx
        shl mask, 1
        mov line_runs, ebx
        jae L7
        test eax, eax
        je L8
        mov bl, [edx+1]
        lea edx, [edx + eax*2]
        cmp bl, 32
        jne L6
        movq mm0, [esi]
        movq mm1, [esi+8]
        movq mm2, [esi+16]
        movq mm3, [esi+24]
        movq [edi], mm0
        movq [edi+8], mm1
        movq [edi+16], mm2
        movq [edi+24], mm3
        jmp L8
    L6:
        movq mm0, [esi]
        pxor mm7, mm7
        movq mm3, [esi+8]
        movq mm1, mm0
        movq mm2, [edi]
        pcmpeqb mm1, mm7
        movq mm6, [esi+16]
        pand mm2, mm1
        por mm0, mm2
        movq mm4, mm3
        movq mm5, [edi+8]
        pcmpeqb mm4, mm7
        movq [edi], mm0
        movq mm1, mm6
        movq mm2, [edi+16]
        pcmpeqb mm1, mm7
        movq mm0, [esi+24]
        pand mm5, mm4
        por mm3, mm5
        pand mm2, mm1
        movq mm5, [edi+24]
        movq mm4, mm0
        movq [edi+8], mm3
        por mm6, mm2
        pcmpeqb mm4, mm7
        mov ecx, lines_left
        movq [edi+16], mm6
        pand mm5, mm4
        por mm0, mm5
        dec ecx
        mov esi, line_src
        mov lines_left, ecx
        movq [edi+24], mm0
        mov edi, ndst
        jne L5
        jmp done
    L7:
        mov edx, line_runs
        nop
    L8:
        mov ecx, lines_left
        mov esi, line_src
        dec ecx
        mov edi, ndst
        mov lines_left, ecx
        jne L5
    done:
    }
}

/* 0x412a10: draw a tile with MMX: only its first lines lines */
void tile_draw_mmx_clip_bottom(int lines, int tile, char *dst, int mask)
{
    int b;
    int run;
    int odst;
    int src_start;
    int line_src;
    int line_runs;
    int ndst;
    int lines_left;

    __asm {
        mov edx, tile
        mov eax, lines
        mov edi, dst
        mov lines_left, eax
        mov esi, tile_gfx_4a93e4[edx*4]
        mov al, tile_flag_4a8be4[edx]
        mov edx, tile_alt_4ab3e4[edx*4]
        add edx, 128
        test al, al
        je L3
        mov eax, pitch_4526f8
        mov edx, lines
        mov ebx, mask
    L1:
        add ebx, ebx
        jae L2
        movq mm0, [esi]
        movq mm1, [esi+8]
        movq mm2, [esi+16]
        movq mm3, [esi+24]
        movq [edi], mm0
        movq [edi+8], mm1
        movq [edi+16], mm2
        movq [edi+24], mm3
    L2:
        add edi, eax
        add esi, 32
        dec edx
        jne L1
        jmp done
    L3:
        mov ebx, pitch_4526f8
        lea ecx, [esi + 32]
        add ebx, edi
        xor eax, eax
        mov al, [edx]
        mov ndst, ebx
        lea ebx, [edx + eax*2 + 1]
        mov line_src, ecx
        inc edx
        shl mask, 1
        mov line_runs, ebx
        jae L5
        test eax, eax
        je L6
        mov bl, [edx+1]
        lea edx, [edx + eax*2]
        cmp bl, 32
        jne L4
        movq mm0, [esi]
        movq mm1, [esi+8]
        movq mm2, [esi+16]
        movq mm3, [esi+24]
        movq [edi], mm0
        movq [edi+8], mm1
        movq [edi+16], mm2
        movq [edi+24], mm3
        jmp L6
    L4:
        movq mm0, [esi]
        pxor mm7, mm7
        movq mm3, [esi+8]
        movq mm1, mm0
        movq mm2, [edi]
        pcmpeqb mm1, mm7
        movq mm6, [esi+16]
        pand mm2, mm1
        por mm0, mm2
        movq mm4, mm3
        movq mm5, [edi+8]
        pcmpeqb mm4, mm7
        movq [edi], mm0
        movq mm1, mm6
        movq mm2, [edi+16]
        pcmpeqb mm1, mm7
        movq mm0, [esi+24]
        pand mm5, mm4
        por mm3, mm5
        pand mm2, mm1
        movq mm5, [edi+24]
        movq mm4, mm0
        movq [edi+8], mm3
        por mm6, mm2
        pcmpeqb mm4, mm7
        mov ecx, lines_left
        movq [edi+16], mm6
        pand mm5, mm4
        por mm0, mm5
        dec ecx
        mov esi, line_src
        mov lines_left, ecx
        movq [edi+24], mm0
        mov edi, ndst
        jne L3
        jmp done
    L5:
        mov edx, line_runs
        nop
    L6:
        mov ecx, lines_left
        mov esi, line_src
        dec ecx
        mov edi, ndst
        mov lines_left, ecx
        jne L3
    done:
    }
}

/* 0x412b70: draw a tile with MMX: lines lines from line skip on, without the first xoff columns */
void tile_draw_mmx_clip_left(int skip, int lines, int xoff, int tile, char *dst, int mask)
{
    int b;
    int run;
    int odst;
    int src_start;
    int width = 32 - xoff;
    int line_src;
    int line_runs;
    int ndst;
    int lines_left;

    __asm {
        mov edx, tile
        mov eax, lines
        mov edi, dst
        mov lines_left, eax
        mov esi, tile_gfx_4a93e4[edx*4]
        mov ecx, skip
        shl mask, cl
        shl ecx, 5
        mov al, tile_flag_4a8be4[edx]
        add esi, ecx
        mov edx, tile_alt_4ab3e4[edx*4]
        add edx, 128
        test al, al
        je L7
        mov ebx, xoff
        mov eax, pitch_4526f8
        mov edx, lines
        add edi, ebx
        add esi, ebx
    L1:
        shl mask, 1
        jae L5
        mov ecx, width
        mov ebx, esi
        cmp ecx, 8
        mov odst, edi
        jb L3
    L2:
        movq mm0, [esi]
        add esi, 8
        movq [edi], mm0
        add edi, 8
        sub ecx, 8
        je L4
        cmp ecx, 8
        jae L2
    L3:
        rep movsb
    L4:
        mov edi, odst
        lea esi, [ebx + 32]
        add edi, eax
        dec edx
        jne L1
        jmp L6
    L5:
        add esi, 32
        add edi, eax
        dec edx
        jne L1
    L6:
        jmp done
    L7:
        mov ecx, skip
        xor eax, eax
        test ecx, ecx
        je L9
    L8:
        mov al, [edx]
        nop
        lea edx, [edx + eax*2 + 1]
        nop
        dec ecx
        jne L8
    L9:
        mov ebx, pitch_4526f8
        lea ecx, [esi + 32]
        add ebx, edi
        xor eax, eax
        mov al, [edx]
        mov ndst, ebx
        lea ebx, [edx + eax*2 + 1]
        mov line_src, ecx
        inc edx
        shl mask, 1
        mov line_runs, ebx
        jae L12
        test eax, eax
        je L13
        mov ecx, xoff
        nop
        add edi, ecx
        add esi, ecx
    L10:
        dec al
        js L12
        mov ebx, [edx]
        add edx, 2
        sub cl, bl
        jle L14
        sub cl, bh
        jg L10
        neg cl
        mov ebx, ecx
        shr ecx, 2
        rep movsd
        mov ecx, ebx
        and ecx, 3
        rep movsb
        test al, al
        je L12
    L11:
        mov cl, [edx+1]
        xor ebx, ebx
        mov bl, [edx]
        add edx, 2
        add esi, ebx
        add edi, ebx
        mov ebx, ecx
        shr ecx, 2
        rep movsd
        mov ecx, ebx
        and ecx, 3
        rep movsb
        dec al
        jg L11
    L12:
        mov edx, line_runs
        nop
    L13:
        mov ecx, lines_left
        mov esi, line_src
        dec ecx
        mov edi, ndst
        mov lines_left, ecx
        jne L9
        jmp done
    L14:
        neg cl
        add edi, ecx
        add esi, ecx
        mov cl, bh
        mov ebx, ecx
        shr ecx, 2
        rep movsd
        mov ecx, ebx
        and ecx, 3
        rep movsb
        test al, al
        je L12
        jmp L11
    done:
    }
}

/* 0x412cd0: draw a tile with MMX: lines lines from line skip on, only the first cols columns */
void tile_draw_mmx_clip_right(int skip, int lines, int cols, int tile, char *dst, int mask)
{
    int b;
    int run;
    int odst;
    int src_start;
    int line_src;
    int line_runs;
    int ndst;
    int lines_left;

    __asm {
        mov edx, tile
        mov eax, lines
        mov edi, dst
        mov lines_left, eax
        mov esi, tile_gfx_4a93e4[edx*4]
        mov ecx, skip
        shl mask, cl
        shl ecx, 5
        mov al, tile_flag_4a8be4[edx]
        add esi, ecx
        mov edx, tile_alt_4ab3e4[edx*4]
        add edx, 128
        test al, al
        je L7
        mov eax, pitch_4526f8
        mov edx, lines
    L1:
        shl mask, 1
        jae L5
        mov ecx, cols
        mov ebx, esi
        cmp ecx, 8
        mov odst, edi
        jb L3
    L2:
        movq mm0, [esi]
        add esi, 8
        movq [edi], mm0
        add edi, 8
        sub ecx, 8
        je L4
        cmp ecx, 8
        jae L2
    L3:
        rep movsb
    L4:
        mov edi, odst
        lea esi, [ebx + 32]
        add edi, eax
        dec edx
        jne L1
        jmp L6
    L5:
        add esi, 32
        add edi, eax
        dec edx
        jne L1
    L6:
        jmp done
    L7:
        mov ecx, skip
        xor eax, eax
        test ecx, ecx
        je L9
    L8:
        mov al, [edx]
        nop
        lea edx, [edx + eax*2 + 1]
        nop
        dec ecx
        jne L8
    L9:
        mov ebx, pitch_4526f8
        lea ecx, [esi + 32]
        add ebx, edi
        xor eax, eax
        mov al, [edx]
        mov ndst, ebx
        lea ebx, [edx + eax*2 + 1]
        mov line_src, ecx
        inc edx
        shl mask, 1
        mov line_runs, ebx
        jae L11
        test eax, eax
        je L12
        mov ah, byte ptr cols
        xor ecx, ecx
    L10:
        mov ebx, [edx]
        add edx, 2
        mov cl, bh
        and ebx, 31
        add edi, ebx
        add esi, ebx
        sub ah, bl
        jle L11
        sub ah, cl
        jle L13
        mov ebx, ecx
        shr ecx, 2
        rep movsd
        mov ecx, ebx
        and ecx, 3
        rep movsb
        dec al
        jne L10
    L11:
        mov edx, line_runs
        nop
    L12:
        mov ecx, lines_left
        mov esi, line_src
        dec ecx
        mov edi, ndst
        mov lines_left, ecx
        jne L9
        jmp done
    L13:
        add cl, ah
        mov ebx, ecx
        shr ecx, 2
        rep movsd
        mov ecx, ebx
        and ecx, 3
        rep movsb
        jmp L11
    done:
    }
}
