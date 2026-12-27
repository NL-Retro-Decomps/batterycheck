/* GALAXY, assembler: the mixers
 *
 * The first four are never called where they are. gal_make_mixer_43da85 copies them to memory of their own and writes the address of the volume
 * tables over 0xc0dec0de: the program changes its own code, to have one register more. */
#include "gal_asm.h"

/* 0x43cb60: template: add a sample to a mono buffer. ch table of the volume, esi place, edx count << 16 and fractions, ebp step, edi out;
 * eax bit 0 16 bits, bit 1 between two samples */
ASM_FILE void gal_mono_43cb60(void)
{
    __asm {
        mov ecx, 0xc0dec0de
        add bh, bl
        rcr bh, 1
        test edx, 0xffff0000
        jle L14
        test eax, 1
        jne L10
        test eax, 2
        jne L5
        sub edx, 0x80000
        js L2
    L1:
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi], eax
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+4], eax
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+8], eax
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0xc], eax
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+16], eax
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x14], eax
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x18], eax
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x1c], eax
        add edi, 32
        sub edx, 0x80000
        jns L1
    L2:
        add edx, 0x70000
        js L4
    L3:
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi], eax
        add edi, 4
        sub edx, 0x10000
        jns L3
    L4:
        ret
    L5:
        sub edx, 0x80000
        js L7
    L6:
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi], eax
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+4], eax
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+8], eax
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0xc], eax
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+16], eax
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x14], eax
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x18], eax
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x1c], eax
        add edi, 32
        sub edx, 0x80000
        jns L6
    L7:
        add edx, 0x70000
        js L9
    L8:
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi], eax
        add edi, 4
        sub edx, 0x10000
        jns L8
    L9:
        ret
    L10:
        sub edx, 0x80000
        js L12
    L11:
        add dh, dl
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi], eax
        add dh, dl
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi+4], eax
        add dh, dl
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi+8], eax
        add dh, dl
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi+0xc], eax
        add dh, dl
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi+16], eax
        add dh, dl
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi+0x14], eax
        add dh, dl
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi+0x18], eax
        add dh, dl
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi+0x1c], eax
        add edi, 32
        sub edx, 0x80000
        jns L11
    L12:
        add edx, 0x70000
        js L14
    L13:
        add dh, dl
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi], eax
        add edi, 4
        sub edx, 0x10000
        jns L13
    L14:
        ret
    }
}

