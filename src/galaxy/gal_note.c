/* GALAXY, assembler: the player: notes, rows, envelopes, and the tick */
#include "gal_asm.h"

/* 0x4361d0: al a note, ebx the channel (offset in gal_channels): its period in ax; in ebx also the rate of the sample goes in */
ASM_FILE void gal_period_4361d0(void)
{
    __asm {
        push ebx
        push ecx
        push edx
        test gal_45ce9e, 1
        jne L1
        movsx eax, al
        neg eax
        shl eax, 8
        add eax, 0x7800
        jmp L3
    L1:
        movzx edi, al
        xor ecx, ecx
        mov cl, CH.inst
        movzx eax, word ptr gal_rates_44f01e[edi*2]
        mov ebx, dword ptr gal_insts_45c6fc[ecx*4]
        test ebx, ebx
        je L3
        mov cl, byte ptr [ebx+edi+0x27]
        shl ecx, 6
        lea ebx, [ebx+ecx+0xe9]
        mov ecx, 0x20ab
        mul ecx
        cmp dword ptr [ebx+0x34], 0
        jne L2
        mov dword ptr [ebx+0x34], 0x20ab
    L2:
        div dword ptr [ebx+0x34]
    L3:
        pop edx
        pop ecx
        pop ebx
        ret
    }
}

/* 0x436232: ax a period, ebx the channel: how far one sample of the output goes in the sample (step, step_frac) */
ASM_FILE void gal_set_rate_436232(void)
{
    __asm {
        push eax
        push ecx
        push edx
        and eax, 0xffff
        je L3
        test gal_45ce9e, 1
        jne L1
        xor edx, edx
        mov ecx, 0xc00
        div ecx
        mov ecx, 0x14
        sub ecx, eax
        push edx
        xor edx, edx
        mov eax, CH.rate
        shld edx, eax, cl
        shl eax, cl
        pop ecx
        shr ecx, 2
        adc ecx, 0
        mov cx, word ptr gal_periods_44ea1e[ecx*2]
        div ecx
        jmp L2
    L1:
        xor edx, edx
        mov ecx, eax
        mov eax, 0x369de40
        div ecx
    L2:
        xor edx, edx
        div gal_rate_45cea0
        mov CH.step, al
        xor eax, eax
        div word ptr gal_rate_45cea0
        mov CH.step_frac, ax
    L3:
        pop edx
        pop ecx
        pop eax
        ret
    }
}

