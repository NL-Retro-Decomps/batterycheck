/* GALAXY, assembler: what the game calls */
#include "gal_asm.h"

/* 0x4385a3: get everything ready for an output with these flags */
ASM_FILE int galaxy_4385a3(void *hwnd, int flags, int ms)
{
    __asm {
        enter 0, 0
        push ds
        push es
        pushad
        mov eax, 5
        cmp gal_on_45ce9b, 1
        je L1
        mov bl, byte ptr flags
        mov byte ptr gal_card_45b2d0[1], bl
        mov cl, gal_loaded_45ce57
        add cl, gal_sfx_45ce58
        je L1
        mov eax, 7
        cmp cl, 64
        ja L1
        mov gal_45ce56, cl
        mov dl, byte ptr gal_card_45b2d0[1]
        and dl, 0x85
        or dl, 2
        call gal_build_43782e
        call gal_tables_43769d
        mov eax, gal_rate_45cea0
        push eax
        call galaxy_4383a0
        add esp, 4
        call gal_buffer_437759
        mov gal_on_45ce9b, 1
        mov eax, 0
    L1:
        mov dword ptr [esp+0x1c], eax
        popad
        pop es
        pop ds
        leave
        ret
    }
}

/* 0x43861d: the output stops */
ASM_FILE int galaxy_43861d(void)
{
    __asm {
        push ds
        push es
        pushad
        mov eax, 5
        cmp gal_on_45ce9b, 1
        jne L1
        mov gal_on_45ce9b, 0
        mov eax, 0
    L1:
        mov dword ptr [esp+0x1c], eax
        popad
        pop es
        pop ds
        ret
    }
}

/* 0x438642: start the music */
ASM_FILE int galaxy_438642(void)
{
    __asm {
        pushad
        mov eax, 3
        cmp gal_loaded_45ce57, 0
        je L2
        mov gal_45ce9c, 1
        xor ebx, ebx
        mov bl, gal_sfx_45ce58
        shl ebx, 4
        lea ebx, [ebx+ebx*4]
        movzx ecx, gal_loaded_45ce57
        mov esi, offset gal_pan_45ce59
    L1:
        lodsb
        mov CH.pan, al
        mov CH.muted, 255
        add ebx, 80
        loop L1
        mov eax, 0
        mov gal_started_44f2cd, 0
    L2:
        mov dword ptr [esp+0x1c], eax
        popad
        ret
    }
}

/* 0x438697: 1: go to order `value` (253 and more: from here), 2: loop the music or not. No caller in the game */
ASM_FILE int gal_control_438697(int what, int value)
{
    __asm {
        enter 0, 0
        pushad
        mov eax, 16
        mov bl, byte ptr what
        cmp bl, 1
        jne L2
        mov bl, byte ptr value
        cmp bl, 0xfd
        jb L1
        add bl, 2
        add bl, gal_45ce08
    L1:
        cmp bl, gal_last_45ce4d
        ja L4
        dec bl
        mov gal_45ce05, 0
        mov gal_45ce08, bl
        mov gal_started_44f2cd, 0
        jmp L3
    L2:
        cmp bl, 2
        jne L4
        mov al, byte ptr value
        mov gal_45ce9d, al
    L3:
        mov eax, 0
    L4:
        mov dword ptr [esp+0x1c], eax
        popad
        leave
        ret
    }
}

/* 0x4387c2: stop the music */
ASM_FILE int galaxy_4387c2(void)
{
    __asm {
        pushad
        mov eax, 3
        cmp gal_loaded_45ce57, 0
        je L2
        mov gal_45ce9c, 0
        xor ebx, ebx
        mov bl, gal_sfx_45ce58
        shl ebx, 4
        lea ebx, [ebx+ebx*4]
        movzx ecx, gal_loaded_45ce57
    L1:
        mov CH.muted, 0
        add ebx, 80
        loop L1
        mov eax, 0
    L2:
        mov dword ptr [esp+0x1c], eax
        popad
        ret
    }
}