/* 0x43ce92: template: the same for stereo; bit 2 surround, the other side upside down */
ASM_FILE void gal_stereo_43ce92(void)
{
    __asm {
        test edx, 0xffff0000
        jle L24
        test eax, 1
        jne L20
        test eax, 4
        jne L10
        test eax, 2
        jne L5
        sub edx, 0x80000
        js L2
    L1:
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+4], eax
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+8], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+0xc], eax
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+16], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+0x14], eax
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x18], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+0x1c], eax
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+32], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+0x24], eax
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x28], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+0x2c], eax
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x30], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+0x34], eax
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x38], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+60], eax
        add edi, 64
        sub edx, 0x80000
        jns L1
    L2:
        add edx, 0x70000
        js L4
    L3:
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+4], eax
        add edi, 8
        sub edx, 0x10000
        jns L3
    L4:
        ret
    L5:
        sub edx, 0x80000
        js L7
    L6:
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+4], eax
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+8], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+0xc], eax
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+16], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+0x14], eax
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x18], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+0x1c], eax
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+32], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+0x24], eax
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x28], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+0x2c], eax
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x30], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+0x34], eax
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x38], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+60], eax
        add edi, 64
        sub edx, 0x80000
        jns L6
    L7:
        add edx, 0x70000
        js L9
    L8:
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+4], eax
        add edi, 8
        sub edx, 0x10000
        jns L8
    L9:
        ret
    L10:
        test eax, 2
        jne L15
        sub edx, 0x80000
        js L12
    L11:
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+4], eax
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+8], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+0xc], eax
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+16], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+0x14], eax
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x18], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+0x1c], eax
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+32], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+0x24], eax
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x28], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+0x2c], eax
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x30], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+0x34], eax
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x38], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+60], eax
        add edi, 64
        sub edx, 0x80000
        jns L11
    L12:
        add edx, 0x70000
        js L14
    L13:
        add dh, dl
        mov bl, byte ptr [esi]
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+4], eax
        add edi, 8
        sub edx, 0x10000
        jns L13
    L14:
        ret
    L15:
        sub edx, 0x80000
        js L17
    L16:
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+4], eax
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+8], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+0xc], eax
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+16], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+0x14], eax
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x18], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+0x1c], eax
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+32], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+0x24], eax
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x28], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+0x2c], eax
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x30], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+0x34], eax
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x38], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+60], eax
        add edi, 64
        sub edx, 0x80000
        jns L16
    L17:
        add edx, 0x70000
        js L19
    L18:
        xor eax, eax
        mov ah, dh
        shr ah, 4
        mov al, byte ptr [esi]
        mov bl, byte ptr [eax+eax-0x3f213f22]
        mov al, byte ptr [esi+1]
        add bl, byte ptr [eax+eax-0x3f213f22]
        add dh, dl
        adc esi, ebp
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+4], eax
        add edi, 8
        sub edx, 0x10000
        jns L18
    L19:
        ret
    L20:
        test eax, 4
        jne L25
        sub edx, 0x80000
        js L22
    L21:
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dh, dl
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+4], eax
        mov eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi], eax
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+8], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dh, dl
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+0xc], eax
        mov eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi+8], eax
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+16], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dh, dl
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+0x14], eax
        mov eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi+16], eax
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x18], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dh, dl
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+0x1c], eax
        mov eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi+0x18], eax
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+32], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dh, dl
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+0x24], eax
        mov eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi+32], eax
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x28], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dh, dl
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+0x2c], eax
        mov eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi+0x28], eax
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x30], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dh, dl
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+0x34], eax
        mov eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi+0x30], eax
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x38], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dh, dl
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+60], eax
        mov eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi+0x38], eax
        add edi, 64
        sub edx, 0x80000
        jns L21
    L22:
        add edx, 0x70000
        js L24
    L23:
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dh, dl
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ebx*4-0x3f213f22]
        add dword ptr [edi+4], eax
        mov eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi], eax
        add edi, 8
        sub edx, 0x10000
        jns L23
    L24:
        ret
    L25:
        sub edx, 0x80000
        js L27
    L26:
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dh, dl
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+4], eax
        mov eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi], eax
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+8], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dh, dl
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+0xc], eax
        mov eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi+8], eax
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+16], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dh, dl
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+0x14], eax
        mov eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi+16], eax
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x18], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dh, dl
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+0x1c], eax
        mov eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi+0x18], eax
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+32], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dh, dl
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+0x24], eax
        mov eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi+32], eax
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x28], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dh, dl
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+0x2c], eax
        mov eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi+0x28], eax
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x30], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dh, dl
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+0x34], eax
        mov eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi+0x30], eax
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi+0x38], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dh, dl
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+60], eax
        mov eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi+0x38], eax
        add edi, 64
        sub edx, 0x80000
        jns L26
    L27:
        add edx, 0x70000
        js L29
    L28:
        mov bl, byte ptr [esi+esi+1]
        mov eax, dword ptr [ecx+ebx*4]
        add dword ptr [edi], eax
        mov eax, dword ptr [ebx*4-0x3f213f22]
        add dh, dl
        mov bl, byte ptr [esi+esi]
        adc esi, ebp
        add eax, dword ptr [ebx*4-0x3f213f22]
        sub dword ptr [edi+4], eax
        mov eax, dword ptr [ecx+ebx*4+0x10400]
        add dword ptr [edi], eax
        add edi, 8
        sub edx, 0x10000
        jns L28
    L29:
        ret
    }
}