/* 0x4362a3: a tick of GALAXY's own kind of music (gal_45ce9e bit 1 clear): the events of this moment */
ASM_FILE void gal_event_4362a3(void)
{
    __asm {
        mov ax, gal_45ce00
        mov esi, gal_45cdfc
        test byte ptr [esi], 128
        je L2
        cmp word ptr [esi+1], 0
        jne L1
        mov gal_45ce0a, 0
        jmp L18
    L1:
        cmp word ptr [esi+1], ax
        jne L18
    L2:
        mov bl, byte ptr [esi]
        inc esi
        mov dl, bl
        and ebx, 0x3f
        add bl, gal_sfx_45ce58
        shl ebx, 4
        lea ebx, [ebx+ebx*4]
        test dl, 128
        je L3
        add esi, 2
    L3:
        test dl, 64
        je L11
        cmp byte ptr [esi], 0
        jne L4
        mov al, byte ptr [esi+1]
        mov CH.inst, al
        add esi, 2
        jmp L16
    L4:
        cmp byte ptr [esi], 1
        jne L5
        mov al, byte ptr [esi+1]
        mov CH.pan, al
        add esi, 2
        jmp L16
    L5:
        cmp byte ptr [esi], 2
        jne L6
        mov al, byte ptr [esi+1]
        mov CH.volume, al
        add esi, 2
        jmp L16
    L6:
        cmp byte ptr [esi], 3
        jne L7
        mov al, byte ptr [esi+1]
        add esi, 2
        jmp L16
    L7:
        cmp byte ptr [esi], 4
        jne L8
        mov ax, word ptr [esi+1]
        add ax, CH.period2
        call gal_set_rate_436232
        add esi, 3
        jmp L16
    L8:
        cmp byte ptr [esi], 5
        jne L9
        mov al, byte ptr [esi+1]
        mov gal_45ce07, al
        jmp L10
    L9:
        cmp byte ptr [esi], 6
        jne L16
        mov al, byte ptr [esi+1]
        mov gal_45ce06, al
    L10:
        xor edx, edx
        imul eax, gal_rate_45cea0, 60
        movzx ebx, gal_45ce06
        movzx ebp, gal_45ce07
        imul ebp, ebx
        div ebp
        mov gal_45cea6, ax
        add esi, 2
        jmp L16
    L11:
        mov al, byte ptr [esi]
        mov CH.note, 0x7f
        test al, 128
        jne L15
        sub al, 0xc
        and eax, 0x7f
        mov CH.playing, 0
        mov CH.note, al
        xor ecx, ecx
        mov cl, CH.inst
        mov edi, dword ptr gal_insts_45c6fc[ecx*4]
        test edi, edi
        je L15
        mov al, byte ptr [edi+eax+0x27]
        mov CH.inst_sample, al
        shl eax, 6
        lea ecx, [edi+eax+0xe9]
        mov ebp, dword ptr [ecx+0x38]
        test byte ptr [ecx+0x26], 4
        je L12
        shr ebp, 1
    L12:
        test ebp, ebp
        je L14
        mov CH.start, ebp
        mov eax, dword ptr [ecx+0x28]
        add eax, ebp
        mov CH.end, eax
        mov eax, dword ptr [ecx+0x2c]
        add eax, ebp
        mov CH.loop_start, eax
        mov CH.pos, ebp
        mov CH.pos_frac, 0
        mov eax, dword ptr [ecx+0x34]
        mov CH.rate, eax
        mov al, byte ptr [ecx+0x26]
        mov CH.flags, al
        test al, 32
        je L13
        mov al, byte ptr [ecx+0x24]
        mov CH.pan, al
    L13:
        mov CH.playing, 255
        mov CH.started, 1
        mov al, CH.vib_keep
        and CH.vib_pos, al
        mov al, CH.trem_keep
        and CH.trem_pos, al
        mov CH.vol_env_time, 0
        mov CH.vol_env_point, 0
        mov CH.vol_env, 0x4000
        mov CH.pan_env_time, 0
        mov CH.pan_env_point, 0
        mov CH.pan_env, 0x2000
        mov CH.fade, 0x4000
        mov al, byte ptr [ecx+0x25]
        mov CH.volume, al
        mov CH.volume2, al
        mov al, CH.note
        call gal_period_4361d0
        mov CH.period, ax
        mov CH.period2, ax
        call gal_set_rate_436232
    L14:
        mov al, byte ptr [esi+1]
        mov CH.volume, al
        mov CH.volume2, al
    L15:
        add esi, 2
    L16:
        test byte ptr [esi], 128
        je L2
        cmp word ptr [esi+1], 0
        jne L17
        mov gal_45ce0a, 0
    L17:
        xor eax, eax
    L18:
        mov gal_45cdfc, esi
        mov gal_45ce00, ax
        inc gal_45ce00
        ret
    }
}

