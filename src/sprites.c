/* The sprite routines that sprite_drawers_install installs, hand-written __asm in the original.
 *
 * STRONGLY SUPPORTED: that it was __asm. Bytes are loaded into half of a register whose other half is known to be 0, the sign flag of an
 * addition decides the clipping, and bswap turns four pixels round: the compiler does none of that.
 *
 * pic is a word with the width (15 bits), a word with the height, then runs: a byte below 0x80 skips that many pixels, a byte above 0x80
 * is followed by that many pixels (less 0x80), 0x80 ends the line. Each routine has a copy that draws from right to left, for objects that
 * look the other way; x is then the right edge. All of them clip at the edges of the screen. */

extern int dword_4db260;                /* 0x4db260: bytes from one line of the screen to the next */
extern int dword_4db264;                /* 0x4db264: the first pixel */
extern int screen_width;                /* 0x4db25c */
extern int screen_height;               /* 0x4db258 */
extern unsigned char trans_lut_4c58e0[256][256]; /* 0x4c58e0: the colour closest to the mix of two */

/* 0x419640: draw a picture as it is */
void spr_plain(const void *pic, int x, int y)
{
    int width, height, lines, line, save, left;

    __asm {
        mov edi, dword_4db260
        mov esi, pic
        mov ecx, y
        mov edx, x
        imul edi, ecx
        mov eax, [esi]
        mov ebx, eax
        add esi, 4
        shr ebx, 16
        and eax, 07fffh
        mov width, eax
        mov height, ebx
        cmp edx, screen_width
        jge done
        cmp ecx, screen_height
        jge done
        add edx, eax
        jle done
        add ecx, ebx
        jle done
        cmp ecx, screen_height
        jg L19
    L1:
        mov lines, ebx
        mov ecx, y
        test ecx, ecx
        jl L20
    L2:
        add edi, dword_4db264
        mov edx, x
        test edx, edx
        js L6
        mov ecx, width
        mov eax, screen_width
        add ecx, edx
        cmp ecx, eax
        lea edi, [edi + edx]
        jge L13
        mov line, edi
        xor ecx, ecx
        jmp L4
    L3:
        add edi, ecx
    L4:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L3
        and ecx, 127
        je L5
        mov ebx, ecx
        shr ecx, 2
        and ebx, 3
        rep movsd
        mov ecx, ebx
        rep movsb
        jmp L4
    L5:
        mov edi, line
        mov eax, dword_4db260
        add edi, eax
        dec lines
        mov line, edi
        jg L4
        jmp done
    L6:
        mov eax, x
        mov line, edi
        xor ecx, ecx
    L7:
        mov cl, [esi]
        inc esi
        test cl, cl
        js L8
        add eax, ecx
        js L7
        add edi, eax
        jmp L10
    L8:
        and ecx, 127
        je L12
        add esi, ecx
        add eax, ecx
        js L7
        mov ecx, eax
        je L10
        sub esi, eax
        jmp L11
    L9:
        add edi, ecx
    L10:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L9
        and ecx, 127
        je L12
    L11:
        mov save, eax
        mov ebx, ecx
        shr ecx, 2
        and ebx, 3
        rep movsd
        mov ecx, ebx
        rep movsb
        xor ecx, ecx
        mov eax, save
        jmp L10
    L12:
        mov edi, line
        mov eax, x
        add edi, dword_4db260
        dec lines
        mov line, edi
        jne L7
        jmp done
    L13:
        mov edx, screen_width
        mov ecx, x
        mov line, edi
        sub edx, ecx
        mov left, edx
        xor ecx, ecx
    L14:
        mov cl, [esi]
        inc esi
        test cl, cl
        js L15
        add edi, ecx
        sub edx, ecx
        jg L14
        jmp L17
    L15:
        and ecx, 127
        je L18
        sub edx, ecx
        jg L16
        add ecx, edx
    L16:
        mov save, edx
        mov ebx, ecx
        shr ecx, 2
        and ebx, 3
        rep movsd
        mov ecx, ebx
        rep movsb
        xor ecx, ecx
        mov edx, save
        test edx, edx
        jg L14
        sub esi, edx
    L17:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L17
        and ecx, 127
        je L18
        add esi, ecx
        jmp L17
    L18:
        mov edx, left
        mov edi, line
        add edi, dword_4db260
        dec lines
        mov line, edi
        jne L14
        jmp done
    L19:
        mov ebx, screen_height
        mov ecx, y
        sub ebx, ecx
        jmp L1
    L20:
        add lines, ecx
        xor eax, eax
    L21:
        mov al, [esi]
        inc esi
        test al, al
        jns L21
        and eax, 127
        je L22
        add esi, eax
        jmp L21
    L22:
        inc ecx
        jne L21
        xor edi, edi
        jmp L2
    done:
    }
}