/* 0x43d7bf: template: the echo. Six places in a ring of 32768 with their volumes, then the filter */
ASM_FILE void gal_echo_43d7bf(void)
{
    __asm {
        push eax
        push ebx
        xor ebx, ebx
        cmp dword ptr [esp], 0
        je L8
    L1:
        xor eax, eax
        lea ecx, [ebp-0x3f213f22]
        and ecx, 0x7fff
        mov bl, byte ptr [edx+ecx*2+1]
        add eax, dword ptr [ebx*4-0x3f213f22]
        mov bl, byte ptr [edx+ecx*2]
        add eax, dword ptr [ebx*4-0x3f213f22]
        lea ecx, [ebp-0x3f213f22]
        and ecx, 0x7fff
        mov bl, byte ptr [edx+ecx*2+1]
        add eax, dword ptr [ebx*4-0x3f213f22]
        mov bl, byte ptr [edx+ecx*2]
        add eax, dword ptr [ebx*4-0x3f213f22]
        lea ecx, [ebp-0x3f213f22]
        and ecx, 0x7fff
        mov bl, byte ptr [edx+ecx*2+1]
        add eax, dword ptr [ebx*4-0x3f213f22]
        mov bl, byte ptr [edx+ecx*2]
        add eax, dword ptr [ebx*4-0x3f213f22]
        lea ecx, [ebp-0x3f213f22]
        and ecx, 0x7fff
        mov bl, byte ptr [edx+ecx*2+1]
        add eax, dword ptr [ebx*4-0x3f213f22]
        mov bl, byte ptr [edx+ecx*2]
        add eax, dword ptr [ebx*4-0x3f213f22]
        lea ecx, [ebp-0x3f213f22]
        and ecx, 0x7fff
        mov bl, byte ptr [edx+ecx*2+1]
        add eax, dword ptr [ebx*4-0x3f213f22]
        mov bl, byte ptr [edx+ecx*2]
        add eax, dword ptr [ebx*4-0x3f213f22]
        lea ecx, [ebp-0x3f213f22]
        and ecx, 0x7fff
        mov bl, byte ptr [edx+ecx*2+1]
        add eax, dword ptr [ebx*4-0x3f213f22]
        mov bl, byte ptr [edx+ecx*2]
        add eax, dword ptr [ebx*4-0x3f213f22]
        sar eax, 8
        cmp eax, 0x7fff
        jl L2
        mov eax, 0x7fff
    L2:
        cmp eax, 0xffff8000
        jg L3
        mov eax, 0xffff8000
    L3:
        mov bl, byte ptr [esp+6]
        mov ecx, dword ptr [ebx*4-0x3f213f22]
        mov bl, byte ptr [esp+5]
        add ecx, dword ptr [ebx*4-0x3f213f22]
        mov bl, ah
        add ecx, dword ptr [ebx*4-0x3f213f22]
        mov bl, al
        add ecx, dword ptr [ebx*4-0x3f213f22]
        mov dword ptr [esp+4], ecx
        mov eax, ecx
        test gal_45cee7, 1
        jne L4
        add eax, dword ptr [esi]
        add esi, 4
        add dword ptr [edi], eax
        add edi, 4
        jmp L5
    L4:
        add eax, dword ptr [esi]
        add ecx, dword ptr [esi+4]
        add dword ptr [edi], eax
        add esi, 8
        add dword ptr [edi+4], ecx
        add edi, 8
        add eax, ecx
        sub eax, dword ptr [esp+4]
    L5:
        sar eax, 8
        cmp eax, 0x7fff
        jl L6
        mov eax, 0x7fff
    L6:
        cmp eax, 0xffff8000
        jg L7
        mov eax, 0xffff8000
    L7:
        mov bl, ah
        mov ecx, dword ptr [ebx*4-0x3f213f22]
        mov bl, al
        add ecx, dword ptr [ebx*4-0x3f213f22]
        sar ecx, 8
        mov word ptr [edx+ebp*2], cx
        inc ebp
        and ebp, 0x7fff
        dec dword ptr [esp]
        jne L1
    L8:
        pop ebx
        pop eax
        ret
    }
}

