/* GALAXY, assembler: the floating point unit, the clock, and copying */
#include "gal_asm.h"

/* 0x438f73: which floating point unit: 0 none, 1, 2 a 287, 3 a 387 */
ASM_FILE int fpu_id(void)
{
    __asm {
        pushad
        fninit
        mov ss:gal_cpu_44f2d8, 0x5a5a
        fnstsw ss:gal_cpu_44f2d8
        mov ax, ss:gal_cpu_44f2d8
        test al, al
        mov ss:gal_fpu_44f2db, 0
        jne L1
        fnstcw ss:gal_cpu_44f2d8
        mov ax, ss:gal_cpu_44f2d8
        and ax, 0x103f
        cmp ax, 0x3f
        jne L1
        mov ss:gal_fpu_44f2db, 1
        cmp ss:gal_cpu_44f2da, 3
        jne L1
        fld1
        fldz
        fdivp st(1), st
        fld st(0)
        fchs
        fcompp
        wait
        fnstsw ss:gal_cpu_44f2d8
        mov ax, ss:gal_cpu_44f2d8
        mov ss:gal_fpu_44f2db, 2
        sahf
        je L1
        mov ss:gal_fpu_44f2db, 3
    L1:
        popad
        ret
    }
}

/* 0x43903f: the mean time, in clocks of the processor. No caller */
ASM_FILE int gal_clock_mean_43903f(unsigned int *clock)
{
    __asm {
        push ebp
        mov ebp, esp
        push edx
        push edi
        mov edi, clock
        xor eax, eax
        cmp dword ptr [edi+16], 0
        je L1
        cmp ss:gal_cpu_44f2da, 5
        jb L1
        mov eax, dword ptr [edi+8]
        mov edx, dword ptr [edi+0xc]
        div dword ptr [edi+16]
    L1:
        pop edi
        pop edx
        mov esp, ebp
        pop ebp
        ret
    }
}

/* 0x439068: copy with fild and fistp, 8 bytes at a time */
ASM_FILE void memcpy_fpu(void *dst, void *src, int n)
{
    __asm {
        push ebp
        mov ebp, esp
        pushad
        mov esi, src
        mov ecx, n
        mov edi, dst
        mov ebx, ecx
        mov edx, esi
        test ecx, ecx
        je L9
        cmp ebx, 8
        jb L1
        and edx, 7
        je L3
        mov ebx, 8
        sub ebx, edx
    L1:
        sub ecx, ebx
        cmp ebx, 4
        jb L2
        movsd
        sub ebx, 4
        je L3
    L2:
        movsb
        dec ebx
        jg L2
    L3:
        sub ecx, 32
        js L5
    L4:
        add esi, 32
        add edi, 32
        fild qword ptr [esi-32]
        fild qword ptr [esi-0x18]
        fxch st(1)
        fistp qword ptr [edi-32]
        fistp qword ptr [edi-0x18]
        fild qword ptr [esi-16]
        fild qword ptr [esi-8]
        fxch st(1)
        fistp qword ptr [edi-16]
        fistp qword ptr [edi-8]
        sub ecx, 32
        jns L4
    L5:
        add ecx, 32
        je L9
        sub ecx, 8
        js L7
    L6:
        add esi, 8
        add edi, 8
        fild qword ptr [esi-8]
        fistp qword ptr [edi-8]
        sub ecx, 8
        jns L6
    L7:
        add ecx, 8
        je L9
        dec ecx
        js L9
    L8:
        mov al, byte ptr [esi]
        mov byte ptr [edi], al
        inc esi
        inc edi
        dec ecx
        jns L8
    L9:
        popad
        mov esp, ebp
        pop ebp
        ret
    }
}

/* 0x4390fc: copy 16 bytes at a time. No caller */
ASM_FILE void gal_memcpy_4390fc(void *dst, void *src, int n)
{
    __asm {
        push ebp
        mov ebp, esp
        pushad
        mov esi, src
        mov ecx, n
        mov edi, dst
        test esi, 3
        je L2
        cmp ecx, 0xc
        jbe L2
    L1:
        movsb
        dec ecx
        test esi, 3
        jne L1
    L2:
        sub ecx, 16
        js L3
        mov eax, dword ptr [esi]
        mov ebx, dword ptr [esi+4]
        mov dword ptr [edi], eax
        mov dword ptr [edi+4], ebx
        mov eax, dword ptr [esi+8]
        mov ebx, dword ptr [esi+0xc]
        add esi, 16
        mov dword ptr [edi+8], eax
        mov dword ptr [edi+0xc], ebx
        add edi, 16
        test ecx, ecx
        jne L2
        jmp L4
    L3:
        add ecx, 16
        rep movsb
    L4:
        popad
        mov esp, ebp
        pop ebp
        ret
    }
}