/* 0x436527: the next row of the pattern: effects, instruments, notes and volumes to the channels */
ASM_FILE void gal_row_436527(void)
{
    __asm {
        xor ebx, ebx
        mov bl, gal_sfx_45ce58
        shl ebx, 4
        lea ebx, [ebx+ebx*4]
        movzx ecx, gal_loaded_45ce57
    L1:
        mov CH.fx, 0
        mov CH.param, 0
        mov ax, CH.period2
        mov CH.period, ax
        call gal_set_rate_436232
        add ebx, 80
        loop L1
        xor eax, eax
        movzx ecx, gal_45ce0c
        mov esi, gal_45cdfc
        add gal_45ce04, cl
        test esi, esi
        je L12
        dec cl
        je L4
    L2:
        lodsb
        test al, al
        je L3
        shr al, 5
        mov dl, al
        and al, 3
        add esi, eax
        mov al, dl
        and al, 4
        shr al, 1
        add esi, eax
        jmp L2
    L3:
        loop L2
    L4:
        lodsb
        test al, al
        je L12
        mov dl, al
        and eax, 0x1f
        add al, gal_sfx_45ce58
        shl eax, 4
        lea ebx, [eax+eax*4]
        test dl, 128
        je L5
        lodsw
        mov CH.fx, ah
        mov CH.param, al
    L5:
        test dl, 64
        je L11
        lodsb
        dec al
        js L6
        mov CH.inst, al
        mov CH.vol_env_time, 0
        mov CH.vol_env_point, 0
        mov CH.vol_env, 0x4000
        mov CH.pan_env_time, 0
        mov CH.pan_env_point, 0
        mov CH.pan_env, 0x2000
        mov CH.fade, 0x4000
    L6:
        lodsb
        dec al
        js L10
        mov CH.note, al
        cmp al, 0x7f
        je L10
        call gal_period_4361d0
        mov dh, CH.fx
        cmp dh, 3
        je L9
        cmp dh, 5
        je L9
        mov CH.period, ax
        mov CH.period2, ax
        mov ah, dh
        mov al, CH.param
        and ax, 0xff0
        cmp ax, 0xed0
        je L10
        xor eax, eax
        movzx edi, CH.note
        mov al, CH.inst
        mov ebp, dword ptr gal_insts_45c6fc[eax*4]
        test ebp, ebp
        je L10
        mov al, byte ptr ds:[ebp+edi+0x27]
        cmp al, byte ptr ds:[ebp+0x26]
        jae L10
        mov CH.inst_sample, al
        shl eax, 6
        lea edi, [ebp+eax+0xe9]
        mov ebp, [edi]Sample.data
        mov CH.playing, 0
        test [edi]Sample.flags, 4
        je L7
        shr ebp, 1
    L7:
        test ebp, ebp
        je L10
        mov CH.start, ebp
        mov eax, [edi]Sample.length
        add eax, ebp
        mov CH.end, eax
        mov eax, [edi]Sample.loop_start
        add eax, ebp
        mov CH.loop_start, eax
        mov CH.pos, ebp
        mov CH.pos_frac, 0
        mov eax, [edi]Sample.rate
        mov CH.rate, eax
        mov al, [edi]Sample.flags
        mov CH.flags, al
        test al, 32
        je L8
        mov al, [edi]Sample.pan
        mov CH.pan, al
    L8:
        mov CH.playing, 255
        mov CH.started, 1
        mov al, CH.vib_keep
        and CH.vib_pos, al
        mov al, CH.trem_keep
        and CH.trem_pos, al
        mov CH.vol_env_time, 0
        mov CH.vol_env_point, 0
        mov CH.vol_env, 0x4000
        mov CH.pan_env_time, 0
        mov CH.pan_env_point, 0
        mov CH.pan_env, 0x2000
        mov CH.fade, 0x4000
        mov ax, CH.period
        call gal_set_rate_436232
        mov ax, CH.slide_to
    L9:
        mov CH.slide_to, ax
    L10:
        cmp byte ptr [esi-2], 0
        je L11
        movzx edi, CH.note
        xor eax, eax
        mov al, CH.inst
        mov ebp, dword ptr gal_insts_45c6fc[eax*4]
        test ebp, ebp
        je L11
        mov al, byte ptr ds:[ebp+edi+0x27]
        shl eax, 6
        lea edi, [ebp+eax+0xe9]
        mov al, [edi]Sample.volume
        mov CH.volume, al
        mov CH.volume2, al
    L11:
        test dl, 32
        je L4
        lodsb
        mov CH.volume, al
        mov CH.volume2, al
        jmp L4
    L12:
        mov gal_45ce0c, 1
        mov gal_45cdfc, esi
        ret
    }
}

/* 0x4367f4: the effect of each channel, every tick */
ASM_FILE void gal_effects_4367f4(void)
{
    __asm {
        mov ebx, 0xffffffb0
        mov cl, gal_sfx_45ce58
        and ecx, 255
        je L2
        cmp gal_45ce9c, 1
        jne L1
        add cl, gal_loaded_45ce57
        je L2
    L1:
        add ebx, 80
        mov al, CH.fx
        mov ah, CH.param
        or ah, al
        loope L1
        je L2
        push ecx
        and eax, 0xf
        call dword ptr gal_fx_44e7cc[eax*4]
        pop ecx
        test ecx, ecx
        jne L1
    L2:
        ret
    }
}