/* 0x43d950: template: the mixed 32-bit samples to 8 or 16 bits, clipped */
ASM_FILE void gal_out_43d950(void)
{
    __asm {
        test al, 2
        jne L5
        sub ebp, 8
        js L2
        mov cx, word ptr [esi+10]
    L1:
        mov bx, word ptr [esi+0xe]
        mov al, byte ptr [ecx+edx]
        mov cx, word ptr [esi+2]
        mov ah, byte ptr [ebx+edx]
        shl eax, 16
        mov bx, word ptr [esi+6]
        mov al, byte ptr [ecx+edx]
        mov cx, word ptr [esi+0x1a]
        mov ah, byte ptr [ebx+edx]
        mov dword ptr [edi], eax
        mov bx, word ptr [esi+0x1e]
        mov al, byte ptr [ecx+edx]
        mov cx, word ptr [esi+0x12]
        mov ah, byte ptr [ebx+edx]
        shl eax, 16
        mov bx, word ptr [esi+0x16]
        mov al, byte ptr [ecx+edx]
        mov cx, word ptr [esi+0x2a]
        mov ah, byte ptr [ebx+edx]
        add esi, 32
        mov dword ptr [edi+4], eax
        add edi, 8
        sub ebp, 8
        jns L1
    L2:
        add ebp, 7
        js L4
    L3:
        mov bx, word ptr [esi+2]
        add esi, 4
        mov al, byte ptr [ebx+edx]
        mov byte ptr [edi], al
        inc edi
        sub ebp, 1
        jns L3
    L4:
        ret
    L5:
        sub ebp, 8
        js L7
        mov cx, word ptr [esi+2]
    L6:
        mov eax, dword ptr [esi]
        mov bx, word ptr [esi+6]
        sar eax, 9
        mov ah, byte ptr [ecx+edx]
        mov word ptr [edi], ax
        mov cx, word ptr [esi+10]
        mov eax, dword ptr [esi+4]
        sar eax, 9
        mov ah, byte ptr [ebx+edx]
        mov word ptr [edi+2], ax
        mov bx, word ptr [esi+0xe]
        mov eax, dword ptr [esi+8]
        sar eax, 9
        mov ah, byte ptr [ecx+edx]
        mov word ptr [edi+4], ax
        mov cx, word ptr [esi+0x12]
        mov eax, dword ptr [esi+0xc]
        sar eax, 9
        mov ah, byte ptr [ebx+edx]
        mov word ptr [edi+6], ax
        mov bx, word ptr [esi+0x16]
        mov eax, dword ptr [esi+16]
        sar eax, 9
        mov ah, byte ptr [ecx+edx]
        mov word ptr [edi+8], ax
        mov cx, word ptr [esi+0x1a]
        mov eax, dword ptr [esi+0x14]
        sar eax, 9
        mov ah, byte ptr [ebx+edx]
        mov word ptr [edi+10], ax
        mov bx, word ptr [esi+0x1e]
        mov eax, dword ptr [esi+0x18]
        sar eax, 9
        mov ah, byte ptr [ecx+edx]
        mov word ptr [edi+0xc], ax
        mov cx, word ptr [esi+0x22]
        mov eax, dword ptr [esi+0x1c]
        add esi, 32
        sar eax, 9
        mov ah, byte ptr [ebx+edx]
        mov word ptr [edi+0xe], ax
        add edi, 16
        sub ebp, 8
        jns L6
    L7:
        add ebp, 7
        js L9
    L8:
        mov eax, dword ptr [esi]
        sar eax, 9
        mov bx, word ptr [esi+2]
        mov ah, byte ptr [ebx+edx]
        add esi, 4
        mov word ptr [edi], ax
        add edi, 2
        sub ebp, 1
        jns L8
    L9:
        ret
    }
}

