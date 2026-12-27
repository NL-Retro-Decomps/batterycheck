/* GALAXY, assembler: the effects of the music, those of a MOD file */
#include "gal_asm.h"

/* 0x43683e: effect 0: the note, and the two of the parameter above it, by turns */
ASM_FILE void gal_fx_0_arpeggio_43683e(void)
{
    __asm {
        mov al, gal_45ce07
        sub al, gal_45ce0b
        je L1
        mov al, gal_45ce07
        sub al, gal_45ce0b
        xor ah, ah
        mov dl, 3
        div dl
        mov cl, ah
        shl cl, 2
        mov ch, CH.param
        rol cx, cl
        and ecx, 0xf
        mov ax, CH.period2
        mul word ptr gal_notes_down_44e85c[ecx*2]
        shrd ax, dx, 0xf
        mov CH.period, ax
        call gal_set_rate_436232
    L1:
        ret
    }
}

/* 0x43688e: effect 1: slide up */
ASM_FILE void gal_fx_1_up_43688e(void)
{
    __asm {
        mov al, gal_45ce07
        sub al, gal_45ce0b
        je L2
        mov dx, CH.period
        sub dx, gal_45cea8
        movzx ax, CH.param
        shl ax, 4
        cmp ax, dx
        jb L1
        mov ax, dx
    L1:
        sub CH.period, ax
        mov ax, CH.period
        mov CH.period2, ax
        call gal_set_rate_436232
    L2:
        ret
    }
}

/* 0x4368d8: effect 2: slide down */
ASM_FILE void gal_fx_2_down_4368d8(void)
{
    __asm {
        mov al, gal_45ce07
        sub al, gal_45ce0b
        je L2
        mov dx, gal_45ceaa
        sub dx, CH.period
        movzx ax, CH.param
        shl ax, 4
        cmp ax, dx
        jb L1
        mov ax, dx
    L1:
        add CH.period, ax
        mov ax, CH.period
        mov CH.period2, ax
        call gal_set_rate_436232
    L2:
        ret
    }
}

/* 0x436922: effects 3 (slide to a note), 4 (vibrato), 5 (3 with a volume slide) and 6 (4 with a volume slide). Four entries, one block
 * here: 5 and 6 jump into 3 and 4 */
ASM_FILE void gal_fx_3_to_6_436922(void)
{
    __asm {
        mov al, CH.param
        test al, al
        je L1
        mov CH.slide_param, al
    L1:
        mov al, gal_45ce07
        sub al, gal_45ce0b
        je L5
        mov ax, CH.slide_to
        cmp CH.period, ax
        jb L3
        mov dx, CH.period
        sub dx, CH.slide_to
        movzx ax, CH.slide_param
        shl ax, 4
        cmp ax, dx
        jb L2
        mov ax, dx
        mov CH.fx, 0
        mov CH.param, 0
    L2:
        sub CH.period, ax
        mov ax, CH.period
        mov CH.period2, ax
        call gal_set_rate_436232
        ret
    L3:
        mov dx, CH.slide_to
        sub dx, CH.period
        movzx ax, CH.slide_param
        shl ax, 4
        cmp ax, dx
        jb L4
        mov ax, dx
        mov CH.fx, 0
        mov CH.param, 0
    L4:
        add CH.period, ax
        mov ax, CH.period
        mov CH.period2, ax
        call gal_set_rate_436232
    L5:
        ret
        ; effect 4 starts here
        mov al, CH.param
        and al, 0xf
        je L6
        and CH.vib_param, 0xf0
        or CH.vib_param, al
    L6:
        mov al, CH.param
        and al, 0xf0
        je L7
        and CH.vib_param, 0xf
        or CH.vib_param, al
    L7:
        mov al, gal_45ce07
        sub al, gal_45ce0b
        je L8
        mov al, CH.vib_param
        shr al, 4
        add CH.vib_pos, al
        and CH.vib_pos, 0x3f
        movzx edx, CH.vib_pos
        movzx esi, CH.vib_wave
        mov esi, dword ptr gal_waves_44e84c[esi*4]
        mov ax, word ptr [esi+edx*2]
        mov dl, CH.vib_param
        and dx, 0xf
        imul dx
        shrd ax, dx, 3
        add ax, CH.period2
        mov CH.period, ax
        call gal_set_rate_436232
    L8:
        ret
        ; effect 5 starts here
        call gal_fx_a_volume_slide_436b99
        jmp L1
        ; effect 6 starts here
        call gal_fx_a_volume_slide_436b99
        jmp L7
    }
}