/* 0x419820: draw a picture as it is, mirrored */
void spr_plain_mirror(const void *pic, int x, int y)
{
    int width, height, lines, line, save, left;

    __asm {
        mov edi, dword_4db260
        mov esi, pic
        mov ecx, y
        mov edx, x
        imul edi, ecx
        mov eax, [esi]
        mov ebx, eax
        add esi, 4
        shr ebx, 16
        and eax, 07fffh
        mov width, eax
        mov height, ebx
        test edx, edx
        js done
        cmp ecx, screen_height
        jge done
        add ecx, ebx
        jle done
        sub edx, eax
        cmp edx, screen_width
        jge done
        cmp ecx, screen_height
        jg L31
    L1:
        mov lines, ebx
        mov ecx, y
        test ecx, ecx
        jl L32
    L2:
        add edi, dword_4db264
        mov edx, x
        cmp edx, screen_width
        jge L10
        mov ecx, width
        lea edi, [edi + edx]
        sub edx, ecx
        js L21
        mov line, edi
        xor ecx, ecx
        jmp L4
    L3:
        sub edi, ecx
    L4:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L3
        and ecx, 127
        je L9
        mov ebx, ecx
        shr ecx, 2
        je L6
    L5:
        mov eax, [esi]
        add esi, 4
        bswap eax
        mov [edi-3], eax
        sub edi, 4
        dec ecx
        jne L5
    L6:
        and ebx, 3
        je L8
    L7:
        mov al, [esi]
        inc esi
        mov [edi], al
        dec edi
        dec ebx
        jne L7
    L8:
        jmp L4
    L9:
        mov edi, line
        mov eax, dword_4db260
        add edi, eax
        dec lines
        mov line, edi
        jg L4
        jmp done
    L10:
        mov eax, screen_width
        xor ecx, ecx
        lea edi, [edi + eax - 1]
        sub eax, edx
        mov left, eax
        mov line, edi
    L11:
        mov cl, [esi]
        inc esi
        test cl, cl
        js L12
        add eax, ecx
        js L11
        sub edi, eax
        jmp L14
    L12:
        and ecx, 127
        je L20
        add esi, ecx
        add eax, ecx
        js L11
        mov ecx, eax
        je L14
        sub esi, eax
        jmp L15
    L13:
        sub edi, ecx
    L14:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L13
        and ecx, 127
        je L20
    L15:
        mov save, eax
        mov ebx, ecx
        shr ecx, 2
        je L17
    L16:
        mov eax, [esi]
        add esi, 4
        bswap eax
        mov [edi-3], eax
        sub edi, 4
        dec ecx
        jne L16
    L17:
        and ebx, 3
        je L19
    L18:
        mov al, [esi]
        inc esi
        mov [edi], al
        dec edi
        dec ebx
        jne L18
    L19:
        xor ecx, ecx
        mov eax, save
        jmp L14
    L20:
        mov edi, line
        mov eax, left
        add edi, dword_4db260
        dec lines
        mov line, edi
        jne L11
        jmp done
    L21:
        mov line, edi
        mov edx, x
        xor ecx, ecx
        inc edx
    L22:
        mov cl, [esi]
        inc esi
        test cl, cl
        js L23
        sub edi, ecx
        sub edx, ecx
        jg L22
        jmp L29
    L23:
        and ecx, 127
        je L30
        sub edx, ecx
        jg L24
        add ecx, edx
    L24:
        mov save, edx
        mov ebx, ecx
        shr ecx, 2
        je L26
    L25:
        mov eax, [esi]
        add esi, 4
        bswap eax
        mov [edi-3], eax
        sub edi, 4
        dec ecx
        jne L25
    L26:
        and ebx, 3
        je L28
    L27:
        mov al, [esi]
        inc esi
        mov [edi], al
        dec edi
        dec ebx
        jne L27
    L28:
        xor ecx, ecx
        mov edx, save
        test edx, edx
        jg L22
        sub esi, edx
    L29:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L29
        and ecx, 127
        je L30
        add esi, ecx
        jmp L29
    L30:
        mov edx, x
        mov edi, line
        inc edx
        add edi, dword_4db260
        dec lines
        mov line, edi
        jne L22
        jmp done
    L31:
        mov ebx, screen_height
        mov ecx, y
        sub ebx, ecx
        jmp L1
    L32:
        add lines, ecx
        xor eax, eax
    L33:
        mov al, [esi]
        inc esi
        test al, al
        jns L33
        and eax, 127
        je L34
        add esi, eax
        jmp L33
    L34:
        inc ecx
        jne L33
        xor edi, edi
        jmp L2
    done:
    }
}

