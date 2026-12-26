/* The unpackers of the run-length pictures (see sprites.c), from an assembler file in the original.
 *
 * STRONGLY SUPPORTED: that it was a file of its own for an assembler. The nine functions stand without padding between them, where the
 * compiler starts each one at a multiple of 16; they save the registers with pushad, and reach their variables through ss:, which no
 * compiler does and an assembler does for an address it assumes in the stack segment. Here they are naked functions, so that one compiler
 * builds everything. Only fn_41b680 has a caller (fn_416850); the others are not reached by any call or pointer in the game. */

#define ASM_FILE __declspec(naked)

extern int unpack_lines_44b7f4;         /* 0x44b7f4 */
extern int unpack_width_44b7f8;         /* 0x44b7f8 */
extern unsigned char tex_bg_4b1400[];   /* 0x4b1400 */
extern unsigned char trans_lut_4c58e0[]; /* 0x4c58e0 */
extern int save_pixels_4c1400;          /* 0x4c1400 */

/* 0x41b680: unpack a picture into width * height bytes, its holes as 0 */
ASM_FILE void fn_41b680(const void *pic, void *dst)
{
    __asm {
        push ebp
        mov ebp, esp
        pushad
        mov esi, pic
        mov edi, dst
        mov eax, [esi]
        add esi, 4
        mov ebx, eax
        shr eax, 16
        and ebx, 07fffh
        mov ss:unpack_lines_44b7f4, eax
        mov ss:unpack_width_44b7f8, ebx
        xor ecx, ecx
    L1:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L8
        and ecx, 127
        je L4
        sub ebx, ecx
    L2:
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        jmp L2
    L3:
        add ecx, 4
        je L1
        mov al, [esi]
        inc esi
        mov [edi], al
        inc edi
        dec ecx
        je L1
        mov al, [esi]
        inc esi
        mov [edi], al
        inc edi
        dec ecx
        je L1
        mov al, [esi]
        inc esi
        mov [edi], al
        inc edi
        dec ecx
        je L1
        jmp L1
    L4:
        xor eax, eax
    L5:
        sub ebx, 4
        js L6
        mov [edi], eax
        add edi, 4
        sub ebx, 4
        js L6
        mov [edi], eax
        add edi, 4
        sub ebx, 4
        js L6
        mov [edi], eax
        add edi, 4
        sub ebx, 4
        js L6
        mov [edi], eax
        add edi, 4
        sub ebx, 4
        js L6
        mov [edi], eax
        add edi, 4
        sub ebx, 4
        js L6
        mov [edi], eax
        add edi, 4
        sub ebx, 4
        js L6
        mov [edi], eax
        add edi, 4
        sub ebx, 4
        js L6
        mov [edi], eax
        add edi, 4
        jmp L5
    L6:
        add ebx, 4
        je L7
        mov [edi], al
        inc edi
        dec ebx
        je L7
        mov [edi], al
        inc edi
        dec ebx
        je L7
        mov [edi], al
        inc edi
        dec ebx
        je L7
    L7:
        mov ebx, ss:unpack_width_44b7f8
        dec ss:unpack_lines_44b7f4
        jne L1
        jmp L11
    L8:
        sub ebx, ecx
        xor eax, eax
    L9:
        sub ecx, 4
        js L10
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L10
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L10
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L10
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L10
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L10
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L10
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L10
        mov [edi], eax
        add edi, 4
        jmp L9
    L10:
        add ecx, 4
        je L1
        mov [edi], al
        inc edi
        dec ecx
        je L1
        mov [edi], al
        inc edi
        dec ecx
        je L1
        mov [edi], al
        inc edi
        dec ecx
        je L1
        jmp L1
    L11:
        popad
        mov esp, ebp
        pop ebp
        ret
    }
}