/* 0x436a8a: effect 7: tremolo */
ASM_FILE void gal_fx_7_tremolo_436a8a(void)
{
    __asm {
        mov al, CH.param
        and al, 0xf
        je L1
        and CH.trem_param, 0xf0
        or CH.trem_param, al
    L1:
        mov al, CH.param
        and al, 0xf0
        je L2
        and CH.trem_param, 0xf
        or CH.trem_param, al
    L2:
        mov al, gal_45ce07
        sub al, gal_45ce0b
        je L4
        mov al, CH.trem_param
        shr al, 4
        add CH.trem_pos, al
        and CH.trem_pos, 0x3f
        movzx edx, CH.trem_pos
        movzx esi, CH.trem_wave
        mov esi, dword ptr gal_waves_44e84c[esi*4]
        mov ax, word ptr [esi+edx*2]
        mov dl, CH.trem_param
        and dx, 0xf
        imul dx
        shrd ax, dx, 6
        add al, CH.volume2
        cmp al, 64
        jbe L3
        not al
        and al, 128
        shr al, 1
    L3:
        mov CH.volume, al
    L4:
        ret
    }
}

/* 0x436b1d: effect 8: pan; 0xa4 is surround */
ASM_FILE void gal_fx_8_pan_436b1d(void)
{
    __asm {
        mov al, CH.param
        and eax, 255
        cmp al, 128
        jbe L1
        sub al, 4
        cmp al, 128
        jb L1
        cmp al, 0xc0
        jbe L2
        mov eax, 0x140
    L1:
        shr eax, 1
        adc eax, 0
    L2:
        mov CH.pan, al
        ret
    }
}

/* 0x436b47: effect 9: start at parameter * 256 in the sample */
ASM_FILE void gal_fx_9_offset_436b47(void)
{
    __asm {
        mov ah, CH.param
        test ah, ah
        je L1
        mov CH.offset_param, ah
    L1:
        xor eax, eax
        mov ah, CH.offset_param
        add eax, CH.start
        cmp eax, CH.end
        jb L2
        mov eax, CH.end
        dec eax
    L2:
        mov CH.pos, eax
        mov CH.pos_frac, 0
        mov CH.started, 1
        xor al, al
        mov CH.fx, al
        mov CH.param, al
        ret
    }
}

/* 0x436b99: effect A: slide the volume */
ASM_FILE void gal_fx_a_volume_slide_436b99(void)
{
    __asm {
        mov al, gal_45ce07
        sub al, gal_45ce0b
        je L3
        mov al, CH.param
        cmp al, 0xf
        jbe L1
        shr al, 4
        neg al
    L1:
        sub CH.volume, al
        cmp CH.volume, 64
        jbe L2
        and al, 128
        shr al, 1
        mov CH.volume, al
    L2:
        mov al, CH.volume
        mov CH.volume2, al
    L3:
        ret
    }
}

/* 0x436bdb: effect B: go to an order; back only when the music may loop */
ASM_FILE void gal_fx_b_jump_436bdb(void)
{
    __asm {
        mov al, CH.param
        cmp al, gal_last_45ce4d
        ja L2
        cmp gal_45ce9d, 1
        je L1
        cmp al, gal_45ce08
        jbe L2
    L1:
        dec al
        mov gal_45ce05, 0
        mov gal_45ce08, al
    L2:
        xor al, al
        mov CH.fx, al
        mov CH.param, al
        ret
    }
}