/* 0x419a50: draw a picture with delta added to every pixel */
void spr_shift(const void *pic, int x, int y, int delta)
{
    int width, height, lines, line, save, left;

    __asm {
        mov eax, delta
        mov edi, dword_4db260
        mov ah, al
        mov esi, pic
        mov word ptr delta, ax
        mov ecx, y
        mov word ptr delta[2], ax
        mov edx, x
        imul edi, ecx
        mov eax, [esi]
        mov ebx, eax
        add esi, 4
        shr ebx, 16
        and eax, 07fffh
        mov width, eax
        mov height, ebx
        cmp edx, screen_width
        jge done
        cmp ecx, screen_height
        jge done
        add edx, eax
        jle done
        add ecx, ebx
        jle done
        cmp ecx, screen_height
        jg L22
    L1:
        mov lines, ebx
        mov ecx, y
        test ecx, ecx
        jl L23
    L2:
        add edi, dword_4db264
        mov edx, x
        test edx, edx
        js L7
        mov ecx, width
        mov eax, screen_width
        add ecx, edx
        cmp ecx, eax
        lea edi, [edi + edx]
        jge L15
        mov line, edi
        xor ecx, ecx
        jmp L4
    L3:
        add edi, ecx
    L4:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L3
        and ecx, 127
        je L6
        mov edx, delta
    L5:
        mov al, [esi]
        inc edi
        inc esi
        add al, dl
        dec ecx
        mov [edi-1], al
        jne L5
        jmp L4
    L6:
        mov edi, line
        mov eax, dword_4db260
        add edi, eax
        dec lines
        mov line, edi
        jg L4
        jmp done
    L7:
        mov eax, x
        mov line, edi
        xor ecx, ecx
    L8:
        mov cl, [esi]
        inc esi
        test cl, cl
        js L9
        add eax, ecx
        js L8
        add edi, eax
        jmp L11
    L9:
        and ecx, 127
        je L14
        add esi, ecx
        add eax, ecx
        js L8
        mov ecx, eax
        je L11
        sub esi, eax
        jmp L12
    L10:
        add edi, ecx
    L11:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L10
        and ecx, 127
        je L14
    L12:
        mov save, eax
        mov edx, delta
    L13:
        mov al, [esi]
        inc edi
        inc esi
        add al, dl
        dec ecx
        mov [edi-1], al
        jne L13
        xor ecx, ecx
        mov eax, save
        jmp L11
    L14:
        mov edi, line
        mov eax, x
        add edi, dword_4db260
        dec lines
        mov line, edi
        jne L8
        jmp done
    L15:
        mov edx, screen_width
        mov ecx, x
        mov line, edi
        sub edx, ecx
        mov left, edx
        xor ecx, ecx
    L16:
        mov cl, [esi]
        inc esi
        test cl, cl
        js L17
        add edi, ecx
        sub edx, ecx
        jg L16
        jmp L20
    L17:
        and ecx, 127
        je L21
        sub edx, ecx
        jg L18
        add ecx, edx
    L18:
        mov save, edx
        mov edx, delta
    L19:
        mov al, [esi]
        inc edi
        inc esi
        add al, dl
        dec ecx
        mov [edi-1], al
        jne L19
        xor ecx, ecx
        mov edx, save
        test edx, edx
        jg L16
        sub esi, edx
    L20:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L20
        and ecx, 127
        je L21
        add esi, ecx
        jmp L20
    L21:
        mov edx, left
        mov edi, line
        add edi, dword_4db260
        dec lines
        mov line, edi
        jne L16
        jmp done
    L22:
        mov ebx, screen_height
        mov ecx, y
        sub ebx, ecx
        jmp L1
    L23:
        add lines, ecx
        xor eax, eax
    L24:
        mov al, [esi]
        inc esi
        test al, al
        jns L24
        and eax, 127
        je L25
        add esi, eax
        jmp L24
    L25:
        inc ecx
        jne L24
        xor edi, edi
        jmp L2
    done:
    }
}

/* 0x419c40: draw a picture with delta added to every pixel, mirrored */
void spr_shift_mirror(const void *pic, int x, int y, int delta)
{
    int width, height, lines, line, save, left;

    __asm {
        mov eax, delta
        mov edi, dword_4db260
        mov ah, al
        mov esi, pic
        mov word ptr delta, ax
        mov ecx, y
        mov word ptr delta[2], ax
        mov edx, x
        imul edi, ecx
        mov eax, [esi]
        mov ebx, eax
        add esi, 4
        shr ebx, 16
        and eax, 07fffh
        mov width, eax
        mov height, ebx
        test edx, edx
        js done
        cmp ecx, screen_height
        jge done
        add ecx, ebx
        jle done
        sub edx, eax
        cmp edx, screen_width
        jge done
        cmp ecx, screen_height
        jg L22
    L1:
        mov lines, ebx
        mov ecx, y
        test ecx, ecx
        jl L23
    L2:
        add edi, dword_4db264
        mov edx, x
        cmp edx, screen_width
        jge L7
        mov ecx, width
        lea edi, [edi + edx]
        sub edx, ecx
        js L15
        mov line, edi
        xor ecx, ecx
        jmp L4
    L3:
        sub edi, ecx
    L4:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L3
        and ecx, 127
        je L6
        mov edx, delta
    L5:
        mov al, [esi]
        dec edi
        inc esi
        add al, dl
        dec ecx
        mov [edi+1], al
        jne L5
        jmp L4
    L6:
        mov edi, line
        mov eax, dword_4db260
        add edi, eax
        dec lines
        mov line, edi
        jg L4
        jmp done
    L7:
        mov eax, screen_width
        xor ecx, ecx
        lea edi, [edi + eax - 1]
        sub eax, edx
        mov left, eax
        mov line, edi
    L8:
        mov cl, [esi]
        inc esi
        test cl, cl
        js L9
        add eax, ecx
        js L8
        sub edi, eax
        jmp L11
    L9:
        and ecx, 127
        je L14
        add esi, ecx
        add eax, ecx
        js L8
        mov ecx, eax
        je L11
        sub esi, eax
        jmp L12
    L10:
        sub edi, ecx
    L11:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L10
        and ecx, 127
        je L14
    L12:
        mov save, eax
        mov edx, delta
    L13:
        mov al, [esi]
        dec edi
        inc esi
        add al, dl
        dec ecx
        mov [edi+1], al
        jne L13
        xor ecx, ecx
        mov eax, save
        jmp L11
    L14:
        mov edi, line
        mov eax, left
        add edi, dword_4db260
        dec lines
        mov line, edi
        jne L8
        jmp done
    L15:
        mov line, edi
        mov edx, x
        xor ecx, ecx
        inc edx
    L16:
        mov cl, [esi]
        inc esi
        test cl, cl
        js L17
        sub edi, ecx
        sub edx, ecx
        jg L16
        jmp L20
    L17:
        and ecx, 127
        je L21
        sub edx, ecx
        jg L18
        add ecx, edx
    L18:
        mov save, edx
        mov edx, delta
    L19:
        mov al, [esi]
        dec edi
        inc esi
        add al, dl
        dec ecx
        mov [edi+1], al
        jne L19
        xor ecx, ecx
        mov edx, save
        test edx, edx
        jg L16
        sub esi, edx
    L20:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L20
        and ecx, 127
        je L21
        add esi, ecx
        jmp L20
    L21:
        mov edx, x
        mov edi, line
        inc edx
        add edi, dword_4db260
        dec lines
        mov line, edi
        jne L16
        jmp done
    L22:
        mov ebx, screen_height
        mov ecx, y
        sub ebx, ecx
        jmp L1
    L23:
        add lines, ecx
        xor eax, eax
    L24:
        mov al, [esi]
        inc esi
        test al, al
        jns L24
        and eax, 127
        je L25
        add esi, eax
        jmp L24
    L25:
        inc ecx
        jne L24
        xor edi, edi
        jmp L2
    done:
    }
}