/* 0x41b879: the same from right to left, holes left alone; no caller */
ASM_FILE void fn_41b879(const void *pic, void *dst)
{
    __asm {
        push ebp
        mov ebp, esp
        pushad
        mov esi, pic
        mov edi, dst
        mov eax, [esi]
        add esi, 4
        mov ebx, eax
        shr eax, 16
        and ebx, 07fffh
        mov ss:unpack_lines_44b7f4, eax
        mov ss:unpack_width_44b7f8, ebx
        add edi, ebx
        xor ecx, ecx
    L1:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L4
        and ecx, 127
        je L3
        sub ebx, ecx
    L2:
        mov al, [esi]
        inc esi
        mov [edi], al
        dec edi
        dec ecx
        jne L2
        jmp L1
    L3:
        sub edi, ebx
        mov ebx, ss:unpack_width_44b7f8
        lea edi, [edi + ebx*2]
        dec ss:unpack_lines_44b7f4
        jne L1
        jmp L5
    L4:
        sub ebx, ecx
        sub edi, ecx
        jmp L1
    L5:
        popad
        mov esp, ebp
        pop ebp
        ret
    }
}

/* 0x41b8df: as fn_41b680, but holes left alone; no caller */
ASM_FILE void fn_41b8df(const void *pic, void *dst)
{
    __asm {
        push ebp
        mov ebp, esp
        pushad
        mov esi, pic
        mov edi, dst
        mov eax, [esi]
        add esi, 4
        mov ebx, eax
        shr eax, 16
        and ebx, 07fffh
        mov ss:unpack_lines_44b7f4, eax
        mov ss:unpack_width_44b7f8, ebx
        xor ecx, ecx
    L1:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L5
        and ecx, 127
        je L4
        sub ebx, ecx
    L2:
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        jmp L2
    L3:
        add ecx, 4
        je L1
        mov al, [esi]
        inc esi
        mov [edi], al
        inc edi
        dec ecx
        je L1
        mov al, [esi]
        inc esi
        mov [edi], al
        inc edi
        dec ecx
        je L1
        mov al, [esi]
        inc esi
        mov [edi], al
        inc edi
        dec ecx
        je L1
        jmp L1
    L4:
        add edi, ebx
        mov ebx, ss:unpack_width_44b7f8
        dec ss:unpack_lines_44b7f4
        jne L1
        jmp L6
    L5:
        sub ebx, ecx
        add edi, ecx
        jmp L1
    L6:
        popad
        mov esp, ebp
        pop ebp
        ret
    }
}

/* 0x41b9f3: as fn_41b8df, then 4 bits of every pixel with 4 bits of the next one above them; no caller
 *
 * differs: 227 of 235 bytes, every instruction the same. The jump to the skip and the last one back to L1 are both short or both long.
 * The compiler takes short; the original's assembler left them long, and __asm has no way to ask for that but written-out bytes */
ASM_FILE void fn_41b9f3(const void *pic, void *dst)
{
    __asm {
        push ebp
        mov ebp, esp
        pushad
        mov esi, pic
        mov edi, dst
        mov eax, [esi]
        add esi, 4
        mov ebx, eax
        shr eax, 16
        and ebx, 07fffh
        mov ss:unpack_lines_44b7f4, eax
        mov ss:unpack_width_44b7f8, ebx
        xor ecx, ecx
    L1:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L5
        and ecx, 127
        je L4
        sub ebx, ecx
    L2:
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        jmp L2
    L3:
        add ecx, 4
        je L1
        mov al, [esi]
        inc esi
        mov [edi], al
        inc edi
        dec ecx
        je L1
        mov al, [esi]
        inc esi
        mov [edi], al
        inc edi
        dec ecx
        je L1
        mov al, [esi]
        inc esi
        mov [edi], al
        inc edi
        dec ecx
        je L1
        jmp L1
    L4:
        add edi, ebx
        mov ebx, ss:unpack_width_44b7f8
        dec ss:unpack_lines_44b7f4
        jne L1
        jmp L6
    L5:
        sub ebx, ecx
        add edi, ecx
        jmp L1
    L6:
        sub edi, dst
        xor ebx, ebx
        mov ecx, edi
        mov edi, dst
        shr ecx, 2
    L7:
        mov eax, [edi]
        mov ebx, [edi+1]
        and eax, 0f0f0f0fh
        and ebx, 0f0f0f0fh
        shl ebx, 4
        add eax, ebx
        mov [edi], eax
        add edi, 4
        dec ecx
        jns L7
        popad
        mov esp, ebp
        pop ebp
        ret
    }
}

