/* GALAXY, assembler: the mixers for MMX
 *
 * Templates like those of gal_mix.c. */
#include "gal_asm.h"

/* 0x43df70: template: gal_stereo_43ce92 with MMX, always between two samples */
ASM_FILE void gal_mmx_mixer_43df70(void)
{
    __asm {
        test eax, 4
        je L1
        neg bh
    L1:
        movd mm1, ebx
        xor ebx, ebx
        mov bh, dh
        not bh
        shl ebx, 16
        mov bh, dh
        shr ebx, 1
        movd mm2, ebx
        mov bh, dh
        add bh, dl
        not bh
        shl ebx, 16
        mov bh, dh
        add bh, dl
        shr ebx, 1
        movd mm3, ebx
        punpckldq mm2, mm3
        pxor mm3, mm3
        punpcklbw mm3, mm1
        punpckldq mm3, mm3
        paddsw mm3, mm3
        xor ebx, ebx
        mov bh, dl
        shr bx, 1
        neg bx
        shl ebx, 16
        mov bh, dl
        shr bx, 1
        movd mm4, ebx
        punpckldq mm4, mm4
        mov ebx, 0x7fff7fff
        movd mm5, ebx
        punpckldq mm5, mm5
        test eax, 2
        jne L2
        mov ebx, 0x7fff0000
        movd mm2, ebx
        punpckldq mm2, mm2
        pxor mm4, mm4
    L2:
        test edx, 0xffff0000
        jle L12
        test eax, 1
        jne L7
        mov ah, byte ptr [esi]
        lea ebx, [esi+1]
        shl eax, 16
        add dh, dl
        adc esi, ebp
        mov ah, byte ptr [ebx]
        movd mm0, eax
        pand mm2, mm5
        test edi, 7
        je L4
        mov ah, byte ptr [esi]
        pmaddwd mm0, mm2
        shl eax, 16
        add edi, 4
        mov ah, byte ptr [esi+1]
        add dh, dl
        adc esi, ebp
        psrad mm0, 0xf
        movd mm1, dword ptr [edi-4]
        packssdw mm0, mm0
        punpckhwd mm0, mm0
        paddw mm2, mm4
        pmulhw mm0, mm3
        pand mm2, mm5
        paddsw mm1, mm0
        sub edx, 0x10000
        movd mm0, eax
        movd dword ptr [edi-4], mm1
        sub edx, 0x80000
        js L5
    L3:
        mov ah, byte ptr [esi]
        lea ebx, [esi+1]
        shl eax, 16
        add dh, dl
        adc esi, ebp
        mov ah, byte ptr [ebx]
        movd mm1, eax
        pand mm2, mm5
        mov ah, byte ptr [esi]
        punpckldq mm0, mm1
        shl eax, 16
        pmaddwd mm0, mm2
        mov ah, byte ptr [esi+1]
        add dh, dl
        adc esi, ebp
        paddw mm2, mm4
        movd mm6, eax
        psrad mm0, 0xf
        mov ah, byte ptr [esi]
        packssdw mm0, mm0
        shl eax, 16
        punpckhwd mm0, mm0
        mov ah, byte ptr [esi+1]
        add dh, dl
        adc esi, ebp
        pmulhw mm0, mm3
        movd mm1, eax
        paddw mm2, mm4
        mov ah, byte ptr [esi]
        pand mm2, mm5
        shl eax, 16
        punpckldq mm6, mm1
        paddsw mm0, qword ptr [edi]
        pmaddwd mm6, mm2
        mov ah, byte ptr [esi+1]
        add dh, dl
        movq qword ptr [edi], mm0
        paddw mm2, mm4
        adc esi, ebp
        psrad mm6, 0xf
        movd mm0, eax
        packssdw mm6, mm6
        mov ah, byte ptr [esi]
        punpckhwd mm6, mm6
        shl eax, 16
        pmulhw mm6, mm3
        mov ah, byte ptr [esi+1]
        add dh, dl
        adc esi, ebp
        paddw mm2, mm4
        movd mm1, eax
        pand mm2, mm5
        paddsw mm6, qword ptr [edi+8]
        punpckldq mm0, mm1
        mov ah, byte ptr [esi]
        pmaddwd mm0, mm2
        movq qword ptr [edi+8], mm6
        paddw mm2, mm4
        shl eax, 16
        add dh, dl
        mov ah, byte ptr [esi+1]
        psrad mm0, 0xf
        adc esi, ebp
        packssdw mm0, mm0
        movd mm6, eax
        punpckhwd mm0, mm0
        mov ah, byte ptr [esi]
        pmulhw mm0, mm3
        shl eax, 16
        add dh, dl
        mov ah, byte ptr [esi+1]
        paddw mm2, mm4
        movd mm1, eax
        pand mm2, mm5
        paddsw mm0, qword ptr [edi+16]
        punpckldq mm6, mm1
        adc esi, ebp
        pmaddwd mm6, mm2
        movq qword ptr [edi+16], mm0
        paddw mm2, mm4
        mov ah, byte ptr [esi]
        paddw mm2, mm4
        shl eax, 16
        psrad mm6, 0xf
        mov ah, byte ptr [esi+1]
        packssdw mm6, mm6
        add dh, dl
        punpckhwd mm6, mm6
        adc esi, ebp
        pmulhw mm6, mm3
        paddsw mm6, qword ptr [edi+0x18]
        pand mm2, mm5
        movd mm0, eax
        movq qword ptr [edi+0x18], mm6
        add edi, 32
    L4:
        sub edx, 0x80000
        jns L3
    L5:
        add edx, 0x70000
        js L12
    L6:
        mov ah, byte ptr [esi]
        pmaddwd mm0, mm2
        shl eax, 16
        add edi, 4
        mov ah, byte ptr [esi+1]
        add dh, dl
        adc esi, ebp
        psrad mm0, 0xf
        movd mm1, dword ptr [edi-4]
        packssdw mm0, mm0
        punpckhwd mm0, mm0
        paddw mm2, mm4
        pmulhw mm0, mm3
        pand mm2, mm5
        paddsw mm1, mm0
        movd mm0, eax
        movd dword ptr [edi-4], mm1
        sub edx, 0x10000
        jns L6
        emms
        ret
    L7:
        mov ax, word ptr [esi+esi]
        lea ebx, [esi+1]
        shl eax, 16
        add dh, dl
        adc esi, ebp
        mov ax, word ptr [ebx+ebx]
        movd mm0, eax
        pand mm2, mm5
        test edi, 7
        je L9
        mov ax, word ptr [esi+esi]
        pmaddwd mm0, mm2
        shl eax, 16
        add edi, 4
        mov ax, word ptr [esi+esi+2]
        add dh, dl
        adc esi, ebp
        psrad mm0, 0xf
        movd mm1, dword ptr [edi-4]
        packssdw mm0, mm0
        punpckhwd mm0, mm0
        paddw mm2, mm4
        pmulhw mm0, mm3
        pand mm2, mm5
        paddsw mm1, mm0
        sub edx, 0x10000
        movd mm0, eax
        movd dword ptr [edi-4], mm1
        sub edx, 0x80000
        js L10
    L8:
        mov ax, word ptr [esi+esi]
        lea ebx, [esi+1]
        shl eax, 16
        add dh, dl
        adc esi, ebp
        mov ax, word ptr [ebx+ebx]
        movd mm1, eax
        pand mm2, mm5
        mov ax, word ptr [esi+esi]
        punpckldq mm0, mm1
        shl eax, 16
        pmaddwd mm0, mm2
        mov ax, word ptr [esi+esi+2]
        add dh, dl
        adc esi, ebp
        paddw mm2, mm4
        movd mm6, eax
        psrad mm0, 0xf
        mov ax, word ptr [esi+esi]
        packssdw mm0, mm0
        shl eax, 16
        punpckhwd mm0, mm0
        mov ax, word ptr [esi+esi+2]
        add dh, dl
        adc esi, ebp
        pmulhw mm0, mm3
        movd mm1, eax
        paddw mm2, mm4
        mov ax, word ptr [esi+esi]
        pand mm2, mm5
        shl eax, 16
        punpckldq mm6, mm1
        paddsw mm0, qword ptr [edi]
        pmaddwd mm6, mm2
        mov ax, word ptr [esi+esi+2]
        add dh, dl
        movq qword ptr [edi], mm0
        paddw mm2, mm4
        adc esi, ebp
        psrad mm6, 0xf
        movd mm0, eax
        packssdw mm6, mm6
        mov ax, word ptr [esi+esi]
        punpckhwd mm6, mm6
        shl eax, 16
        pmulhw mm6, mm3
        mov ax, word ptr [esi+esi+2]
        add dh, dl
        adc esi, ebp
        paddw mm2, mm4
        movd mm1, eax
        pand mm2, mm5
        paddsw mm6, qword ptr [edi+8]
        punpckldq mm0, mm1
        mov ax, word ptr [esi+esi]
        pmaddwd mm0, mm2
        movq qword ptr [edi+8], mm6
        paddw mm2, mm4
        shl eax, 16
        add dh, dl
        mov ax, word ptr [esi+esi+2]
        psrad mm0, 0xf
        adc esi, ebp
        packssdw mm0, mm0
        movd mm6, eax
        punpckhwd mm0, mm0
        mov ax, word ptr [esi+esi]
        pmulhw mm0, mm3
        shl eax, 16
        add dh, dl
        mov ax, word ptr [esi+esi+2]
        paddw mm2, mm4
        movd mm1, eax
        pand mm2, mm5
        paddsw mm0, qword ptr [edi+16]
        punpckldq mm6, mm1
        adc esi, ebp
        pmaddwd mm6, mm2
        movq qword ptr [edi+16], mm0
        paddw mm2, mm4
        mov ax, word ptr [esi+esi]
        paddw mm2, mm4
        shl eax, 16
        psrad mm6, 0xf
        mov ax, word ptr [esi+esi+2]
        packssdw mm6, mm6
        add dh, dl
        punpckhwd mm6, mm6
        adc esi, ebp
        pmulhw mm6, mm3
        paddsw mm6, qword ptr [edi+0x18]
        pand mm2, mm5
        movd mm0, eax
        movq qword ptr [edi+0x18], mm6
        add edi, 32
    L9:
        sub edx, 0x80000
        jns L8
    L10:
        add edx, 0x70000
        js L12
    L11:
        mov ax, word ptr [esi+esi]
        pmaddwd mm0, mm2
        shl eax, 16
        add edi, 4
        mov ax, word ptr [esi+esi+2]
        add dh, dl
        adc esi, ebp
        psrad mm0, 0xf
        movd mm1, dword ptr [edi-4]
        packssdw mm0, mm0
        punpckhwd mm0, mm0
        paddw mm2, mm4
        pmulhw mm0, mm3
        pand mm2, mm5
        paddsw mm1, mm0
        movd mm0, eax
        movd dword ptr [edi-4], mm1
        sub edx, 0x10000
        jns L11
    L12:
        emms
        ret
    }
}