/* 0x419e30: draw a picture translucent: each pixel mixed with what is on the screen */
void spr_translucent(const void *pic, int x, int y)
{
    int width, height, lines, line, save, left;

    __asm {
        mov edi, dword_4db260
        mov esi, pic
        mov ecx, y
        mov edx, x
        imul edi, ecx
        mov eax, [esi]
        mov ebx, eax
        add esi, 4
        shr ebx, 16
        and eax, 07fffh
        mov width, eax
        mov height, ebx
        cmp edx, screen_width
        jge done
        cmp ecx, screen_height
        jge done
        add edx, eax
        jle done
        add ecx, ebx
        jle done
        cmp ecx, screen_height
        jg L22
    L1:
        mov lines, ebx
        mov ecx, y
        test ecx, ecx
        jl L23
    L2:
        add edi, dword_4db264
        mov edx, x
        test edx, edx
        js L7
        mov ecx, width
        mov eax, screen_width
        add ecx, edx
        cmp ecx, eax
        lea edi, [edi + edx]
        jge L15
        mov line, edi
        xor ecx, ecx
        jmp L4
    L3:
        add edi, ecx
    L4:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L3
        and ecx, 127
        je L6
        mov ebx, offset trans_lut_4c58e0
        xor eax, eax
    L5:
        mov ah, [esi]
        mov al, [edi]
        inc edi
        inc esi
        mov dl, [ebx+eax]
        dec ecx
        mov [edi-1], dl
        jne L5
        jmp L4
    L6:
        mov edi, line
        mov eax, dword_4db260
        add edi, eax
        dec lines
        mov line, edi
        jg L4
        jmp done
    L7:
        mov eax, x
        mov line, edi
        xor ecx, ecx
    L8:
        mov cl, [esi]
        inc esi
        test cl, cl
        js L9
        add eax, ecx
        js L8
        add edi, eax
        jmp L11
    L9:
        and ecx, 127
        je L14
        add esi, ecx
        add eax, ecx
        js L8
        mov ecx, eax
        je L11
        sub esi, eax
        jmp L12
    L10:
        add edi, ecx
    L11:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L10
        and ecx, 127
        je L14
    L12:
        mov save, eax
        mov ebx, offset trans_lut_4c58e0
        xor eax, eax
    L13:
        mov ah, [esi]
        mov al, [edi]
        inc edi
        inc esi
        mov dl, [ebx+eax]
        dec ecx
        mov [edi-1], dl
        jne L13
        xor ecx, ecx
        mov eax, save
        jmp L11
    L14:
        mov edi, line
        mov eax, x
        add edi, dword_4db260
        dec lines
        mov line, edi
        jne L8
        jmp done
    L15:
        mov edx, screen_width
        mov ecx, x
        mov line, edi
        sub edx, ecx
        mov left, edx
        xor ecx, ecx
    L16:
        mov cl, [esi]
        inc esi
        test cl, cl
        js L17
        add edi, ecx
        sub edx, ecx
        jg L16
        jmp L20
    L17:
        and ecx, 127
        je L21
        sub edx, ecx
        jg L18
        add ecx, edx
    L18:
        mov save, edx
        mov ebx, offset trans_lut_4c58e0
        xor eax, eax
    L19:
        mov ah, [esi]
        mov al, [edi]
        inc edi
        inc esi
        mov dl, [ebx+eax]
        dec ecx
        mov [edi-1], dl
        jne L19
        xor ecx, ecx
        mov edx, save
        test edx, edx
        jg L16
        sub esi, edx
    L20:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L20
        and ecx, 127
        je L21
        add esi, ecx
        jmp L20
    L21:
        mov edx, left
        mov edi, line
        add edi, dword_4db260
        dec lines
        mov line, edi
        jne L16
        jmp done
    L22:
        mov ebx, screen_height
        mov ecx, y
        sub ebx, ecx
        jmp L1
    L23:
        add lines, ecx
        xor eax, eax
    L24:
        mov al, [esi]
        inc esi
        test al, al
        jns L24
        and eax, 127
        je L25
        add esi, eax
        jmp L24
    L25:
        inc ecx
        jne L24
        xor edi, edi
        jmp L2
    done:
    }
}