/* 0x43703b: the envelopes of volume and pan, and the fade of a note that was let go */
ASM_FILE void gal_envelopes_43703b(void)
{
    __asm {
        xor ebx, ebx
        mov cl, gal_loaded_45ce57
        add cl, gal_sfx_45ce58
        je L14
    L1:
        xor eax, eax
        mov al, CH.inst
        cmp al, 128
        jae L13
        mov esi, dword ptr gal_insts_45c6fc[eax*4]
        test esi, esi
        je L13
        test [esi]Instrument.env_flags, 1
        je L6
        xor eax, eax
        mov al, CH.vol_env_point
        lea edx, [eax+eax*2]
        mov ax, word ptr [esi+edx+0xab]
        cmp CH.vol_env_time, ax
        jb L5
        test [esi]Instrument.env_flags, 4
        je L2
        mov al, [esi]Instrument.env_loop_end
        and al, 0xf
        cmp CH.vol_env_point, al
        jne L2
        mov al, [esi]Instrument.env_loop_start
        and eax, 0xf
        mov CH.vol_env_point, al
        lea edx, [eax+eax*2]
        mov ax, word ptr [esi+edx+0xab]
        mov CH.vol_env_time, ax
    L2:
        test [esi]Instrument.env_flags, 2
        je L3
        cmp CH.note, 0x7f
        je L3
        mov al, [esi]Instrument.env_sustain
        and al, 0xf
        cmp CH.vol_env_point, al
        je L6
    L3:
        mov ah, [esi]Instrument.env_last
        and eax, 0xf00
        cmp CH.vol_env_point, ah
        jae L6
        mov ah, byte ptr [esi+edx+0xad]
        mov CH.vol_env, ax
        mov ah, byte ptr [esi+edx+0xb0]
        sub ah, byte ptr [esi+edx+0xad]
        mov bp, word ptr [esi+edx+0xae]
        sub bp, word ptr [esi+edx+0xab]
        je L4
        cwd
        idiv bp
    L4:
        mov CH.vol_env_step, ax
        inc CH.vol_env_point
    L5:
        mov ax, CH.vol_env_step
        shl ax, 4
        add CH.vol_env, ax
        add CH.vol_env_time, 16
    L6:
        test [esi]Instrument.env_flags, 16
        je L11
        xor eax, eax
        mov al, CH.pan_env_point
        lea edx, [eax+eax*2]
        mov ax, word ptr [esi+edx+0xc9]
        cmp CH.pan_env_time, ax
        jb L10
        test [esi]Instrument.env_flags, 64
        je L7
        mov al, [esi]Instrument.env_loop_end
        shr al, 4
        cmp CH.pan_env_point, al
        jne L7
        mov al, [esi]Instrument.env_loop_start
        shr al, 4
        and eax, 0xf
        mov CH.pan_env_point, al
        lea edx, [eax+eax*2]
        mov ax, word ptr [esi+edx+0xc9]
        mov CH.pan_env_time, ax
    L7:
        test [esi]Instrument.env_flags, 32
        je L8
        cmp CH.note, 0x7f
        je L8
        mov al, [esi]Instrument.env_sustain
        shr al, 4
        cmp CH.pan_env_point, al
        je L11
    L8:
        mov ah, [esi]Instrument.env_last
        shr ah, 4
        and eax, 0xf00
        cmp CH.pan_env_point, ah
        jae L11
        mov ah, byte ptr [esi+edx+0xcb]
        mov CH.pan_env, ax
        mov ah, byte ptr [esi+edx+0xce]
        sub ah, byte ptr [esi+edx+0xcb]
        mov bp, word ptr [esi+edx+0xcc]
        sub bp, word ptr [esi+edx+0xc9]
        je L9
        cwd
        idiv bp
    L9:
        mov CH.pan_env_step, ax
        inc CH.pan_env_point
    L10:
        mov ax, CH.pan_env_step
        shl ax, 4
        add CH.pan_env, ax
        add CH.pan_env_time, 16
    L11:
        cmp CH.note, 0x7f
        jne L13
        test [esi]Instrument.env_flags, 1
        jne L12
        mov CH.vol_env, 0
    L12:
        mov ax, [esi]Instrument.fade
        shl ax, 4
        sub CH.fade, ax
        jns L13
        mov CH.fade, 0
    L13:
        add ebx, 80
        dec cl
        jne L1
    L14:
        ret
    }
}