/* 0x43e3b6: template: the echo with MMX */
ASM_FILE void gal_mmx_echo_43e3b6(void)
{
    __asm {
        push eax
        push ebx
        xor ebx, ebx
        cmp dword ptr [esp], 0
        je L2
        xor eax, eax
        mov al, 0
        shl eax, 16
        mov al, 0
        movd mm3, eax
        xor eax, eax
        mov al, 0
        shl eax, 16
        mov al, 0
        movd mm0, eax
        punpckldq mm3, mm0
        xor eax, eax
        mov al, 0
        shl eax, 16
        mov al, 0
        movd mm4, eax
        xor eax, eax
        mov al, 0
        shl eax, 16
        mov al, 0
        movd mm5, eax
        xor eax, eax
        mov al, 0
        movd mm6, eax
    L1:
        lea ecx, [ebp-0x3f213f22]
        and ecx, 0x7fff
        mov ax, word ptr [edx+ecx*2]
        shl eax, 16
        lea ecx, [ebp-0x3f213f22]
        and ecx, 0x7fff
        mov ax, word ptr [edx+ecx*2]
        movd mm1, eax
        lea ecx, [ebp-0x3f213f22]
        and ecx, 0x7fff
        mov ax, word ptr [edx+ecx*2]
        shl eax, 16
        lea ecx, [ebp-0x3f213f22]
        and ecx, 0x7fff
        mov ax, word ptr [edx+ecx*2]
        movd mm2, eax
        punpckldq mm1, mm2
        lea ecx, [ebp-0x3f213f22]
        and ecx, 0x7fff
        mov ax, word ptr [edx+ecx*2]
        shl eax, 16
        lea ecx, [ebp-0x3f213f22]
        and ecx, 0x7fff
        mov ax, word ptr [edx+ecx*2]
        movd mm2, eax
        pmaddwd mm1, mm3
        pmaddwd mm2, mm4
        paddd mm2, mm1
        psrlq mm1, 32
        paddd mm2, mm1
        psrad mm2, 6
        packssdw mm2, mm2
        movd eax, mm2
        shl eax, 16
        mov ax, word ptr [esp+4]
        movd mm2, eax
        pmaddwd mm2, mm5
        psrad mm2, 6
        punpcklwd mm2, mm2
        movd dword ptr [esp+4], mm2
        movd mm1, dword ptr [esi]
        paddsw mm1, mm2
        movd mm7, dword ptr [edi]
        paddsw mm7, mm1
        movd dword ptr [edi], mm7
        movd mm1, dword ptr [esi]
        paddsw mm2, mm1
        psrld mm1, 16
        paddsw mm2, mm1
        pmaddwd mm2, mm6
        psrad mm2, 6
        movd eax, mm2
        mov word ptr [edx+ebp*2], ax
        inc ebp
        and ebp, 0x7fff
        add esi, 4
        add edi, 4
        dec dword ptr [esp]
        jne L1
    L2:
        pop ebx
        pop eax
        emms
        ret
    }
}