/* 0x41a030: draw a picture translucent: each pixel mixed with what is on the screen, mirrored */
void spr_translucent_mirror(const void *pic, int x, int y)
{
    int width, height, lines, line, save, left;

    __asm {
        mov edi, dword_4db260
        mov esi, pic
        mov ecx, y
        mov edx, x
        imul edi, ecx
        mov eax, [esi]
        mov ebx, eax
        add esi, 4
        shr ebx, 16
        and eax, 07fffh
        mov width, eax
        mov height, ebx
        test edx, edx
        js done
        cmp ecx, screen_height
        jge done
        add ecx, ebx
        jle done
        sub edx, eax
        cmp edx, screen_width
        jge done
        cmp ecx, screen_height
        jg L22
    L1:
        mov lines, ebx
        mov ecx, y
        test ecx, ecx
        jl L23
    L2:
        add edi, dword_4db264
        mov edx, x
        cmp edx, screen_width
        jge L7
        mov ecx, width
        lea edi, [edi + edx]
        sub edx, ecx
        js L15
        mov line, edi
        xor ecx, ecx
        jmp L4
    L3:
        sub edi, ecx
    L4:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L3
        and ecx, 127
        je L6
        mov ebx, offset trans_lut_4c58e0
        xor eax, eax
    L5:
        mov ah, [esi]
        mov al, [edi]
        dec edi
        inc esi
        mov dl, [ebx+eax]
        dec ecx
        mov [edi+1], dl
        jne L5
        jmp L4
    L6:
        mov edi, line
        mov eax, dword_4db260
        add edi, eax
        dec lines
        mov line, edi
        jg L4
        jmp done
    L7:
        mov eax, screen_width
        xor ecx, ecx
        lea edi, [edi + eax - 1]
        sub eax, edx
        mov left, eax
        mov line, edi
    L8:
        mov cl, [esi]
        inc esi
        test cl, cl
        js L9
        add eax, ecx
        js L8
        sub edi, eax
        jmp L11
    L9:
        and ecx, 127
        je L14
        add esi, ecx
        add eax, ecx
        js L8
        mov ecx, eax
        je L11
        sub esi, eax
        jmp L12
    L10:
        sub edi, ecx
    L11:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L10
        and ecx, 127
        je L14
    L12:
        mov save, eax
        mov ebx, offset trans_lut_4c58e0
        xor eax, eax
    L13:
        mov ah, [esi]
        mov al, [edi]
        dec edi
        inc esi
        mov dl, [ebx+eax]
        dec ecx
        mov [edi+1], dl
        jne L13
        xor ecx, ecx
        mov eax, save
        jmp L11
    L14:
        mov edi, line
        mov eax, left
        add edi, dword_4db260
        dec lines
        mov line, edi
        jne L8
        jmp done
    L15:
        mov line, edi
        mov edx, x
        xor ecx, ecx
        inc edx
    L16:
        mov cl, [esi]
        inc esi
        test cl, cl
        js L17
        sub edi, ecx
        sub edx, ecx
        jg L16
        jmp L20
    L17:
        and ecx, 127
        je L21
        sub edx, ecx
        jg L18
        add ecx, edx
    L18:
        mov save, edx
        mov ebx, offset trans_lut_4c58e0
        xor eax, eax
    L19:
        mov ah, [esi]
        mov al, [edi]
        dec edi
        inc esi
        mov dl, [ebx+eax]
        dec ecx
        mov [edi+1], dl
        jne L19
        xor ecx, ecx
        mov edx, save
        test edx, edx
        jg L16
        sub esi, edx
    L20:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L20
        and ecx, 127
        je L21
        add esi, ecx
        jmp L20
    L21:
        mov edx, x
        mov edi, line
        inc edx
        add edi, dword_4db260
        dec lines
        mov line, edi
        jne L16
        jmp done
    L22:
        mov ebx, screen_height
        mov ecx, y
        sub ebx, ecx
        jmp L1
    L23:
        add lines, ecx
        xor eax, eax
    L24:
        mov al, [esi]
        inc esi
        test al, al
        jns L24
        and eax, 127
        je L25
        add esi, eax
        jmp L24
    L25:
        inc ecx
        jne L24
        xor edi, edi
        jmp L2
    done:
    }
}