/* 0x438804: play a note of an instrument of the music on a channel for samples; 0: a free one, or the oldest. No caller in the game */
ASM_FILE Channel *gal_play_note_438804(int channel, int inst, int note, int tune, int volume, int pan, int keep)
{
    __asm {
        enter 0, 0
        pushad
        mov eax, 0
        mov ebx, inst
        mov esi, dword ptr gal_insts_45c6fc[ebx*4]
        test esi, esi
        je L9
        cmp gal_sfx_45ce58, 0
        je L9
        cmp dword ptr [esi], 0x54534e49         ; INST
        jne L9
        mov eax, 0xfffffffe
        mov ebx, channel
        shl ebx, 4
        lea ebx, [ebx+ebx*4-80]
        jne L3
        xor ecx, ecx
        mov cl, gal_sfx_45ce58
        mov edx, 0xffffffff
    L1:
        add ebx, 80
        cmp CH.since, eax
        jae L2
        mov eax, CH.since
        mov edx, ebx
    L2:
        cmp CH.playing, 0
        loopne L1
        je L3
        mov eax, 0
        cmp edx, -1
        je L9
        mov ebx, edx
    L3:
        mov eax, 0xfffffffe
        cmp byte ptr keep, 0
        jne L4
        mov eax, gal_45ceac
    L4:
        mov CH.since, eax
        mov eax, inst
        mov CH.inst, al
        mov ecx, note
        mov CH.note, cl
        mov al, byte ptr [esi+ecx+0x27]
        mov CH.inst_sample, al
        shl eax, 6
        lea edi, [esi+eax+0xe9]
        mov esi, [edi]Sample.data
        mov CH.playing, 0
        test [edi]Sample.flags, 4
        je L5
        shr esi, 1
    L5:
        mov eax, 0
        test esi, esi
        je L9
        mov CH.start, esi
        mov eax, [edi]Sample.length
        add eax, esi
        mov CH.end, eax
        mov eax, [edi]Sample.loop_start
        add eax, esi
        mov CH.loop_start, eax
        mov CH.pos, esi
        mov CH.pos_frac, 0
        mov eax, [edi]Sample.rate
        mov CH.rate, eax
        mov al, [edi]Sample.flags
        mov CH.flags, al
        test al, 32
        je L7
        mov al, [edi]Sample.pan
        cmp byte ptr pan, 255
        je L6
        mov al, byte ptr pan
    L6:
        mov CH.pan, al
    L7:
        mov al, [edi]Sample.volume
        cmp byte ptr volume, 255
        je L8
        mov al, byte ptr volume
    L8:
        mov CH.volume, al
        mov CH.volume2, al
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
        mov al, CH.note
        call gal_period_4361d0
        mov CH.period, ax
        mov CH.period2, ax
        add ax, word ptr tune
        call gal_set_rate_436232
        lea eax, CH
    L9:
        mov dword ptr [esp+0x1c], eax
        popad
        leave
        ret
    }
}

/* 0x4389db: change that note; 255 leaves it. No caller in the game */
ASM_FILE int gal_change_note_4389db(Channel *channel, int tune, int volume, int pan)
{
    __asm {
        enter 0, 0
        pushad
        mov eax, 16
        mov ebx, channel
        test ebx, ebx
        je L3
        sub ebx, offset gal_channels_45b2fc
        mov ax, CH.period
        add ax, word ptr tune
        call gal_set_rate_436232
        cmp byte ptr volume, 255
        je L1
        mov al, byte ptr volume
        mov CH.volume, al
        mov CH.volume2, al
    L1:
        cmp byte ptr pan, 255
        je L2
        mov al, byte ptr pan
        mov CH.pan, al
    L2:
        mov eax, 0
    L3:
        mov dword ptr [esp+0x1c], eax
        popad
        leave
        ret
    }
}

/* 0x438a32: let that note go. No caller in the game */
ASM_FILE int gal_let_go_438a32(Channel *channel)
{
    __asm {
        enter 0, 0
        pushad
        mov eax, 16
        mov ebx, channel
        test ebx, ebx
        je L1
        sub ebx, offset gal_channels_45b2fc
        mov CH.note, 0x7f
        mov eax, 0
    L1:
        mov dword ptr [esp+0x1c], eax
        popad
        leave
        ret
    }
}