/* 0x436c17: effect C: set the volume */
ASM_FILE void gal_fx_c_volume_436c17(void)
{
    __asm {
        mov al, CH.param
        cmp al, 64
        jbe L1
        mov al, 64
    L1:
        mov CH.volume, al
        mov CH.volume2, al
        xor al, al
        mov CH.fx, al
        mov CH.param, al
        ret
    }
}

/* 0x436c3e: effect D: next pattern, from this row (decimal) */
ASM_FILE void gal_fx_d_break_436c3e(void)
{
    __asm {
        mov al, CH.param
        mov dl, al
        and dl, 0xf
        shr al, 4
        mov ah, 10
        mul ah
        add al, dl
        inc al
        mov gal_45ce05, 0
        mov gal_45ce0c, al
        xor al, al
        mov CH.fx, al
        mov CH.param, al
        ret
    }
}

/* 0x436c6f: effect E: the high half of the parameter chooses one of the next 16 */
ASM_FILE void gal_fx_e_436c6f(void)
{
    __asm {
        movzx esi, CH.param
        shr esi, 4
        jmp dword ptr gal_fx_e_44e80c[esi*4]
    }
}

/* 0x436c80: effect F: to 32 the ticks in a row (0 stops), above it the tempo */
ASM_FILE void gal_fx_f_speed_436c80(void)
{
    __asm {
        mov al, CH.param
        cmp al, 32
        ja L2
        test al, al
        jne L1
        mov gal_45ce9c, 0
        jmp L3
    L1:
        mov gal_45ce07, al
        mov gal_45ce0b, al
        jmp L3
    L2:
        mov gal_45ce06, al
        movzx ebp, al
        mov eax, gal_rate_45cea0
        lea eax, [eax+eax*4]
        shld edx, eax, 16
        shl ebp, 1
        div bp
        mov gal_45cea6, ax
    L3:
        xor al, al
        mov CH.fx, al
        mov CH.param, al
        ret
    }
}

/* 0x436cd1: E0 (the filter of the Amiga): nothing */
ASM_FILE void gal_fx_e0_436cd1(void)
{
    __asm {
        ret
    }
}

/* 0x436cd2: E1: up once */
ASM_FILE void gal_fx_e1_up_436cd2(void)
{
    __asm {
        mov al, gal_45ce07
        sub al, gal_45ce0b
        jne L2
        mov dx, CH.period
        sub dx, gal_45cea8
        mov al, CH.param
        xor ah, ah
        shl al, 4
        cmp ax, dx
        jb L1
        mov ax, dx
    L1:
        sub CH.period, ax
        mov ax, CH.period
        mov CH.period2, ax
        call gal_set_rate_436232
    L2:
        ret
    }
}

/* 0x436d1b: E2: down once */
ASM_FILE void gal_fx_e2_down_436d1b(void)
{
    __asm {
        mov al, gal_45ce07
        sub al, gal_45ce0b
        jne L2
        mov dx, gal_45ceaa
        sub dx, CH.period
        mov al, CH.param
        xor ah, ah
        shl al, 4
        cmp ax, dx
        jb L1
        mov ax, dx
    L1:
        add CH.period, ax
        mov ax, CH.period
        mov CH.period2, ax
        call gal_set_rate_436232
    L2:
        ret
    }
}

/* 0x436d64: E3 (slide in half notes): takes the parameter and does nothing with it */
ASM_FILE void gal_fx_e3_glissando_436d64(void)
{
    __asm {
        mov al, CH.param
        and al, 1
        xor al, al
        mov CH.fx, al
        mov CH.param, al
        ret
    }
}

/* 0x436d7b: E4: the wave of the vibrato, and whether a new note starts it again */
ASM_FILE void gal_fx_e4_vibrato_wave_436d7b(void)
{
    __asm {
        mov al, CH.param
        mov ah, al
        and ax, 0x403
        mov CH.vib_wave, al
        shr ah, 2
        neg ah
        mov CH.vib_keep, ah
        xor al, al
        mov CH.fx, al
        mov CH.param, al
        ret
    }
}