/* 0x41a230: draw a picture as a silhouette in one colour */
void spr_silhouette(const void *pic, int x, int y, int colour)
{
    int width, height, lines, line, save, left;

    __asm {
        mov eax, colour
        mov edi, dword_4db260
        mov ah, al
        mov esi, pic
        mov word ptr colour, ax
        mov ecx, y
        mov word ptr colour[2], ax
        mov edx, x
        imul edi, ecx
        mov eax, [esi]
        mov ebx, eax
        add esi, 4
        shr ebx, 16
        and eax, 07fffh
        mov width, eax
        mov height, ebx
        cmp edx, screen_width
        jge done
        cmp ecx, screen_height
        jge done
        add edx, eax
        jle done
        add ecx, ebx
        jle done
        cmp ecx, screen_height
        jg L19
    L1:
        mov lines, ebx
        mov ecx, y
        test ecx, ecx
        jl L20
    L2:
        add edi, dword_4db264
        mov edx, x
        test edx, edx
        js L6
        mov ecx, width
        mov eax, screen_width
        add ecx, edx
        cmp ecx, eax
        lea edi, [edi + edx]
        jge L13
        mov line, edi
        xor ecx, ecx
        jmp L4
    L3:
        add edi, ecx
    L4:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L3
        and ecx, 127
        je L5
        mov eax, colour
        mov ebx, ecx
        shr ecx, 2
        add esi, ebx
        and ebx, 3
        rep stosd
        mov ecx, ebx
        rep stosb
        jmp L4
    L5:
        mov edi, line
        mov eax, dword_4db260
        add edi, eax
        dec lines
        mov line, edi
        jg L4
        jmp done
    L6:
        mov eax, x
        mov line, edi
        xor ecx, ecx
    L7:
        mov cl, [esi]
        inc esi
        test cl, cl
        js L8
        add eax, ecx
        js L7
        add edi, eax
        jmp L10
    L8:
        and ecx, 127
        je L12
        add esi, ecx
        add eax, ecx
        js L7
        mov ecx, eax
        je L10
        sub esi, eax
        jmp L11
    L9:
        add edi, ecx
    L10:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L9
        and ecx, 127
        je L12
    L11:
        mov save, eax
        mov eax, colour
        mov ebx, ecx
        shr ecx, 2
        add esi, ebx
        and ebx, 3
        rep stosd
        mov ecx, ebx
        rep stosb
        xor ecx, ecx
        mov eax, save
        jmp L10
    L12:
        mov edi, line
        mov eax, x
        add edi, dword_4db260
        dec lines
        mov line, edi
        jne L7
        jmp done
    L13:
        mov edx, screen_width
        mov ecx, x
        mov line, edi
        sub edx, ecx
        mov left, edx
        xor ecx, ecx
    L14:
        mov cl, [esi]
        inc esi
        test cl, cl
        js L15
        add edi, ecx
        sub edx, ecx
        jg L14
        jmp L17
    L15:
        and ecx, 127
        je L18
        sub edx, ecx
        jg L16
        add ecx, edx
    L16:
        mov save, edx
        mov eax, colour
        mov ebx, ecx
        shr ecx, 2
        add esi, ebx
        and ebx, 3
        rep stosd
        mov ecx, ebx
        rep stosb
        xor ecx, ecx
        mov edx, save
        test edx, edx
        jg L14
        sub esi, edx
    L17:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L17
        and ecx, 127
        je L18
        add esi, ecx
        jmp L17
    L18:
        mov edx, left
        mov edi, line
        add edi, dword_4db260
        dec lines
        mov line, edi
        jne L14
        jmp done
    L19:
        mov ebx, screen_height
        mov ecx, y
        sub ebx, ecx
        jmp L1
    L20:
        add lines, ecx
        xor eax, eax
    L21:
        mov al, [esi]
        inc esi
        test al, al
        jns L21
        and eax, 127
        je L22
        add esi, eax
        jmp L21
    L22:
        inc ecx
        jne L21
        xor edi, edi
        jmp L2
    done:
    }
}