/* 0x43e4ec: template: the converter with MMX */
ASM_FILE void gal_mmx_out_43e4ec(void)
{
    __asm {
        mov ebx, 0x7fff7fff
        movd mm4, ebx
        punpckldq mm4, mm4
        xor ebx, ebx
        test byte ptr gal_card_45b2d0[1], 128
        je L1
        mov ebx, 0x80808080
    L1:
        movd mm5, ebx
        punpckldq mm5, mm5
        test al, 2
        jne L6
        jmp L15
        sub ebp, 8
        js L3
    L2:
        movq mm0, qword ptr [esi]
        movq mm1, qword ptr [esi+8]
        pmaddwd mm0, mm4
        movq mm2, qword ptr [esi+16]
        pmaddwd mm1, mm4
        movq mm3, qword ptr [esi+0x18]
        pmaddwd mm2, mm4
        psrad mm0, 16
        pmaddwd mm3, mm4
        psrad mm1, 16
        add esi, 32
        packssdw mm0, mm1
        psrad mm2, 16
        movq qword ptr [edi], mm0
        psrad mm3, 16
        packssdw mm2, mm3
        movq qword ptr [edi+8], mm2
        add edi, 16
        sub ebp, 8
        jns L2
    L3:
        add ebp, 7
        js L5
    L4:
        mov eax, dword ptr [esi]
        add esi, 4
        movd mm0, eax
        pmaddwd mm0, mm4
        psrad mm0, 16
        movd eax, mm0
        mov word ptr [edi], ax
        add edi, 2
        sub ebp, 1
        jns L4
    L5:
        emms
        ret
    L6:
        sub ebp, 8
        js L8
    L7:
        movq mm0, qword ptr [esi]
        movq mm1, qword ptr [esi+8]
        movq qword ptr [edi], mm0
        movq qword ptr [edi+8], mm1
        add esi, 16
        add edi, 16
        sub ebp, 8
        jns L7
    L8:
        add ebp, 7
        js L10
    L9:
        mov ax, word ptr [esi]
        add esi, 2
        mov word ptr [edi], ax
        add edi, 2
        sub ebp, 1
        jns L9
    L10:
        emms
        ret
        test al, 1
        jne L15
        sub ebp, 8
        js L12
    L11:
        movq mm0, qword ptr [esi]
        movq mm1, qword ptr [esi+8]
        pmaddwd mm0, mm4
        movq mm2, qword ptr [esi+16]
        pmaddwd mm1, mm4
        movq mm3, qword ptr [esi+0x18]
        pmaddwd mm2, mm4
        psrad mm0, 0x18
        pmaddwd mm3, mm4
        psrad mm1, 0x18
        add esi, 32
        packssdw mm0, mm1
        psrad mm2, 0x18
        psrad mm3, 0x18
        packssdw mm2, mm3
        packsswb mm0, mm2
        pxor mm0, mm5
        movq qword ptr [edi], mm0
        add edi, 8
        sub ebp, 8
        jns L11
    L12:
        add ebp, 7
        js L14
    L13:
        mov eax, dword ptr [esi]
        add esi, 4
        movd mm0, eax
        pmaddwd mm0, mm4
        psrad mm0, 0x18
        movd eax, mm0
        xor al, 128
        mov byte ptr [edi], al
        add edi, 1
        sub ebp, 1
        jns L13
    L14:
        emms
        ret
    L15:
        sub ebp, 8
        js L17
    L16:
        movq mm0, qword ptr [esi]
        movq mm1, qword ptr [esi+8]
        psraw mm0, 8
        psraw mm1, 8
        packsswb mm0, mm1
        add esi, 16
        pxor mm0, mm5
        movq qword ptr [edi], mm0
        add edi, 8
        sub ebp, 8
        jns L16
    L17:
        add ebp, 7
        js L19
    L18:
        movd eax, mm5
        mov al, byte ptr [esi+1]
        add esi, 2
        xor al, ah
        mov byte ptr [edi], al
        add edi, 1
        sub ebp, 1
        jns L18
    L19:
        emms
        ret
    }
}