/* 0x41bade: as fn_41b680, into lines of 128 bytes; no caller */
ASM_FILE void fn_41bade(const void *pic, void *dst)
{
    __asm {
        push ebp
        mov ebp, esp
        pushad
        mov esi, pic
        mov edi, dst
        mov eax, [esi]
        add esi, 4
        mov ebx, eax
        shr eax, 16
        and ebx, 07fffh
        mov ss:unpack_lines_44b7f4, eax
        mov ss:unpack_width_44b7f8, ebx
        xor ecx, ecx
    L1:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L8
        and ecx, 127
        je L4
        sub ebx, ecx
    L2:
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        jmp L2
    L3:
        add ecx, 4
        je L1
        mov al, [esi]
        inc esi
        mov [edi], al
        inc edi
        dec ecx
        je L1
        mov al, [esi]
        inc esi
        mov [edi], al
        inc edi
        dec ecx
        je L1
        mov al, [esi]
        inc esi
        mov [edi], al
        inc edi
        dec ecx
        je L1
        jmp L1
    L4:
        xor eax, eax
    L5:
        sub ebx, 4
        js L6
        mov [edi], eax
        add edi, 4
        sub ebx, 4
        js L6
        mov [edi], eax
        add edi, 4
        sub ebx, 4
        js L6
        mov [edi], eax
        add edi, 4
        sub ebx, 4
        js L6
        mov [edi], eax
        add edi, 4
        sub ebx, 4
        js L6
        mov [edi], eax
        add edi, 4
        sub ebx, 4
        js L6
        mov [edi], eax
        add edi, 4
        sub ebx, 4
        js L6
        mov [edi], eax
        add edi, 4
        sub ebx, 4
        js L6
        mov [edi], eax
        add edi, 4
        jmp L5
    L6:
        add ebx, 4
        je L7
        mov [edi], al
        inc edi
        dec ebx
        je L7
        mov [edi], al
        inc edi
        dec ebx
        je L7
        mov [edi], al
        inc edi
        dec ebx
        je L7
    L7:
        add edi, 128
        mov ebx, ss:unpack_width_44b7f8
        sub edi, ebx
        dec ss:unpack_lines_44b7f4
        jne L1
        jmp L11
    L8:
        sub ebx, ecx
        xor eax, eax
    L9:
        sub ecx, 4
        js L10
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L10
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L10
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L10
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L10
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L10
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L10
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L10
        mov [edi], eax
        add edi, 4
        jmp L9
    L10:
        add ecx, 4
        je L1
        mov [edi], al
        inc edi
        dec ecx
        je L1
        mov [edi], al
        inc edi
        dec ecx
        je L1
        mov [edi], al
        inc edi
        dec ecx
        je L1
        jmp L1
    L11:
        popad
        mov esp, ebp
        pop ebp
        ret
    }
}

/* 0x41bcdf: as fn_41b8df, into lines of 128 bytes; no caller */
ASM_FILE void fn_41bcdf(const void *pic, void *dst)
{
    __asm {
        push ebp
        mov ebp, esp
        pushad
        mov esi, pic
        mov edi, dst
        mov eax, [esi]
        add esi, 4
        mov ebx, eax
        shr eax, 16
        and ebx, 07fffh
        mov ss:unpack_lines_44b7f4, eax
        mov ss:unpack_width_44b7f8, ebx
        xor ecx, ecx
    L1:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L5
        and ecx, 127
        je L4
        sub ebx, ecx
    L2:
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        jmp L2
    L3:
        add ecx, 4
        je L1
        mov al, [esi]
        inc esi
        mov [edi], al
        inc edi
        dec ecx
        je L1
        mov al, [esi]
        inc esi
        mov [edi], al
        inc edi
        dec ecx
        je L1
        mov al, [esi]
        inc esi
        mov [edi], al
        inc edi
        dec ecx
        je L1
        jmp L1
    L4:
        xor eax, eax
        add edi, ebx
        add edi, 128
        mov ebx, ss:unpack_width_44b7f8
        sub edi, ebx
        dec ss:unpack_lines_44b7f4
        jne L1
        jmp L6
    L5:
        sub ebx, ecx
        add edi, ecx
        xor ecx, ecx
        jmp L1
    L6:
        popad
        mov esp, ebp
        pop ebp
        ret
    }
}