/* 0x43da85: copy the template for these flags to `code` and fill in where the tables are; returns where the converter is */
ASM_FILE char *gal_make_mixer_43da85(int flags, char *tables, char *code)
{
    __asm {
        enter 0, 0
        push ebx
        push ecx
        push edx
        push esi
        push edi
        test byte ptr flags, 1
        jne L1
        cld
        mov eax, tables
        mov ebx, code
        mov ecx, 0x332
        mov esi, offset gal_mono_43cb60
        mov edi, ebx
        rep movsb
        mov dword ptr [ebx+1], eax
        add eax, 0x10400
        add eax, 0x12400
        mov dword ptr [ebx+0xd4], eax
        mov dword ptr [ebx+0xf7], eax
        mov dword ptr [ebx+0x11b], eax
        mov dword ptr [ebx+0x13f], eax
        mov dword ptr [ebx+0x163], eax
        mov dword ptr [ebx+0x187], eax
        mov dword ptr [ebx+0x1ab], eax
        mov dword ptr [ebx+0x1cf], eax
        mov dword ptr [ebx+0x20a], eax
        inc eax
        mov dword ptr [ebx+0xde], eax
        mov dword ptr [ebx+0x101], eax
        mov dword ptr [ebx+0x125], eax
        mov dword ptr [ebx+0x149], eax
        mov dword ptr [ebx+0x16d], eax
        mov dword ptr [ebx+0x191], eax
        mov dword ptr [ebx+0x1b5], eax
        mov dword ptr [ebx+0x1d9], eax
        mov dword ptr [ebx+0x214], eax
        mov eax, edi
        mov ecx, 0x135
        mov esi, offset gal_out_43d950
        rep movsb
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave
        ret
    L1:
        cld
        mov eax, tables
        mov ebx, code
        mov ecx, 0x92d
        mov esi, offset gal_stereo_43ce92
        mov edi, ebx
        rep movsb
        mov dword ptr [ebx+0x47], eax
        mov dword ptr [ebx+0x5d], eax
        mov dword ptr [ebx+0x73], eax
        mov dword ptr [ebx+0x89], eax
        mov dword ptr [ebx+0x9f], eax
        mov dword ptr [ebx+0xb5], eax
        mov dword ptr [ebx+0xcb], eax
        mov dword ptr [ebx+0xe1], eax
        mov dword ptr [ebx+0x10d], eax
        mov dword ptr [ebx+0x152], eax
        mov dword ptr [ebx+0x180], eax
        mov dword ptr [ebx+0x1ae], eax
        mov dword ptr [ebx+0x1dc], eax
        mov dword ptr [ebx+0x20a], eax
        mov dword ptr [ebx+0x238], eax
        mov dword ptr [ebx+0x266], eax
        mov dword ptr [ebx+0x294], eax
        mov dword ptr [ebx+0x2d8], eax
        mov dword ptr [ebx+0x310], eax
        mov dword ptr [ebx+0x326], eax
        mov dword ptr [ebx+0x33c], eax
        mov dword ptr [ebx+0x352], eax
        mov dword ptr [ebx+0x368], eax
        mov dword ptr [ebx+0x37e], eax
        mov dword ptr [ebx+0x394], eax
        mov dword ptr [ebx+0x3aa], eax
        mov dword ptr [ebx+0x3d6], eax
        mov dword ptr [ebx+0x41b], eax
        mov dword ptr [ebx+0x449], eax
        mov dword ptr [ebx+0x477], eax
        mov dword ptr [ebx+0x4a5], eax
        mov dword ptr [ebx+0x4d3], eax
        mov dword ptr [ebx+0x501], eax
        mov dword ptr [ebx+0x52f], eax
        mov dword ptr [ebx+0x55d], eax
        mov dword ptr [ebx+0x5a1], eax
        mov dword ptr [ebx+0x5d7], eax
        mov dword ptr [ebx+0x602], eax
        mov dword ptr [ebx+0x62e], eax
        mov dword ptr [ebx+0x65a], eax
        mov dword ptr [ebx+0x686], eax
        mov dword ptr [ebx+0x6b2], eax
        mov dword ptr [ebx+0x6de], eax
        mov dword ptr [ebx+0x70a], eax
        mov dword ptr [ebx+0x74c], eax
        mov dword ptr [ebx+0x78e], eax
        mov dword ptr [ebx+0x7b9], eax
        mov dword ptr [ebx+0x7e5], eax
        mov dword ptr [ebx+0x811], eax
        mov dword ptr [ebx+0x83d], eax
        mov dword ptr [ebx+0x869], eax
        mov dword ptr [ebx+0x895], eax
        mov dword ptr [ebx+0x8c1], eax
        mov dword ptr [ebx+0x903], eax
        add eax, 0x10400
        mov dword ptr [ebx+0x5e5], eax
        mov dword ptr [ebx+0x610], eax
        mov dword ptr [ebx+0x63c], eax
        mov dword ptr [ebx+0x668], eax
        mov dword ptr [ebx+0x694], eax
        mov dword ptr [ebx+0x6c0], eax
        mov dword ptr [ebx+0x6ec], eax
        mov dword ptr [ebx+0x718], eax
        mov dword ptr [ebx+0x75a], eax
        mov dword ptr [ebx+0x79c], eax
        mov dword ptr [ebx+0x7c7], eax
        mov dword ptr [ebx+0x7f3], eax
        mov dword ptr [ebx+0x81f], eax
        mov dword ptr [ebx+0x84b], eax
        mov dword ptr [ebx+0x877], eax
        mov dword ptr [ebx+0x8a3], eax
        mov dword ptr [ebx+0x8cf], eax
        mov dword ptr [ebx+0x911], eax
        add eax, 0x12400
        mov dword ptr [ebx+0x138], eax
        mov dword ptr [ebx+0x165], eax
        mov dword ptr [ebx+0x193], eax
        mov dword ptr [ebx+0x1c1], eax
        mov dword ptr [ebx+0x1ef], eax
        mov dword ptr [ebx+0x21d], eax
        mov dword ptr [ebx+0x24b], eax
        mov dword ptr [ebx+0x279], eax
        mov dword ptr [ebx+0x2be], eax
        mov dword ptr [ebx+0x401], eax
        mov dword ptr [ebx+0x42e], eax
        mov dword ptr [ebx+0x45c], eax
        mov dword ptr [ebx+0x48a], eax
        mov dword ptr [ebx+0x4b8], eax
        mov dword ptr [ebx+0x4e6], eax
        mov dword ptr [ebx+0x514], eax
        mov dword ptr [ebx+0x542], eax
        mov dword ptr [ebx+0x587], eax
        inc eax
        mov dword ptr [ebx+0x142], eax
        mov dword ptr [ebx+0x16f], eax
        mov dword ptr [ebx+0x19d], eax
        mov dword ptr [ebx+0x1cb], eax
        mov dword ptr [ebx+0x1f9], eax
        mov dword ptr [ebx+0x227], eax
        mov dword ptr [ebx+0x255], eax
        mov dword ptr [ebx+0x283], eax
        mov dword ptr [ebx+0x2c8], eax
        mov dword ptr [ebx+0x40b], eax
        mov dword ptr [ebx+0x438], eax
        mov dword ptr [ebx+0x466], eax
        mov dword ptr [ebx+0x494], eax
        mov dword ptr [ebx+0x4c2], eax
        mov dword ptr [ebx+0x4f0], eax
        mov dword ptr [ebx+0x51e], eax
        mov dword ptr [ebx+0x54c], eax
        mov dword ptr [ebx+0x591], eax
        mov eax, edi
        mov ecx, 0x135
        mov esi, offset gal_out_43d950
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

/* 0x43ddf0: copy the echo to `code` and fill in its six places and volumes. No caller */
ASM_FILE void gal_make_echo_43ddf0(int flags, char *tables, char *code, int *settings)
{
    __asm {
        enter 0, 0
        push ebx
        push ecx
        push edx
        push esi
        push edi
        cld
        mov eax, tables
        mov ebx, code
        mov ecx, 0x191
        mov esi, offset gal_echo_43d7bf
        mov edi, ebx
        rep movsb
        mov esi, settings
        mov ecx, dword ptr [esi]
        mov dword ptr [ebx+0x12], ecx
        mov ecx, dword ptr [esi+8]
        mov dword ptr [ebx+0x33], ecx
        mov ecx, dword ptr [esi+16]
        mov dword ptr [ebx+0x54], ecx
        mov ecx, dword ptr [esi+0x18]
        mov dword ptr [ebx+0x75], ecx
        mov ecx, dword ptr [esi+32]
        mov dword ptr [ebx+0x96], ecx
        mov ecx, dword ptr [esi+0x28]
        mov dword ptr [ebx+0xb7], ecx
        mov ecx, dword ptr [esi+4]
        shl ecx, 10
        mov dword ptr [ebx+0x23], ecx
        add dword ptr [ebx+0x23], eax
        add ecx, 0x10400
        mov dword ptr [ebx+0x2d], ecx
        add dword ptr [ebx+0x2d], eax
        mov ecx, dword ptr [esi+0xc]
        shl ecx, 10
        mov dword ptr [ebx+0x44], ecx
        add dword ptr [ebx+0x44], eax
        add ecx, 0x10400
        mov dword ptr [ebx+0x4e], ecx
        add dword ptr [ebx+0x4e], eax
        mov ecx, dword ptr [esi+0x14]
        shl ecx, 10
        mov dword ptr [ebx+0x65], ecx
        add dword ptr [ebx+0x65], eax
        add ecx, 0x10400
        mov dword ptr [ebx+0x6f], ecx
        add dword ptr [ebx+0x6f], eax
        mov ecx, dword ptr [esi+0x1c]
        shl ecx, 10
        mov dword ptr [ebx+0x86], ecx
        add dword ptr [ebx+0x86], eax
        add ecx, 0x10400
        mov dword ptr [ebx+0x90], ecx
        add dword ptr [ebx+0x90], eax
        mov ecx, dword ptr [esi+0x24]
        shl ecx, 10
        mov dword ptr [ebx+0xa7], ecx
        add dword ptr [ebx+0xa7], eax
        add ecx, 0x10400
        mov dword ptr [ebx+0xb1], ecx
        add dword ptr [ebx+0xb1], eax
        mov ecx, dword ptr [esi+0x2c]
        shl ecx, 10
        mov dword ptr [ebx+0xc8], ecx
        add dword ptr [ebx+0xc8], eax
        add ecx, 0x10400
        mov dword ptr [ebx+0xd2], ecx
        add dword ptr [ebx+0xd2], eax
        mov ecx, dword ptr [esi+0x30]
        shl ecx, 10
        mov dword ptr [ebx+0xf8], ecx
        add dword ptr [ebx+0xf8], eax
        add ecx, 0x10400
        mov dword ptr [ebx+0x103], ecx
        add dword ptr [ebx+0x103], eax
        mov ecx, dword ptr [esi+0x34]
        shl ecx, 10
        mov dword ptr [ebx+0x10c], ecx
        add dword ptr [ebx+0x10c], eax
        add ecx, 0x10400
        mov dword ptr [ebx+0x115], ecx
        add dword ptr [ebx+0x115], eax
        mov ecx, dword ptr [esi+0x38]
        shl ecx, 10
        mov dword ptr [ebx+0x16a], ecx
        add dword ptr [ebx+0x16a], eax
        add ecx, 0x10400
        mov dword ptr [ebx+0x173], ecx
        add dword ptr [ebx+0x173], eax
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        leave
        ret
    }
}