/* 0x438a5c: play a sample on a channel; 0: a free one, or the oldest. -1 or 255: as in the sample. A stereo sample takes two channels */
ASM_FILE int galaxy_438a5c(int channel, Sample *sample, int rate, int volume, int pan, int keep)
{
    __asm {
        enter 0, 0
        pushad
        mov eax, 0
        mov esi, sample
        test esi, esi
        je L15
        cmp dword ptr [esi], 0x504d4153         ; SAMP
        jne L15
        cmp gal_sfx_45ce58, 0
        je L15
        mov cl, [esi]Sample.flags
        and ecx, 64
        shr ecx, 6
    L1:
        push ecx
        mov eax, 0xfffffffe
        mov ebx, channel
        shl ebx, 4
        lea ebx, [ebx+ebx*4-80]
        jne L4
        xor ecx, ecx
        mov cl, gal_sfx_45ce58
        mov edx, 0xffffffff
    L2:
        add ebx, 80
        cmp CH.since, eax
        jae L3
        mov eax, CH.since
        mov edx, ebx
    L3:
        cmp CH.playing, 0
        loopne L2
        je L4
        mov eax, 0
        cmp edx, -1
        je L14
        mov ebx, edx
    L4:
        mov CH.playing, 0
        mov eax, 0xffffffff
        test [esi]Sample.flags2, 1
        jne L5
        mov eax, 0xfffffffe
        cmp byte ptr keep, 1
        je L5
        mov eax, gal_45ceac
    L5:
        mov CH.since, eax
        mov CH.sample, esi
        mov edi, [esi]Sample.data
        test [esi]Sample.flags, 4
        je L6
        shr edi, 1
    L6:
        mov eax, 0
        mov eax, [esi]Sample.length
        mov CH.end, eax
        mov eax, [esi]Sample.loop_start
        mov CH.loop_start, eax
        mov eax, [esi]Sample.rate
        cmp rate, -1
        je L7
        mov eax, rate
    L7:
        mov CH.rate, eax
        xor edx, edx
        div gal_rate_45cea0
        mov CH.step, al
        xor eax, eax
        div word ptr gal_rate_45cea0
        mov CH.step_frac, ax
        mov al, [esi]Sample.volume
        cmp byte ptr volume, 255
        je L8
        mov al, byte ptr volume
    L8:
        cmp al, 64
        jbe L9
        mov al, 64
    L9:
        mov CH.volume, al
        mov CH.volume2, al
        mov al, [esi]Sample.pan
        cmp byte ptr pan, 255
        je L10
        mov al, byte ptr pan
    L10:
        cmp al, 64
        jle L11
        mov al, 64
    L11:
        mov CH.pan, al
        mov al, [esi]Sample.flags
        mov CH.flags, al
        test [esi]Sample.flags, 64
        je L12
        shr CH.end, 1
        shr CH.loop_start, 1
        and CH.pan, 128
        or CH.pan, 0
        cmp dword ptr [esp], 1
        je L12
        mov CH.since, 0xfffffffe
        add edi, CH.end
        or CH.pan, 64
    L12:
        mov CH.start, edi
        test [esi]Sample.flags2, 1
        je L13
        mov eax, CH.end
        shr eax, 1
        add CH.start, eax
    L13:
        add CH.end, edi
        add CH.loop_start, edi
        mov CH.pos, edi
        mov CH.pos_frac, 0
        mov CH.inst, 128
        mov CH.playing, 255
        mov CH.started, 1
        mov CH.vol_env_time, 0
        mov CH.vol_env_point, 0
        mov CH.vol_env, 0x4000
        mov CH.pan_env_time, 0
        mov CH.pan_env_point, 0
        mov CH.pan_env, 0x2000
        mov CH.fade, 0x4000
        mov CH.note, 60
        lea eax, CH
    L14:
        pop ecx
        dec ecx
        jns L1
    L15:
        mov dword ptr [esp+0x1c], eax
        popad
        leave
        ret
    }
}

/* 0x438c7d: change that sample; -1 or 255 leaves it */
ASM_FILE int galaxy_438c7d(Channel *channel, int rate, int volume, int pan)
{
    __asm {
        enter 0, 0
        pushad
        mov eax, 16
        mov ebx, channel
        test ebx, ebx
        je L6
        sub ebx, offset gal_channels_45b2fc
        cmp rate, -1
        je L1
        mov eax, rate
        mov CH.rate, eax
        xor edx, edx
        div gal_rate_45cea0
        mov CH.step, al
        xor eax, eax
        div word ptr gal_rate_45cea0
        mov CH.step_frac, ax
    L1:
        cmp byte ptr volume, 255
        je L3
        mov al, byte ptr volume
        cmp al, 64
        jbe L2
        mov al, 64
    L2:
        mov CH.volume, al
        mov CH.volume2, al
    L3:
        cmp byte ptr pan, 255
        je L5
        mov al, byte ptr pan
        cmp al, 64
        jle L4
        mov al, 64
    L4:
        mov CH.pan, al
    L5:
        mov eax, 0
    L6:
        mov dword ptr [esp+0x1c], eax
        popad
        leave
        ret
    }
}

/* 0x438cfd: stop a channel */
ASM_FILE int galaxy_438cfd(Channel *channel)
{
    __asm {
        enter 0, 0
        pushad
        mov eax, 16
        mov ebx, channel
        test ebx, ebx
        je L1
        sub ebx, offset gal_channels_45b2fc
        mov CH.playing, 0
        mov eax, 0
    L1:
        mov dword ptr [esp+0x1c], eax
        popad
        leave
        ret
    }
}