/* 0x41a430: draw a picture as a silhouette in one colour, mirrored */
void spr_silhouette_mirror(const void *pic, int x, int y, int colour)
{
    int width, height, lines, line, save, left;

    __asm {
        mov eax, colour
        mov edi, dword_4db260
        mov ah, al
        mov esi, pic
        mov word ptr colour, ax
        mov ecx, y
        mov word ptr colour[2], ax
        mov edx, x
        imul edi, ecx
        mov eax, [esi]
        mov ebx, eax
        add esi, 4
        shr ebx, 16
        and eax, 07fffh
        mov width, eax
        mov height, ebx
        test edx, edx
        js done
        cmp ecx, screen_height
        jge done
        add ecx, ebx
        jle done
        sub edx, eax
        cmp edx, screen_width
        jge done
        cmp ecx, screen_height
        jg L19
    L1:
        mov lines, ebx
        mov ecx, y
        test ecx, ecx
        jl L20
    L2:
        add edi, dword_4db264
        mov edx, x
        cmp edx, screen_width
        jge L6
        mov ecx, width
        lea edi, [edi + edx]
        sub edx, ecx
        js L13
        mov line, edi
        xor ecx, ecx
        jmp L4
    L3:
        sub edi, ecx
    L4:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L3
        and ecx, 127
        je L5
        std
        sub edi, 3
        mov eax, colour
        mov ebx, ecx
        shr ecx, 2
        add esi, ebx
        and ebx, 3
        rep stosd
        mov ecx, ebx
        add edi, 3
        rep stosb
        cld
        jmp L4
    L5:
        mov edi, line
        mov eax, dword_4db260
        add edi, eax
        dec lines
        mov line, edi
        jg L4
        jmp done
    L6:
        mov eax, screen_width
        xor ecx, ecx
        lea edi, [edi + eax - 1]
        sub eax, edx
        mov left, eax
        mov line, edi
    L7:
        mov cl, [esi]
        inc esi
        test cl, cl
        js L8
        add eax, ecx
        js L7
        sub edi, eax
        jmp L10
    L8:
        and ecx, 127
        je L12
        add esi, ecx
        add eax, ecx
        js L7
        mov ecx, eax
        je L10
        sub esi, eax
        jmp L11
    L9:
        sub edi, ecx
    L10:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L9
        and ecx, 127
        je L12
    L11:
        mov save, eax
        std
        sub edi, 3
        mov eax, colour
        mov ebx, ecx
        shr ecx, 2
        add esi, ebx
        and ebx, 3
        rep stosd
        mov ecx, ebx
        add edi, 3
        rep stosb
        cld
        xor ecx, ecx
        mov eax, save
        jmp L10
    L12:
        mov edi, line
        mov eax, left
        add edi, dword_4db260
        dec lines
        mov line, edi
        jne L7
        jmp done
    L13:
        mov line, edi
        mov edx, x
        xor ecx, ecx
        inc edx
    L14:
        mov cl, [esi]
        inc esi
        test cl, cl
        js L15
        sub edi, ecx
        sub edx, ecx
        jg L14
        jmp L17
    L15:
        and ecx, 127
        je L18
        sub edx, ecx
        jg L16
        add ecx, edx
    L16:
        mov save, edx
        std
        sub edi, 3
        mov eax, colour
        mov ebx, ecx
        shr ecx, 2
        add esi, ebx
        and ebx, 3
        rep stosd
        mov ecx, ebx
        add edi, 3
        rep stosb
        cld
        xor ecx, ecx
        mov edx, save
        test edx, edx
        jg L14
        sub esi, edx
    L17:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L17
        and ecx, 127
        je L18
        add esi, ecx
        jmp L17
    L18:
        mov edx, x
        mov edi, line
        inc edx
        add edi, dword_4db260
        dec lines
        mov line, edi
        jne L14
        jmp done
    L19:
        mov ebx, screen_height
        mov ecx, y
        sub ebx, ecx
        jmp L1
    L20:
        add lines, ecx
        xor eax, eax
    L21:
        mov al, [esi]
        inc esi
        test al, al
        jns L21
        and eax, 127
        je L22
        add esi, eax
        jmp L21
    L22:
        inc ecx
        jne L21
        xor edi, edi
        jmp L2
    done:
    }
}

/* 0x41a650: draw a picture tinted: each pixel mixed with colour */
void spr_tint(const void *pic, int x, int y, int colour)
{
    int width, height, lines, line, save, left;

    __asm {
        mov edi, dword_4db260
        mov esi, pic
        mov ecx, y
        mov edx, x
        imul edi, ecx
        mov eax, [esi]
        mov ebx, eax
        add esi, 4
        shr ebx, 16
        and eax, 07fffh
        mov width, eax
        mov height, ebx
        cmp edx, screen_width
        jge done
        cmp ecx, screen_height
        jge done
        add edx, eax
        jle done
        add ecx, ebx
        jle done
        cmp ecx, screen_height
        jg L22
    L1:
        mov lines, ebx
        mov ecx, y
        test ecx, ecx
        jl L23
    L2:
        add edi, dword_4db264
        mov edx, x
        test edx, edx
        js L7
        mov ecx, width
        mov eax, screen_width
        add ecx, edx
        cmp ecx, eax
        lea edi, [edi + edx]
        jge L15
        mov line, edi
        xor ecx, ecx
        jmp L4
    L3:
        add edi, ecx
    L4:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L3
        and ecx, 127
        je L6
        xor eax, eax
        mov ebx, offset trans_lut_4c58e0
        mov ah, byte ptr colour
    L5:
        mov al, [esi]
        inc edi
        inc esi
        dec ecx
        mov dl, [ebx+eax]
        mov [edi-1], dl
        jne L5
        jmp L4
    L6:
        mov edi, line
        mov eax, dword_4db260
        add edi, eax
        dec lines
        mov line, edi
        jg L4
        jmp done
    L7:
        mov eax, x
        mov line, edi
        xor ecx, ecx
    L8:
        mov cl, [esi]
        inc esi
        test cl, cl
        js L9
        add eax, ecx
        js L8
        add edi, eax
        jmp L11
    L9:
        and ecx, 127
        je L14
        add esi, ecx
        add eax, ecx
        js L8
        mov ecx, eax
        je L11
        sub esi, eax
        jmp L12
    L10:
        add edi, ecx
    L11:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L10
        and ecx, 127
        je L14
    L12:
        mov save, eax
        xor eax, eax
        mov ebx, offset trans_lut_4c58e0
        mov ah, byte ptr colour
    L13:
        mov al, [esi]
        inc edi
        inc esi
        dec ecx
        mov dl, [ebx+eax]
        mov [edi-1], dl
        jne L13
        xor ecx, ecx
        mov eax, save
        jmp L11
    L14:
        mov edi, line
        mov eax, x
        add edi, dword_4db260
        dec lines
        mov line, edi
        jne L8
        jmp done
    L15:
        mov edx, screen_width
        mov ecx, x
        mov line, edi
        sub edx, ecx
        mov left, edx
        xor ecx, ecx
    L16:
        mov cl, [esi]
        inc esi
        test cl, cl
        js L17
        add edi, ecx
        sub edx, ecx
        jg L16
        jmp L20
    L17:
        and ecx, 127
        je L21
        sub edx, ecx
        jg L18
        add ecx, edx
    L18:
        mov save, edx
        xor eax, eax
        mov ebx, offset trans_lut_4c58e0
        mov ah, byte ptr colour
    L19:
        mov al, [esi]
        inc edi
        inc esi
        dec ecx
        mov dl, [ebx+eax]
        mov [edi-1], dl
        jne L19
        xor ecx, ecx
        mov edx, save
        test edx, edx
        jg L16
        sub esi, edx
    L20:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L20
        and ecx, 127
        je L21
        add esi, ecx
        jmp L20
    L21:
        mov edx, left
        mov edi, line
        add edi, dword_4db260
        dec lines
        mov line, edi
        jne L16
        jmp done
    L22:
        mov ebx, screen_height
        mov ecx, y
        sub ebx, ecx
        jmp L1
    L23:
        add lines, ecx
        xor eax, eax
    L24:
        mov al, [esi]
        inc esi
        test al, al
        jns L24
        and eax, 127
        je L25
        add esi, eax
        jmp L24
    L25:
        inc ecx
        jne L24
        xor edi, edi
        jmp L2
    done:
    }
}

