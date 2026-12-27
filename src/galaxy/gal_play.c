/* GALAXY, assembler: mixing for the output */
#include "gal_asm.h"

/* 0x4377da: the next of three buffers; not used in this version */
ASM_FILE void gal_next_buffer_4377da(void)
{
    __asm {
        push eax
        push ebx
        push ecx
        push edx
        xor eax, eax
        mov ax, gal_45ceb0
        mov cl, gal_45cee7
        and cl, 1
        shl eax, cl
        mov cl, byte ptr gal_card_45b2d0[1]
        and cl, 2
        shr cl, 1
        shl eax, cl
        inc gal_45b2f8
        cmp gal_45b2f8, 2
        jb L1
        mov gal_45b2f8, 0
    L1:
        xor ebx, ebx
        mov bl, gal_45b2f8
        imul ebx
        add eax, dword ptr gal_card_45b2d0[16]
        mov gal_45b2f2, eax
        pop edx
        pop ecx
        pop ebx
        pop eax
        ret
    }
}

/* 0x437e4a: the mixed samples to the form of the output */
ASM_FILE void gal_convert_437e4a(void)
{
    __asm {
        xor ebp, ebp
        mov bp, gal_45ceb0
        mov cl, gal_45cee7
        and cl, 1
        shl ebp, cl
        mov al, byte ptr gal_card_45b2d0[1]
        xor ebx, ebx
        xor ecx, ecx
        mov edx, gal_45cee0
        mov esi, gal_p_45ceb8
        mov edi, gal_45b2f2
        jmp gal_45cedc
    }
}

/* 0x437e7f: mix n samples of the music to `to`, at most 4096 at a time */
ASM_FILE void galaxy_437e7f(char *to, unsigned int n)
{
    __asm {
        enter 0, 0
        push es
        pushad
        mov eax, to
        mov gal_45b2f2, eax
    L1:
        mov ax, word ptr n
        cmp ax, 4096
        jbe L2
        mov ax, 4096
    L2:
        sub word ptr n, ax
        mov gal_45ceb0, ax
        push ebp
        call gal_mix_4378c4
        call gal_convert_437e4a
        pop ebp
        xor eax, eax
        mov ax, gal_45ceb0
        mov cl, gal_45cee7
        and cl, 1
        shl eax, cl
        mov cl, byte ptr gal_card_45b2d0[1]
        and cl, 2
        shr cl, 1
        shl eax, cl
        add gal_45b2f2, eax
        cmp word ptr n, 0
        jne L1
        mov dword ptr [esp+0x1c], 0
        popad
        pop es
        leave
        ret
    }
}

/* 0x437eea: add the game's own samples to n that are mixed already, at most 2048 at a time */
ASM_FILE void galaxy_437eea(char *to, unsigned int n)
{
    __asm {
        enter 0, 0
        push es
        push gal_45b2f2
        pushad
        mov eax, to
        mov gal_45b2f2, eax
    L1:
        mov ax, word ptr n
        cmp ax, 2048
        jbe L2
        mov ax, 2048
    L2:
        sub word ptr n, ax
        mov gal_45ceb0, ax
        push ebp
        call gal_mix_echo_437b7f
        mov eax, gal_44f2d2
        movzx ebx, gal_45ceb0
        mov ecx, gal_p_45ced0
        mov edx, offset gal_echo_45cef8
        mov esi, gal_p_45ceb8
        add esi, 0x4000
        mov edi, gal_p_45ceb8
        mov ebp, gal_44f2ce
        call gal_p_45cec8
        mov gal_44f2ce, ebp
        mov gal_44f2d2, eax
        call gal_convert_437e4a
        pop ebp
        xor eax, eax
        mov ax, gal_45ceb0
        mov cl, gal_45cee7
        and cl, 1
        shl eax, cl
        mov cl, byte ptr gal_card_45b2d0[1]
        and cl, 2
        shr cl, 1
        shl eax, cl
        add gal_45b2f2, eax
        cmp word ptr n, 0
        jne L1
        mov dword ptr [esp+0x1c], 0
        popad
        pop gal_45b2f2
        pop es
        leave
        ret
    }
}