/* 0x43e673: copy the mixer and the converter to `code`; returns where the converter is */
ASM_FILE char *gal_make_mmx_mixer_43e673(int flags, char *tables, char *code)
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push ecx
        push edx
        push esi
        push edi
        cld
        mov eax, tables
        mov ebx, code
        mov ecx, 0x446
        mov esi, offset gal_mmx_mixer_43df70
        mov edi, ebx
        rep movsb
        mov eax, edi
        mov ecx, 0x187
        mov esi, offset gal_mmx_out_43e4ec
        rep movsb
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave
        ret
    }
}

/* 0x43e6a5: copy the echo to `code` and fill in its settings. No caller */
ASM_FILE void gal_make_mmx_echo_43e6a5(int flags, char *tables, char *code, int *settings)
{
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push ecx
        push edx
        push esi
        push edi
        cld
        mov eax, tables
        mov ebx, code
        mov ecx, 0x136
        mov esi, offset gal_mmx_echo_43e3b6
        mov edi, ebx
        rep movsb
        sub ebx, offset gal_mmx_echo_43e3b6
        mov esi, settings
        mov ecx, dword ptr [esi]
        mov dword ptr gal_mmx_echo_43e3b6[ebx+0x5d], ecx
        mov ecx, dword ptr [esi+8]
        mov dword ptr gal_mmx_echo_43e3b6[ebx+0x4a], ecx
        mov ecx, dword ptr [esi+16]
        mov dword ptr gal_mmx_echo_43e3b6[ebx+0x83], ecx
        mov ecx, dword ptr [esi+0x18]
        mov dword ptr gal_mmx_echo_43e3b6[ebx+0x70], ecx
        mov ecx, dword ptr [esi+32]
        mov dword ptr gal_mmx_echo_43e3b6[ebx+0xac], ecx
        mov ecx, dword ptr [esi+0x28]
        mov dword ptr gal_mmx_echo_43e3b6[ebx+0x99], ecx
        mov ecx, dword ptr [esi+4]
        mov byte ptr gal_mmx_echo_43e3b6[ebx+0x16], cl
        mov ecx, dword ptr [esi+0xc]
        mov byte ptr gal_mmx_echo_43e3b6[ebx+0x11], cl
        mov ecx, dword ptr [esi+0x14]
        mov byte ptr gal_mmx_echo_43e3b6[ebx+0x22], cl
        mov ecx, dword ptr [esi+0x1c]
        mov byte ptr gal_mmx_echo_43e3b6[ebx+0x1d], cl
        mov ecx, dword ptr [esi+0x24]
        mov byte ptr gal_mmx_echo_43e3b6[ebx+0x31], cl
        mov ecx, dword ptr [esi+0x2c]
        mov byte ptr gal_mmx_echo_43e3b6[ebx+0x2c], cl
        mov ecx, dword ptr [esi+0x30]
        mov byte ptr gal_mmx_echo_43e3b6[ebx+0x3d], cl
        mov ecx, dword ptr [esi+0x34]
        mov byte ptr gal_mmx_echo_43e3b6[ebx+0x38], cl
        mov ecx, dword ptr [esi+0x38]
        mov byte ptr gal_mmx_echo_43e3b6[ebx+0x44], cl
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave
        ret
    }
}