/* 0x438d27: a main volume of all: kept in gal_45ce55, which nothing reads */
ASM_FILE int galaxy_438d27(int volume, int speed)
{
    __asm {
        enter 0, 0
        push ds
        push es
        pushad
        mov eax, 16
        cmp byte ptr volume, 128
        ja L1
        mov al, byte ptr volume
        mov ah, byte ptr speed
        mov gal_45ce55, al
        mov eax, 0
    L1:
        mov dword ptr [esp+0x1c], eax
        popad
        pop es
        pop ds
        leave
        ret
    }
}

/* 0x438d52: the volume of the music, 0 to 128, at once (0) or with this step in each tick */
ASM_FILE int galaxy_438d52(int volume, int speed)
{
    __asm {
        enter 0, 0
        pushad
        mov eax, 16
        cmp byte ptr volume, 128
        ja L3
        mov al, byte ptr volume
        mov ah, byte ptr speed
        cmp al, gal_volume_45ce4f
        je L2
        mov gal_45ce50, ah
        ja L1
        neg gal_45ce50
    L1:
        mov gal_45ce51, al
        cmp byte ptr speed, 0
        jne L2
        mov gal_volume_45ce4f, al
        mov gal_45ce50, 0
    L2:
        mov eax, 0
    L3:
        mov dword ptr [esp+0x1c], eax
        popad
        leave
        ret
    }
}

/* 0x438da1: the volume of the samples, the same way */
ASM_FILE int galaxy_438da1(int volume, int speed)
{
    __asm {
        enter 0, 0
        pushad
        mov eax, 16
        cmp byte ptr volume, 128
        ja L3
        mov al, byte ptr volume
        mov ah, byte ptr speed
        cmp al, gal_volume_45ce52
        je L2
        mov gal_45ce53, ah
        ja L1
        neg gal_45ce53
    L1:
        mov gal_45ce54, al
        cmp byte ptr speed, 0
        jne L2
        mov gal_volume_45ce52, al
        mov gal_45ce53, 0
    L2:
        mov eax, 0
    L3:
        mov dword ptr [esp+0x1c], eax
        popad
        leave
        ret
    }
}

/* 0x438df0: who to ask for more of a sample or of the music */
ASM_FILE int galaxy_438df0(void *callback)
{
    __asm {
        enter 0, 0
        pushad
        mov eax, 16
        cmp callback, 0
        je L1
        mov eax, callback
        mov gal_callback_45cef4, eax
        mov eax, 0
    L1:
        mov dword ptr [esp+0x1c], eax
        popad
        leave
        ret
    }
}

/* 0x438e14: 0 silent, 1 not, 2 change it */
ASM_FILE int galaxy_438e14(Channel *channel, int how)
{
    __asm {
        enter 0, 0
        pushad
        mov eax, 16
        mov ebx, channel
        test ebx, ebx
        je L2
        sub ebx, offset gal_channels_45b2fc
        mov dl, byte ptr how
        cmp dl, 1
        jbe L1
        mov dl, CH.muted
        inc dl
    L1:
        neg dl
        mov CH.muted, dl
        mov eax, 0
    L2:
        mov dword ptr [esp+0x1c], eax
        popad
        leave
        ret
    }
}

/* 0x438e4f: the text of the version, and the name of the output */
ASM_FILE int galaxy_438e4f(char **banner, char **driver)
{
    __asm {
        enter 0, 0
        pushad
        mov eax, 16
        mov edi, banner
        test edi, edi
        je L1
        mov ebx, gal_banner_44e7c4
        mov dword ptr [edi], ebx
        mov edi, driver
        test edi, edi
        je L1
        mov ebx, gal_driver_44e7c8
        mov dword ptr [edi], ebx
        mov eax, 0
    L1:
        mov dword ptr [esp+0x1c], eax
        popad
        leave
        ret
    }
}

/* 0x438e83: how many channels are for the game's samples; 1 when it worked */
ASM_FILE int galaxy_438e83(int n)
{
    __asm {
        enter 0, 0
        pushad
        mov eax, 0
        cmp gal_on_45ce9b, 1
        je L2
        mov bl, byte ptr n
        add bl, gal_loaded_45ce57
        cmp bl, 64
        ja L2
        sub bl, gal_loaded_45ce57
        mov gal_sfx_45ce58, bl
        je L2
        xor ebx, ebx
        movzx ecx, gal_sfx_45ce58
    L1:
        mov CH.muted, 255
        add ebx, 80
        loop L1
        mov eax, 1
    L2:
        mov dword ptr [esp+0x1c], eax
        popad
        leave
        ret
    }
}

/* 0x438ed3: the callback when there is none */
ASM_FILE int gal_no_callback_438ed3(int a, int b, int c)
{
    __asm {
        enter 0, 0
        xor eax, eax
        leave
        ret
    }
}