/* 0x4372a6: one step of the slides of the two main volumes; half of them to each channel */
ASM_FILE void gal_volumes_4372a6(void)
{
    __asm {
        mov al, gal_45ce51
        sub al, gal_volume_45ce4f
        jb L1
        cmp al, gal_45ce50
        jb L2
        mov al, gal_45ce50
        jmp L2
    L1:
        cmp al, gal_45ce50
        jg L2
        mov al, gal_45ce50
    L2:
        add gal_volume_45ce4f, al
        mov gal_45ce50, al
        mov al, gal_45ce54
        sub al, gal_volume_45ce52
        jb L3
        cmp al, gal_45ce53
        jb L4
        mov al, gal_45ce53
        jmp L4
    L3:
        cmp al, gal_45ce53
        jg L4
        mov al, gal_45ce53
    L4:
        add gal_volume_45ce52, al
        mov gal_45ce53, al
        mov al, gal_volume_45ce4f
        shr al, 1
        mov ah, gal_volume_45ce52
        shr ah, 1
        xor ebx, ebx
        mov ecx, 64
    L5:
        mov CH.main_volume, al
        cmp CH.since, 0
        je L6
        mov CH.main_volume, ah
    L6:
        add ebx, 80
        loop L5
        ret
    }
}

/* 0x43733f: samples that are not whole in memory: ask the callback for the half that was just played */
ASM_FILE void gal_stream_43733f(void)
{
    __asm {
        xor ebx, ebx
        mov cl, gal_sfx_45ce58
        and ecx, 255
        je L11
    L1:
        push ebx
        push ecx
        cmp CH.since, -1
        jne L9
        cmp CH.muted, 255
        jne L9
        cmp CH.playing, 255
        jne L9
        mov esi, CH.pos
        mov edi, CH.loop_start
        mov ecx, CH.end
        sub ecx, edi
        sub esi, edi
        shr ecx, 1
        cmp esi, ecx
        jae L2
        add edi, ecx
    L2:
        cmp CH.start, edi
        je L9
        mov CH.start, edi
        lea eax, CH
        mov ebp, edi
        test CH.flags, 64
        je L3
        shl ecx, 1
        mov edi, CH.end
        add edi, ecx
    L3:
        test CH.flags, 4
        je L4
        shl ecx, 1
        shl edi, 1
        shl ebp, 1
    L4:
        pushad
        push ecx
        push edi
        push eax
        call gal_callback_45cef4
        add esp, 0xc
        popad
        test CH.flags, 64
        jne L6
        test CH.flags, 2
        je L9
        test CH.flags, 4
        jne L9
    L5:
        xor byte ptr [edi], 128
        add edi, 1
        dec ecx
        jne L5
        jmp L9
    L6:
        mov ecx, CH.end
        sub ecx, CH.loop_start
        mov edx, ecx
        shr ecx, 1
        mov esi, edi
        mov edi, ebp
        test CH.flags, 4
        jne L8
        xor bp, bp
        test CH.flags, 2
        je L7
        mov bp, 0x8080
    L7:
        mov ax, word ptr [esi]
        add esi, 2
        xor ax, bp
        mov byte ptr [edi], al
        mov byte ptr [edi+edx], ah
        add edi, 1
        dec ecx
        jne L7
        jmp L9
    L8:
        mov eax, dword ptr [esi]
        add esi, 4
        mov word ptr [edi], ax
        shr eax, 16
        mov word ptr [edi+edx*2], ax
        add edi, 2
        dec ecx
        jne L8
    L9:
        pop ecx
        pop ebx
        add ebx, 80
        loop L10
        jmp L11
    L10:
        jmp L1
    L11:
        ret
    }
}