/* 0x437fa5: what is in the output already, back into the mix buffer */
ASM_FILE void gal_unconvert_437fa5(void)
{
    __asm {
        cmp gal_45ce9c, 1
        jne L16
        movzx ebp, gal_45ceb0
        test ebp, ebp
        je L16
        mov cl, gal_45cee7
        and cl, 1
        mov esi, gal_45b2f2
        mov edi, gal_p_45ceb8
        shl ebp, cl
        sub ebp, 16
        test byte ptr gal_card_45b2d0[1], 2
        jne L8
        test gal_45cee7, 2
        jne L4
        test ebp, ebp
        js L2
    L1:
        mov al, byte ptr [esi]
        sub al, 128
        shl eax, 8
        add word ptr [edi], ax
        mov al, byte ptr [esi+1]
        sub al, 128
        shl eax, 8
        add word ptr [edi+2], ax
        mov al, byte ptr [esi+2]
        sub al, 128
        shl eax, 8
        add word ptr [edi+4], ax
        mov al, byte ptr [esi+3]
        sub al, 128
        shl eax, 8
        add word ptr [edi+6], ax
        mov al, byte ptr [esi+4]
        sub al, 128
        shl eax, 8
        add word ptr [edi+8], ax
        mov al, byte ptr [esi+5]
        sub al, 128
        shl eax, 8
        add word ptr [edi+10], ax
        mov al, byte ptr [esi+6]
        sub al, 128
        shl eax, 8
        add word ptr [edi+0xc], ax
        mov al, byte ptr [esi+7]
        sub al, 128
        shl eax, 8
        add word ptr [edi+0xe], ax
        mov al, byte ptr [esi+8]
        sub al, 128
        shl eax, 8
        add word ptr [edi+16], ax
        mov al, byte ptr [esi+9]
        sub al, 128
        shl eax, 8
        add word ptr [edi+0x12], ax
        mov al, byte ptr [esi+10]
        sub al, 128
        shl eax, 8
        add word ptr [edi+0x14], ax
        mov al, byte ptr [esi+0xb]
        sub al, 128
        shl eax, 8
        add word ptr [edi+0x16], ax
        mov al, byte ptr [esi+0xc]
        sub al, 128
        shl eax, 8
        add word ptr [edi+0x18], ax
        mov al, byte ptr [esi+0xd]
        sub al, 128
        shl eax, 8
        add word ptr [edi+0x1a], ax
        mov al, byte ptr [esi+0xe]
        sub al, 128
        shl eax, 8
        add word ptr [edi+0x1c], ax
        mov al, byte ptr [esi+0xf]
        sub al, 128
        shl eax, 8
        add word ptr [edi+0x1e], ax
        add esi, 16
        add edi, 32
        sub ebp, 16
        jns L1
    L2:
        add ebp, 16
        je L16
    L3:
        mov al, byte ptr [esi]
        inc esi
        sub al, 128
        shl eax, 8
        add word ptr [edi], ax
        add edi, 2
        dec ebp
        jne L3
        ret
    L4:
        test ebp, ebp
        js L6
    L5:
        xor eax, eax
        mov al, byte ptr [esi]
        sub eax, 128
        shl eax, 0x11
        add dword ptr [edi], eax
        xor eax, eax
        mov al, byte ptr [esi+1]
        sub eax, 128
        shl eax, 0x11
        add dword ptr [edi+4], eax
        xor eax, eax
        mov al, byte ptr [esi+2]
        sub eax, 128
        shl eax, 0x11
        add dword ptr [edi+8], eax
        xor eax, eax
        mov al, byte ptr [esi+3]
        sub eax, 128
        shl eax, 0x11
        add dword ptr [edi+0xc], eax
        xor eax, eax
        mov al, byte ptr [esi+4]
        sub eax, 128
        shl eax, 0x11
        add dword ptr [edi+16], eax
        xor eax, eax
        mov al, byte ptr [esi+5]
        sub eax, 128
        shl eax, 0x11
        add dword ptr [edi+0x14], eax
        xor eax, eax
        mov al, byte ptr [esi+6]
        sub eax, 128
        shl eax, 0x11
        add dword ptr [edi+0x18], eax
        xor eax, eax
        mov al, byte ptr [esi+7]
        sub eax, 128
        shl eax, 0x11
        add dword ptr [edi+0x1c], eax
        xor eax, eax
        mov al, byte ptr [esi+8]
        sub eax, 128
        shl eax, 0x11
        add dword ptr [edi+32], eax
        xor eax, eax
        mov al, byte ptr [esi+9]
        sub eax, 128
        shl eax, 0x11
        add dword ptr [edi+0x24], eax
        xor eax, eax
        mov al, byte ptr [esi+10]
        sub eax, 128
        shl eax, 0x11
        add dword ptr [edi+0x28], eax
        xor eax, eax
        mov al, byte ptr [esi+0xb]
        sub eax, 128
        shl eax, 0x11
        add dword ptr [edi+0x2c], eax
        xor eax, eax
        mov al, byte ptr [esi+0xc]
        sub eax, 128
        shl eax, 0x11
        add dword ptr [edi+0x30], eax
        xor eax, eax
        mov al, byte ptr [esi+0xd]
        sub eax, 128
        shl eax, 0x11
        add dword ptr [edi+0x34], eax
        xor eax, eax
        mov al, byte ptr [esi+0xe]
        sub eax, 128
        shl eax, 0x11
        add dword ptr [edi+0x38], eax
        xor eax, eax
        mov al, byte ptr [esi+0xf]
        sub eax, 128
        shl eax, 0x11
        add dword ptr [edi+60], eax
        add esi, 16
        add edi, 64
        sub ebp, 16
        jns L5
    L6:
        add ebp, 16
        je L16
    L7:
        xor eax, eax
        mov al, byte ptr [esi]
        sub eax, 128
        inc esi
        shl eax, 0x11
        add dword ptr [edi], eax
        add edi, 4
        dec ebp
        jne L7
        ret
    L8:
        test gal_45cee7, 2
        jne L12
        test ebp, ebp
        js L10
    L9:
        mov ax, word ptr [esi]
        add word ptr [edi], ax
        mov ax, word ptr [esi+2]
        add word ptr [edi+2], ax
        mov ax, word ptr [esi+4]
        add word ptr [edi+4], ax
        mov ax, word ptr [esi+6]
        add word ptr [edi+6], ax
        mov ax, word ptr [esi+8]
        add word ptr [edi+8], ax
        mov ax, word ptr [esi+10]
        add word ptr [edi+10], ax
        mov ax, word ptr [esi+0xc]
        add word ptr [edi+0xc], ax
        mov ax, word ptr [esi+0xe]
        add word ptr [edi+0xe], ax
        mov ax, word ptr [esi+16]
        add word ptr [edi+16], ax
        mov ax, word ptr [esi+0x12]
        add word ptr [edi+0x12], ax
        mov ax, word ptr [esi+0x14]
        add word ptr [edi+0x14], ax
        mov ax, word ptr [esi+0x16]
        add word ptr [edi+0x16], ax
        mov ax, word ptr [esi+0x18]
        add word ptr [edi+0x18], ax
        mov ax, word ptr [esi+0x1a]
        add word ptr [edi+0x1a], ax
        mov ax, word ptr [esi+0x1c]
        add word ptr [edi+0x1c], ax
        mov ax, word ptr [esi+0x1e]
        add word ptr [edi+0x1e], ax
        add esi, 32
        add edi, 32
        sub ebp, 16
        jns L9
    L10:
        add ebp, 16
        je L16
    L11:
        mov ax, word ptr [esi]
        add esi, 2
        add word ptr [edi], ax
        add edi, 2
        dec ebp
        jne L11
        ret
    L12:
        test ebp, ebp
        js L14
    L13:
        movsx eax, word ptr [esi]
        shl eax, 9
        add dword ptr [edi], eax
        movsx eax, word ptr [esi+2]
        shl eax, 9
        add dword ptr [edi+4], eax
        movsx eax, word ptr [esi+4]
        shl eax, 9
        add dword ptr [edi+8], eax
        movsx eax, word ptr [esi+6]
        shl eax, 9
        add dword ptr [edi+0xc], eax
        movsx eax, word ptr [esi+8]
        shl eax, 9
        add dword ptr [edi+16], eax
        movsx eax, word ptr [esi+10]
        shl eax, 9
        add dword ptr [edi+0x14], eax
        movsx eax, word ptr [esi+0xc]
        shl eax, 9
        add dword ptr [edi+0x18], eax
        movsx eax, word ptr [esi+0xe]
        shl eax, 9
        add dword ptr [edi+0x1c], eax
        movsx eax, word ptr [esi+16]
        shl eax, 9
        add dword ptr [edi+32], eax
        movsx eax, word ptr [esi+0x12]
        shl eax, 9
        add dword ptr [edi+0x24], eax
        movsx eax, word ptr [esi+0x14]
        shl eax, 9
        add dword ptr [edi+0x28], eax
        movsx eax, word ptr [esi+0x16]
        shl eax, 9
        add dword ptr [edi+0x2c], eax
        movsx eax, word ptr [esi+0x18]
        shl eax, 9
        add dword ptr [edi+0x30], eax
        movsx eax, word ptr [esi+0x1a]
        shl eax, 9
        add dword ptr [edi+0x34], eax
        movsx eax, word ptr [esi+0x1c]
        shl eax, 9
        add dword ptr [edi+0x38], eax
        movsx eax, word ptr [esi+0x1e]
        shl eax, 9
        add dword ptr [edi+60], eax
        add esi, 32
        add edi, 64
        sub ebp, 16
        jns L13
    L14:
        add ebp, 16
        je L16
    L15:
        movsx eax, word ptr [esi]
        add esi, 2
        shl eax, 9
        add dword ptr [edi], eax
        add edi, 4
        dec ebp
        jne L15
    L16:
        ret
    }
}