/* 0x41bdff: as fn_41b8df, into lines of 256 bytes; no caller */
ASM_FILE void fn_41bdff(const void *pic, void *dst)
{
    __asm {
        push ebp
        mov ebp, esp
        pushad
        mov esi, pic
        mov edi, dst
        mov eax, [esi]
        add esi, 4
        mov ebx, eax
        shr eax, 16
        and ebx, 07fffh
        mov ss:unpack_lines_44b7f4, eax
        mov ss:unpack_width_44b7f8, ebx
        xor ecx, ecx
    L1:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L5
        and ecx, 127
        je L4
        sub ebx, ecx
    L2:
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        sub ecx, 4
        js L3
        mov eax, [esi]
        add esi, 4
        mov [edi], eax
        add edi, 4
        jmp L2
    L3:
        add ecx, 4
        je L1
        mov al, [esi]
        inc esi
        mov [edi], al
        inc edi
        dec ecx
        je L1
        mov al, [esi]
        inc esi
        mov [edi], al
        inc edi
        dec ecx
        je L1
        mov al, [esi]
        inc esi
        mov [edi], al
        inc edi
        dec ecx
        je L1
        jmp L1
    L4:
        xor eax, eax
        add edi, ebx
        add edi, 256
        mov ebx, ss:unpack_width_44b7f8
        sub edi, ebx
        dec ss:unpack_lines_44b7f4
        jne L1
        jmp L6
    L5:
        sub ebx, ecx
        add edi, ecx
        xor ecx, ecx
        jmp L1
    L6:
        popad
        mov esp, ebp
        pop ebp
        ret
    }
}

/* 0x41bf1f: draw count * 4 pixels of a line of the texture tex_bg_4b1400, its 0 pixels left out; no caller */
ASM_FILE void fn_41bf1f(void *dst, int u, int v, int du, int dv, int count)
{
    __asm {
        push ebp
        mov ebp, esp
        pushad
        mov edi, dst
        mov ecx, u
        shl ecx, 16
        mov eax, v
        shr eax, 8
        and eax, 0ffffh
        add ecx, eax
        mov ebx, dv
        shr ebx, 8
        mov edx, du
        mov esi, edx
        shl esi, 16
        and ebx, 0ffffh
        add esi, ebx
        shr edx, 16
        mov ebx, u
        shr ebx, 16
        mov bh, ch
        mov edx, count
        shl edx, 2
        cmp du, 0
        js L3
    L1:
        add ecx, esi
        mov al, ss:tex_bg_4b1400[ebx]
        adc bl, 0
        mov bh, ch
        test al, al
        je L2
        mov [edi], al
    L2:
        inc edi
        dec edx
        jne L1
        jmp L5
    L3:
        add ecx, esi
        mov al, ss:tex_bg_4b1400[ebx]
        adc bl, 255
        mov bh, ch
        test al, al
        je L4
        mov [edi], al
    L4:
        inc edi
        dec edx
        jne L3
    L5:
        popad
        mov esp, ebp
        pop ebp
        ret
    }
}

/* 0x41bf9d: draw 320 pixels of a line of a 16 by 16 texture through trans_lut_4c58e0; no caller. LIKELY: a leftover, its texture address
 * is save_pixels_4c1400 now */
ASM_FILE void fn_41bf9d(void *dst, int u, int v, int du, int dv, int count)
{
    __asm {
        push ebp
        mov ebp, esp
        pushad
        mov edi, dst
        mov ecx, u
        shl ecx, 16
        mov eax, v
        shr eax, 8
        and eax, 0ffffh
        add ecx, eax
        mov ebx, dv
        shr ebx, 8
        mov edx, du
        mov esi, edx
        shl esi, 16
        and ebx, 0ffffh
        add esi, ebx
        shr edx, 16
        mov ebx, u
        shr ebx, 16
        mov bh, ch
        and ebx, 0f0fh
        mov ebp, 320
    L1:
        add ecx, esi
        mov al, byte ptr ss:save_pixels_4c1400[ebx]
        adc bl, dl
        mov bh, ch
        and ebx, 0f0fh
        mov ah, [edi]
        mov al, ss:trans_lut_4c58e0[eax]
        mov [edi], al
        inc edi
        dec ebp
        jne L1
        popad
        mov esp, ebp
        pop ebp
        ret
    }
}