/* 0x437471: one tick of the music: order, row, effects, envelopes, volumes, samples */
ASM_FILE void gal_tick_437471(void)
{
    __asm {
        pushad
        inc gal_45ceac
        cmp gal_45ce9c, 1
        jne L12
        test gal_45ce9e, 2
        jne L6
        cmp gal_45ce0a, 0x3f
        je L5
        mov gal_45ce00, 0
        xor eax, eax
        push eax
        push eax
        push eax
        call gal_callback_45cef4
        add esp, 0xc
        test eax, eax
        je L1
        mov gal_45ce0a, 0x3f
        mov gal_45cdfc, eax
        jmp L5
    L1:
        xor ebx, ebx
        mov bl, gal_45ce08
        cmp bl, 255
        je L3
        cmp bl, gal_last_45ce4d
        jb L4
    L2:
        mov gal_45ce9c, 0
        cmp gal_45ce9d, 1
        jne L12
    L3:
        mov al, gal_speed_45ce99
        mov gal_45ce07, al
        mov gal_45ce0b, al
        mov al, gal_tempo_45ce9a
        mov gal_45ce06, al
        xor edx, edx
        imul eax, gal_rate_45cea0, 60
        movzx ebx, gal_tempo_45ce9a
        movzx ebp, gal_speed_45ce99
        imul ebp, ebx
        div ebp
        mov gal_45cea6, ax
        mov gal_45ce9c, 1
        mov bl, 255
    L4:
        inc bl
        mov gal_45ce08, bl
        cmp byte ptr gal_orders_45c8fc[ebx], 0xfe
        je L1
        cmp byte ptr gal_orders_45c8fc[ebx], 255
        je L2
        mov gal_45cdfc, 0
        mov gal_45ce0a, 0x3f
        mov bl, byte ptr gal_orders_45c8fc[ebx]
        mov esi, dword ptr gal_patterns_45c9fc[ebx*4]
        test esi, esi
        je L5
        mov gal_45cdfc, esi
    L5:
        call gal_event_4362a3
        jmp L12
    L6:
        dec gal_45ce0b
        jne L12
        mov al, gal_45ce07
        mov gal_45ce0b, al
        dec gal_45ce09
        jns L12
        inc gal_45ce09
        mov al, gal_45ce04
        sub al, gal_45ce0a
        and al, gal_45ce05
        jne L11
        mov gal_45ce04, 255
        mov gal_45ce05, 255
    L7:
        xor ebx, ebx
        mov bl, gal_45ce08
        cmp bl, 255
        je L9
        cmp bl, gal_last_45ce4d
        jb L10
    L8:
        mov gal_45ce9c, 0
        cmp gal_45ce9d, 1
        jne L12
    L9:
        mov al, gal_speed_45ce99
        mov gal_45ce07, al
        mov gal_45ce0b, al
        mov al, gal_tempo_45ce9a
        mov gal_45ce06, al
        mov eax, gal_rate_45cea0
        lea eax, [eax+eax*4]
        movzx ebp, gal_45ce06
        shld edx, eax, 16
        shl ebp, 1
        div bp
        mov gal_45cea6, ax
        mov gal_45ce9c, 1
        mov bl, 255
    L10:
        inc bl
        mov gal_45ce08, bl
        cmp byte ptr gal_orders_45c8fc[ebx], 0xfe
        je L7
        cmp byte ptr gal_orders_45c8fc[ebx], 255
        je L8
        mov gal_45cdfc, 0
        mov gal_45ce0a, 0x3f
        mov bl, byte ptr gal_orders_45c8fc[ebx]
        mov esi, dword ptr gal_patterns_45c9fc[ebx*4]
        test esi, esi
        je L11
        lodsb
        mov gal_45cdfc, esi
        mov gal_45ce0a, al
    L11:
        call gal_row_436527
    L12:
        call gal_effects_4367f4
        call gal_envelopes_43703b
        call gal_volumes_4372a6
        call gal_stream_43733f
        popad
        ret
    }
}