/* 0x41a850: draw a picture tinted: each pixel mixed with colour, mirrored */
void spr_tint_mirror(const void *pic, int x, int y, int colour)
{
    int width, height, lines, line, save, left;

    __asm {
        mov edi, dword_4db260
        mov esi, pic
        mov ecx, y
        mov edx, x
        imul edi, ecx
        mov eax, [esi]
        mov ebx, eax
        add esi, 4
        shr ebx, 16
        and eax, 07fffh
        mov width, eax
        mov height, ebx
        test edx, edx
        js done
        cmp ecx, screen_height
        jge done
        add ecx, ebx
        jle done
        sub edx, eax
        cmp edx, screen_width
        jge done
        cmp ecx, screen_height
        jg L22
    L1:
        mov lines, ebx
        mov ecx, y
        test ecx, ecx
        jl L23
    L2:
        add edi, dword_4db264
        mov edx, x
        cmp edx, screen_width
        jge L7
        mov ecx, width
        lea edi, [edi + edx]
        sub edx, ecx
        js L15
        mov line, edi
        xor ecx, ecx
        jmp L4
    L3:
        sub edi, ecx
    L4:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L3
        and ecx, 127
        je L6
        mov ebx, offset trans_lut_4c58e0
        xor eax, eax
        mov ah, byte ptr colour
    L5:
        mov al, [esi]
        dec edi
        inc esi
        dec ecx
        mov dl, [ebx+eax]
        mov [edi+1], dl
        jne L5
        jmp L4
    L6:
        mov edi, line
        mov eax, dword_4db260
        add edi, eax
        dec lines
        mov line, edi
        jg L4
        jmp done
    L7:
        mov eax, screen_width
        xor ecx, ecx
        lea edi, [edi + eax - 1]
        sub eax, edx
        mov left, eax
        mov line, edi
    L8:
        mov cl, [esi]
        inc esi
        test cl, cl
        js L9
        add eax, ecx
        js L8
        sub edi, eax
        jmp L11
    L9:
        and ecx, 127
        je L14
        add esi, ecx
        add eax, ecx
        js L8
        mov ecx, eax
        je L11
        sub esi, eax
        jmp L12
    L10:
        sub edi, ecx
    L11:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L10
        and ecx, 127
        je L14
    L12:
        mov save, eax
        mov ebx, offset trans_lut_4c58e0
        xor eax, eax
        mov ah, byte ptr colour
    L13:
        mov al, [esi]
        dec edi
        inc esi
        dec ecx
        mov dl, [ebx+eax]
        mov [edi+1], dl
        jne L13
        xor ecx, ecx
        mov eax, save
        jmp L11
    L14:
        mov edi, line
        mov eax, left
        add edi, dword_4db260
        dec lines
        mov line, edi
        jne L8
        jmp done
    L15:
        mov line, edi
        mov edx, x
        xor ecx, ecx
        inc edx
    L16:
        mov cl, [esi]
        inc esi
        test cl, cl
        js L17
        sub edi, ecx
        sub edx, ecx
        jg L16
        jmp L20
    L17:
        and ecx, 127
        je L21
        sub edx, ecx
        jg L18
        add ecx, edx
    L18:
        mov save, edx
        mov ebx, offset trans_lut_4c58e0
        xor eax, eax
        mov ah, byte ptr colour
    L19:
        mov al, [esi]
        dec edi
        inc esi
        dec ecx
        mov dl, [ebx+eax]
        mov [edi+1], dl
        jne L19
        xor ecx, ecx
        mov edx, save
        test edx, edx
        jg L16
        sub esi, edx
    L20:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns L20
        and ecx, 127
        je L21
        add esi, ecx
        jmp L20
    L21:
        mov edx, x
        mov edi, line
        inc edx
        add edi, dword_4db260
        dec lines
        mov line, edi
        jne L16
        jmp done
    L22:
        mov ebx, screen_height
        mov ecx, y
        sub ebx, ecx
        jmp L1
    L23:
        add lines, ecx
        xor eax, eax
    L24:
        mov al, [esi]
        inc esi
        test al, al
        jns L24
        and eax, 127
        je L25
        add esi, eax
        jmp L24
    L25:
        inc ecx
        jne L24
        xor edi, edi
        jmp L2
    done:
    }
}