/* 0x436da7: E5: tune the sample */
ASM_FILE void gal_fx_e5_tune_436da7(void)
{
    __asm {
        movzx esi, CH.param
        and esi, 0xf
        mov eax, 0x20ab
        mul word ptr gal_tunes_44e87c[esi*2]
        shrd ax, dx, 0xf
        mov CH.rate, eax
        xor al, al
        mov CH.fx, al
        mov CH.param, al
        ret
    }
}

/* 0x436dd8: E6: 0 marks a row, another number plays from there again so many times */
ASM_FILE void gal_fx_e6_loop_436dd8(void)
{
    __asm {
        mov al, CH.param
        and al, 0xf
        je L3
        dec CH.loop_count
        je L2
        jns L1
        mov CH.loop_count, al
    L1:
        mov al, CH.loop_row
        inc al
        mov gal_45ce0c, al
        mov al, gal_45ce05
        add gal_45ce08, al
        mov gal_45ce05, 0
    L2:
        xor al, al
        mov CH.fx, al
        mov CH.param, al
        ret
    L3:
        mov al, gal_45ce04
        mov CH.loop_row, al
        ret
    }
}

/* 0x436e2c: E7: E4 for the tremolo */
ASM_FILE void gal_fx_e7_tremolo_wave_436e2c(void)
{
    __asm {
        mov al, CH.param
        mov ah, al
        and ax, 0x403
        mov CH.trem_wave, al
        shr ah, 2
        neg ah
        mov CH.trem_keep, ah
        xor al, al
        mov CH.fx, al
        mov CH.param, al
        ret
    }
}

/* 0x436e58: E8: pan in 16 steps */
ASM_FILE void gal_fx_e8_pan_436e58(void)
{
    __asm {
        mov al, CH.param
        and al, 0xf
        shl al, 2
        add al, 2
        mov CH.pan, al
        ret
    }
}

/* 0x436e6c: E9: start the note again each so many ticks */
ASM_FILE void gal_fx_e9_again_436e6c(void)
{
    __asm {
        mov dl, CH.param
        and dl, 0xf
        je L1
        mov al, gal_45ce07
        sub al, gal_45ce0b
        xor ah, ah
        div dl
        test ah, ah
        jne L1
        mov eax, CH.start
        mov CH.pos, eax
        mov CH.pos_frac, 0
        mov CH.started, 1
    L1:
        ret
    }
}

/* 0x436ea7: EA: louder once */
ASM_FILE void gal_fx_ea_louder_436ea7(void)
{
    __asm {
        mov al, gal_45ce07
        sub al, gal_45ce0b
        jne L2
        mov al, CH.param
        and al, 0xf
        add CH.volume, al
        cmp CH.volume, 64
        jbe L1
        mov CH.volume, 64
    L1:
        mov al, CH.volume
        mov CH.volume2, al
    L2:
        ret
    }
}

/* 0x436edf: EB: softer once */
ASM_FILE void gal_fx_eb_softer_436edf(void)
{
    __asm {
        mov al, gal_45ce07
        sub al, gal_45ce0b
        jne L2
        mov al, CH.param
        and al, 0xf
        sub CH.volume, al
        cmp CH.volume, 64
        jbe L1
        mov CH.volume, 0
    L1:
        mov al, CH.volume
        mov CH.volume2, al
    L2:
        ret
    }
}

/* 0x436f17: EC: silent after so many ticks */
ASM_FILE void gal_fx_ec_cut_436f17(void)
{
    __asm {
        mov al, CH.param
        and al, 0xf
        mov ah, gal_45ce07
        sub ah, gal_45ce0b
        cmp al, ah
        jae L1
        mov CH.volume, 0
        mov CH.volume2, 0
    L1:
        ret
    }
}

/* 0x43701e: EE: this row so many times longer */
ASM_FILE void gal_fx_ee_wait_43701e(void)
{
    __asm {
        mov al, CH.param
        and al, 0xf
        mov gal_45ce09, al
        xor al, al
        mov CH.fx, al
        mov CH.param, al
        ret
    }
}

/* 0x43703a: EF: nothing */
ASM_FILE void gal_fx_ef_43703a(void)
{
    __asm {
        ret
    }
}
