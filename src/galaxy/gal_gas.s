/* GALAXY, assembler: the routines that the __asm of VC5 cannot say. The others are in gal_note.c, gal_fx.c, gal_play.c, gal_api.c and gal_cpu.c.
 * GNU assembler, Intel syntax. `{load}` and `.d32` as in unpack4.s; each routine names its reason:
 *   cpuid, rdtsc   VC5 does not know them
 *   mov es         __asm puts a size prefix before `mov es, ax`, the original has none
 *   rep            on its own line, to come before the size prefix of stosw
 *   a long jump    the distance fits a short one only after the jump itself has become shorter: the rule of unpack4.s */
        .intel_syntax noprefix
        .text

/* 0x436f3e: ED: start the note after so many ticks. Here because of a long jump */
        .globl _gal_fx_ed_delay_436f3e
_gal_fx_ed_delay_436f3e:
        mov al, byte ptr [_gal_channels_45b2fc+0x28+ebx]
        and al, 0xf
        mov ah, byte ptr ds:[_gal_45ce07]
        sub ah, byte ptr ds:[_gal_45ce0b]
        {load} cmp ah, al
        jb L2_6f3e
        {load} xor eax, eax
        movzx edi, byte ptr [_gal_channels_45b2fc+0x38+ebx]
        mov al, byte ptr [_gal_channels_45b2fc+0x25+ebx]
        mov ebp, dword ptr [_gal_insts_45c6fc+eax*4]
        test ebp, ebp
        je L2_6f3e
        mov al, byte ptr ds:[ebp+edi+0x27]
        mov byte ptr [_gal_channels_45b2fc+0x26+ebx], al
        shl eax, 6
        lea edi, [ebp+eax+0xe9]
        mov ebp, dword ptr [edi+0x38]
        test byte ptr [edi+0x26], 4
        je L1_6f3e
        shr ebp, 1
L1_6f3e:
        test ebp, ebp
        je.d32 L2_6f3e
        mov dword ptr [_gal_channels_45b2fc+4+ebx], ebp
        mov eax, dword ptr [edi+0x28]
        {load} add eax, ebp
        mov dword ptr [_gal_channels_45b2fc+0xc+ebx], eax
        mov eax, dword ptr [edi+0x2c]
        {load} add eax, ebp
        mov dword ptr [_gal_channels_45b2fc+8+ebx], eax
        mov dword ptr [_gal_channels_45b2fc+16+ebx], ebp
        mov word ptr [_gal_channels_45b2fc+0x14+ebx], 0
        mov eax, dword ptr [edi+0x34]
        mov dword ptr [_gal_channels_45b2fc+32+ebx], eax
        mov al, byte ptr [edi+0x26]
        mov byte ptr [_gal_channels_45b2fc+0x24+ebx], al
        mov byte ptr [_gal_channels_45b2fc+0x39+ebx], 255
        mov byte ptr [_gal_channels_45b2fc+0x3b+ebx], 1
        mov al, byte ptr [_gal_channels_45b2fc+0x2c+ebx]
        and byte ptr [_gal_channels_45b2fc+0x29+ebx], al
        mov al, byte ptr [_gal_channels_45b2fc+0x30+ebx]
        and byte ptr [_gal_channels_45b2fc+0x2d+ebx], al
        mov ax, word ptr [_gal_channels_45b2fc+0x1c+ebx]
        call _gal_set_rate_436232
        {load} xor al, al
        mov byte ptr [_gal_channels_45b2fc+0x27+ebx], al
        mov byte ptr [_gal_channels_45b2fc+0x28+ebx], al
L2_6f3e:
        ret

/* 0x43769d: the volume tables (65 of 256 numbers, for the high and the low byte), the table that clips to 8 bits, and the one between two
 * samples. Here because of mov es */
        .globl _gal_tables_43769d
_gal_tables_43769d:
        cld
        mov ax, ds
        mov es, ax
        mov ch, 0x41
        mov esi, offset _gal_curve_44f10e
        mov edi, dword ptr ds:[_gal_p_45ced0]
        {load} xor ebp, ebp
L1_769d:
        lodsw
        cmp ax, 0x400
        je L2_769d
        shr ax, 4
        {load} mov cl, ah
        mov ah, 1
        mov dx, 1
        shl dx, cl
        mul dx
        shrd ax, dx, 7
        movzx ebp, ax
L2_769d:
        {load} xor ebx, ebx
L3_769d:
        movsx eax, bx
        imul ebp
        shrd eax, edx, 8
        mov dword ptr es:[edi], eax
        movzx eax, bx
        imul ebp
        shrd eax, edx, 16
        mov dword ptr es:[edi+0x10400], eax
        add edi, 4
        inc bh
        jne L3_769d
        dec ch
        jne L1_769d
        mov al, byte ptr ds:[_gal_45cee7]
        xor al, 128
        and eax, 128
        mov ecx, 0xf00
        add edi, 0x10400
        mov dword ptr ds:[_gal_45cee0], edi
        rep stosb
        mov ecx, 0x200
L4_769d:
        adc ax, 0x8000
        stosb
        loop L4_769d
        mov ecx, 0xf00
        rep stosb
        {load} xor bl, bl
        mov ecx, 4096
        {load} xor edx, edx
        mov dword ptr ds:[_gal_45ced8], edi
L5_769d:
        {load} mov al, bl
        mov dl, 16
        {load} sub dl, ch
        imul byte ptr [_gal_between_44f1a0+edx]
        sar ax, 6
        stosb
        neg al
        {load} add al, bl
        stosb
        inc bl
        loop L5_769d
        ret

/* 0x437759: the size of the output buffer (1/50 second), and silence in it. Here because of mov es */
        .globl _gal_buffer_437759
_gal_buffer_437759:
        mov ax, ds
        mov es, ax
        {load} xor edx, edx
        mov eax, dword ptr ds:[_gal_rate_45cea0]
        mov ebx, 50
        div ebx
        mov cl, byte ptr ds:[_gal_card_45b2d0+1]
        and cl, 1
        mov ch, byte ptr ds:[_gal_card_45b2d0+1]
        and ch, 2
        shr ch, 1
        {load} add cl, ch
        inc cl
        shl eax, cl
        mov dword ptr ds:[_gal_card_45b2d0+0xc], eax
        mov eax, dword ptr ds:[_gal_card_45b2d0+16]
        mov dword ptr ds:[_gal_45b2ec], eax
        mov word ptr ds:[_gal_45b2f0], ds
        mov dword ptr ds:[_gal_45b2f2], eax
        mov word ptr ds:[_gal_45b2f6], ds
        mov byte ptr ds:[_gal_45b2f8], 0
        mov eax, 0x80808080
        movsx ecx, byte ptr ds:[_gal_card_45b2d0+1]
        sar ecx, 8
        {load} and eax, ecx
        test byte ptr ds:[_gal_card_45b2d0+1], 2
        je L1_7759
        and eax, 0xff00ff00
L1_7759:
        mov ecx, 0xac44
        mov edi, dword ptr ds:[_gal_45b2f2]
        rep stosd
        ret

/* 0x43782e: dl flags of the output: put the mixer for it together, the MMX one when the processor has it. Here because of mov es */
        .globl _gal_build_43782e
_gal_build_43782e:
        mov ax, ds
        mov es, ax
        mov eax, 0x10000000
        {load} mov ah, dl
        and ah, 2
        xor ah, 2
        shl ah, 3
        mov byte ptr ds:[_gal_45cee7], dl
        mov dword ptr ds:[_gal_45ceb4], eax
        mov ebx, dword ptr ds:[_gal_p_45cec8]
        mov byte ptr [ebx], 0xc3
        {load} xor eax, eax
        mov al, byte ptr ds:[_gal_45cee7]
        push dword ptr ds:[_gal_p_45cec0]
        push dword ptr ds:[_gal_p_45ced0]
        push eax
        call _gal_make_mixer_43da85
        add esp, 0xc
        mov dword ptr ds:[_gal_45cedc], eax
        cmp byte ptr ds:[_gal_45cee6], 1
        jne L1_782e
        test byte ptr ds:[_gal_card_45b2d0+1], 1
        je L1_782e
        {load} xor eax, eax
        mov al, byte ptr ds:[_gal_45cee7]
        push dword ptr ds:[_gal_p_45cec0]
        push dword ptr ds:[_gal_p_45ced0]
        push eax
        call _gal_make_mmx_mixer_43e673
        add esp, 0xc
        mov dword ptr ds:[_gal_45cedc], eax
        or byte ptr ds:[_gal_45cee7], 0x41
        and byte ptr ds:[_gal_45cee7], 0xfd
        mov dword ptr ds:[_gal_45ceb4], 0
L1_782e:
        ret

/* 0x4378c4: mix the channels of the music (`since` 0) for gal_45ceb0 samples, and play the music on the way. Here because of mov es */
        .globl _gal_mix_4378c4
_gal_mix_4378c4:
        mov ax, ds
        mov es, ax
        {load} xor eax, eax
        mov ax, word ptr ds:[_gal_45ceb0]
        mov cl, byte ptr ds:[_gal_45cee7]
        and cl, 1
        mov ch, byte ptr ds:[_gal_45cee7]
        and ch, 2
        shr ch, 1
        inc ch
        {load} add cl, ch
        shl eax, cl
        {load} mov ecx, eax
        mov eax, dword ptr ds:[_gal_45ceb4]
        shr ecx, 2
        mov edi, dword ptr ds:[_gal_p_45ceb8]
        cld
        rep stosd
        {load} adc ecx, ecx
        rep
        stosw
        push dword ptr ds:[_gal_p_45ceb8]
        mov ax, word ptr ds:[_gal_45ceb0]
        mov word ptr ds:[_gal_45ceb2], ax
L1_78c4:
        mov ax, word ptr ds:[_gal_45cea4]
        {load} xor ebx, ebx
        mov bl, byte ptr ds:[_gal_loaded_45ce57]
        add bl, byte ptr ds:[_gal_sfx_45ce58]
        dec ebx
        shl ebx, 4
        lea ebx, [ebx+ebx*4]
        test ax, ax
        jne L2_78c4
        call _gal_tick_437471
        mov ax, word ptr ds:[_gal_45cea6]
        mov word ptr ds:[_gal_45cea4], ax
L2_78c4:
        sub word ptr ds:[_gal_45ceb2], ax
        jns L3_78c4
        add ax, word ptr ds:[_gal_45ceb2]
        mov word ptr ds:[_gal_45ceb2], 0
L3_78c4:
        sub word ptr ds:[_gal_45cea4], ax
        and eax, 0xffff
L4_78c4:
        push eax
        mov edi, dword ptr ds:[_gal_p_45ceb8]
L5_78c4:
        cmp byte ptr [_gal_channels_45b2fc+0x39+ebx], 0
        je L15_78c4
        cmp dword ptr [_gal_channels_45b2fc+0x4c+ebx], 0
        jne L15_78c4
        push eax
        {load} xor edx, edx
        mov eax, dword ptr [_gal_channels_45b2fc+0xc+ebx]
        test byte ptr [_gal_channels_45b2fc+0x24+ebx], 16
        je L6_78c4
        sub eax, dword ptr [_gal_channels_45b2fc+8+ebx]
        add eax, dword ptr [_gal_channels_45b2fc+0xc+ebx]
L6_78c4:
        sub eax, dword ptr [_gal_channels_45b2fc+16+ebx]
        js L14_78c4
        shld edx, eax, 8
        shl eax, 8
        mov ch, byte ptr [_gal_channels_45b2fc+0x18+ebx]
        mov cl, byte ptr [_gal_channels_45b2fc+0x17+ebx]
        and ecx, 0xffff
        je L7_78c4
        div ecx
        inc eax
        cmp eax, dword ptr [esp]
        jb L8_78c4
L7_78c4:
        mov eax, dword ptr [esp]
L8_78c4:
        shl eax, 16
        mov ecx, dword ptr ds:[_gal_p_45ced0]
        {load} mov edx, eax
        mov dl, byte ptr [_gal_channels_45b2fc+0x17+ebx]
        mov dh, byte ptr [_gal_channels_45b2fc+0x15+ebx]
        mov esi, dword ptr [_gal_channels_45b2fc+16+ebx]
        movzx ebp, byte ptr [_gal_channels_45b2fc+0x18+ebx]
        push ebx
        push edx
        push esi
        {load} xor eax, eax
        mov ah, byte ptr [_gal_channels_45b2fc+0x35+ebx]
        mov al, byte ptr [_gal_channels_45b2fc+0x1a+ebx]
        mov ah, byte ptr [ecx+eax*4+2]
        mov al, byte ptr [_gal_channels_45b2fc+0x3d+ebx]
        mov ah, byte ptr [ecx+eax*4+2]
        mov al, byte ptr [_gal_channels_45b2fc+0x4b+ebx]
        mov ah, byte ptr [ecx+eax*4+2]
        and ah, byte ptr [_gal_channels_45b2fc+0x39+ebx]
        and ah, byte ptr [_gal_channels_45b2fc+0x3a+ebx]
        je L12_78c4
        mov al, byte ptr [_gal_channels_45b2fc+0x19+ebx]
        mov byte ptr ds:[_gal_45ce9f], al
        push eax
        and eax, 0x7f
        sub ax, offset PAN_MIDDLE
        {load} xor al, ah
        add ah, 32
        {load} sub ah, al
        shl ah, 1
        mov al, byte ptr [_gal_channels_45b2fc+0x49+ebx]
        sub al, 32
        mov ah, byte ptr [ecx+eax*4+2]
        add ah, byte ptr [_gal_channels_45b2fc+0x19+ebx]
        mov byte ptr [esp], ah
        pop eax
        test byte ptr [_gal_channels_45b2fc+0x24+ebx], 4
        je L9_78c4
        or eax, 0x80000000
L9_78c4:
        {load} mov bh, ah
        {load} mov bl, ah
        and al, 0x7f
        mul ah
        shr ax, 6
        {load} sub bl, al
        shr eax, 0x1f
        {load} sub bh, bl
        {load} mov cl, bl
        {load} sub cl, bh
        movsx ecx, cl
        shl ecx, 10
        add ecx, dword ptr ds:[_gal_p_45ced0]
        test byte ptr ds:[_gal_45ce9f], 128
        je L10_78c4
        or al, 4
L10_78c4:
        test byte ptr ds:[_gal_45cee7], 4
        je L11_78c4
        test ebp, ebp
        jne L11_78c4
        cmp dl, 0xb5
        ja L11_78c4
        or al, 2
L11_78c4:
        call dword ptr ds:[_gal_p_45cec0]
L12_78c4:
        pop esi
        pop edx
        pop ebx
        {load} mov ecx, ebp
        shl ecx, 8
        {load} mov cl, dl
        {load} mov ebp, edx
        shr ebp, 16
        imul ecx, ebp
        {load} mov dl, cl
        shr ecx, 8
        {load} add dh, dl
        {load} adc esi, ecx
        mov dword ptr [_gal_channels_45b2fc+16+ebx], esi
        mov byte ptr [_gal_channels_45b2fc+0x15+ebx], dh
        sub esi, dword ptr [_gal_channels_45b2fc+0xc+ebx]
        js L14_78c4
        mov byte ptr [_gal_channels_45b2fc+0x39+ebx], 0
        test byte ptr [_gal_channels_45b2fc+0x24+ebx], 8
        je L14_78c4
        test byte ptr [_gal_channels_45b2fc+0x24+ebx], 16
        je L13_78c4
        mov ecx, dword ptr [_gal_channels_45b2fc+0xc+ebx]
        sub ecx, dword ptr [_gal_channels_45b2fc+8+ebx]
        {load} add esi, ecx
        shl ecx, 1
        {load} cmp esi, ecx
        jb L13_78c4
        {load} sub esi, ecx
L13_78c4:
        add esi, dword ptr [_gal_channels_45b2fc+8+ebx]
        mov dword ptr [_gal_channels_45b2fc+16+ebx], esi
        mov byte ptr [_gal_channels_45b2fc+0x39+ebx], 255
L14_78c4:
        pop eax
        shr edx, 16
        {load} sub eax, edx
        jne L5_78c4
L15_78c4:
        pop eax
        sub ebx, 80
        jns L4_78c4
        mov cl, byte ptr ds:[_gal_45cee7]
        and cl, 1
        mov ch, byte ptr ds:[_gal_45cee7]
        and ch, 2
        shr ch, 1
        inc ch
        {load} add cl, ch
        shl eax, cl
        add dword ptr ds:[_gal_p_45ceb8], eax
        cmp word ptr ds:[_gal_45ceb2], 0
        jne L1_78c4
        pop dword ptr ds:[_gal_p_45ceb8]
        ret

/* 0x437b7f: mix the game's own samples (`since` not 0) into what gal_unconvert_437fa5 brings back; with an echo, in a buffer of its own.
 * Here because of mov es */
        .globl _gal_mix_echo_437b7f
_gal_mix_echo_437b7f:
        mov bp, ds
        mov es, bp
        {load} xor ebp, ebp
        mov bp, word ptr ds:[_gal_45ceb0]
        mov cl, byte ptr ds:[_gal_45cee7]
        and cl, 1
        mov ch, byte ptr ds:[_gal_45cee7]
        and ch, 2
        shr ch, 1
        inc ch
        {load} add cl, ch
        shl ebp, cl
        {load} mov ecx, ebp
        mov eax, dword ptr ds:[_gal_45ceb4]
        shr ecx, 2
        mov edi, dword ptr ds:[_gal_p_45ceb8]
        cld
        rep stosd
        {load} adc ecx, ecx
        rep
        stosw
        {load} mov ecx, ebp
        {load} xor eax, eax
        shr ecx, 2
        mov edi, dword ptr ds:[_gal_p_45ceb8]
        add edi, 0x4000
        cld
        rep stosd
        {load} adc ecx, ecx
        rep
        stosw
        call _gal_unconvert_437fa5
        push word ptr ds:[_gal_45cea4]
        push dword ptr ds:[_gal_p_45ceb8]
        mov ax, word ptr ds:[_gal_45ceb0]
        mov word ptr ds:[_gal_45ceb2], ax
L1_7b7f:
        mov ax, word ptr ds:[_gal_45cea4]
        {load} xor ebx, ebx
        mov bl, byte ptr ds:[_gal_loaded_45ce57]
        add bl, byte ptr ds:[_gal_sfx_45ce58]
        dec ebx
        shl ebx, 4
        lea ebx, [ebx+ebx*4]
        test ax, ax
        jne L2_7b7f
        mov ax, word ptr ds:[_gal_45cea6]
        mov word ptr ds:[_gal_45cea4], ax
L2_7b7f:
        sub word ptr ds:[_gal_45ceb2], ax
        jns L3_7b7f
        add ax, word ptr ds:[_gal_45ceb2]
        mov word ptr ds:[_gal_45ceb2], 0
L3_7b7f:
        sub word ptr ds:[_gal_45cea4], ax
        and eax, 0xffff
L4_7b7f:
        push eax
        mov edi, dword ptr ds:[_gal_p_45ceb8]
        mov ecx, dword ptr ds:[_gal_p_45cec8]
        cmp byte ptr [ecx], 0xc3
        je L5_7b7f
        add edi, 0x4000
L5_7b7f:
        cmp byte ptr [_gal_channels_45b2fc+0x39+ebx], 0
        je L15_7b7f
        cmp dword ptr [_gal_channels_45b2fc+0x4c+ebx], 0
        je L15_7b7f
        push eax
        {load} xor edx, edx
        mov eax, dword ptr [_gal_channels_45b2fc+0xc+ebx]
        test byte ptr [_gal_channels_45b2fc+0x24+ebx], 16
        je L6_7b7f
        sub eax, dword ptr [_gal_channels_45b2fc+8+ebx]
        add eax, dword ptr [_gal_channels_45b2fc+0xc+ebx]
L6_7b7f:
        sub eax, dword ptr [_gal_channels_45b2fc+16+ebx]
        js L14_7b7f
        shld edx, eax, 8
        shl eax, 8
        mov ch, byte ptr [_gal_channels_45b2fc+0x18+ebx]
        mov cl, byte ptr [_gal_channels_45b2fc+0x17+ebx]
        and ecx, 0xffff
        je L7_7b7f
        div ecx
        inc eax
        cmp eax, dword ptr [esp]
        jb L8_7b7f
L7_7b7f:
        mov eax, dword ptr [esp]
L8_7b7f:
        shl eax, 16
        mov ecx, dword ptr ds:[_gal_p_45ced0]
        {load} mov edx, eax
        mov dl, byte ptr [_gal_channels_45b2fc+0x17+ebx]
        mov dh, byte ptr [_gal_channels_45b2fc+0x15+ebx]
        mov esi, dword ptr [_gal_channels_45b2fc+16+ebx]
        movzx ebp, byte ptr [_gal_channels_45b2fc+0x18+ebx]
        push ebx
        push edx
        push esi
        {load} xor eax, eax
        mov ah, byte ptr [_gal_channels_45b2fc+0x35+ebx]
        mov al, byte ptr [_gal_channels_45b2fc+0x1a+ebx]
        mov ah, byte ptr [ecx+eax*4+2]
        mov al, byte ptr [_gal_channels_45b2fc+0x3d+ebx]
        mov ah, byte ptr [ecx+eax*4+2]
        mov al, byte ptr [_gal_channels_45b2fc+0x4b+ebx]
        mov ah, byte ptr [ecx+eax*4+2]
        and ah, byte ptr [_gal_channels_45b2fc+0x39+ebx]
        and ah, byte ptr [_gal_channels_45b2fc+0x3a+ebx]
        je L12_7b7f
        mov al, byte ptr [_gal_channels_45b2fc+0x19+ebx]
        mov byte ptr ds:[_gal_45ce9f], al
        test byte ptr [_gal_channels_45b2fc+0x24+ebx], 4
        je L9_7b7f
        or eax, 0x80000000
L9_7b7f:
        {load} mov bh, ah
        {load} mov bl, ah
        and al, 0x7f
        mul ah
        shr ax, 6
        {load} sub bl, al
        shr eax, 0x1f
        {load} sub bh, bl
        {load} mov cl, bl
        {load} sub cl, bh
        movsx ecx, cl
        shl ecx, 10
        add ecx, dword ptr ds:[_gal_p_45ced0]
        test byte ptr ds:[_gal_45ce9f], 128
        je L10_7b7f
        or al, 4
L10_7b7f:
        test byte ptr ds:[_gal_45cee7], 4
        je L11_7b7f
        test ebp, ebp
        jne L11_7b7f
        cmp dl, 0xb5
        ja L11_7b7f
        or al, 2
L11_7b7f:
        call dword ptr ds:[_gal_p_45cec0]
L12_7b7f:
        pop esi
        pop edx
        pop ebx
        {load} mov ecx, ebp
        shl ecx, 8
        {load} mov cl, dl
        {load} mov ebp, edx
        shr ebp, 16
        imul ecx, ebp
        {load} mov dl, cl
        shr ecx, 8
        {load} add dh, dl
        {load} adc esi, ecx
        mov dword ptr [_gal_channels_45b2fc+16+ebx], esi
        mov byte ptr [_gal_channels_45b2fc+0x15+ebx], dh
        sub esi, dword ptr [_gal_channels_45b2fc+0xc+ebx]
        js L14_7b7f
        mov byte ptr [_gal_channels_45b2fc+0x39+ebx], 0
        test byte ptr [_gal_channels_45b2fc+0x24+ebx], 8
        je L14_7b7f
        test byte ptr [_gal_channels_45b2fc+0x24+ebx], 16
        je L13_7b7f
        mov ecx, dword ptr [_gal_channels_45b2fc+0xc+ebx]
        sub ecx, dword ptr [_gal_channels_45b2fc+8+ebx]
        {load} add esi, ecx
        shl ecx, 1
        {load} cmp esi, ecx
        jb L13_7b7f
        {load} sub esi, ecx
L13_7b7f:
        add esi, dword ptr [_gal_channels_45b2fc+8+ebx]
        mov dword ptr [_gal_channels_45b2fc+16+ebx], esi
        mov byte ptr [_gal_channels_45b2fc+0x39+ebx], 255
L14_7b7f:
        pop eax
        shr edx, 16
        {load} sub eax, edx
        jne L5_7b7f
L15_7b7f:
        pop eax
        sub ebx, 80
        jns L4_7b7f
        mov cl, byte ptr ds:[_gal_45cee7]
        and cl, 1
        mov ch, byte ptr ds:[_gal_45cee7]
        and ch, 2
        shr ch, 1
        inc ch
        {load} add cl, ch
        shl eax, cl
        add dword ptr ds:[_gal_p_45ceb8], eax
        cmp word ptr ds:[_gal_45ceb2], 0
        jne L1_7b7f
        pop dword ptr ds:[_gal_p_45ceb8]
        pop word ptr ds:[_gal_45cea4]
        ret

/* 0x4383a0: set the rate of the output, 4000 to 48000; not while it runs. Here because of a long jump */
        .globl _galaxy_4383a0
_galaxy_4383a0:
        enter 0, 0
        pushad
        mov edx, dword ptr [ebp+8]
        mov eax, 5
        cmp byte ptr ds:[_gal_on_45ce9b], 1
        je.d32 L3_83a0
        mov eax, 16
        cmp edx, 0xbb80
        ja L3_83a0
        cmp edx, 0xfa0
        jb L3_83a0
        {load} mov eax, edx
        mov dword ptr ds:[_gal_rate_45cea0], eax
        test byte ptr ds:[_gal_45ce9e], 2
        jne L1_83a0
        {load} xor edx, edx
        imul eax, dword ptr ds:[_gal_rate_45cea0], 60
        movzx ebx, byte ptr ds:[_gal_45ce06]
        movzx ebp, byte ptr ds:[_gal_45ce07]
        imul ebp, ebx
        div ebp
        mov word ptr ds:[_gal_45cea6], ax
        jmp L2_83a0
L1_83a0:
        {load} xor edx, edx
        mov ebx, 50
        div bx
        mov word ptr ds:[_gal_45ceb0], ax
        mov eax, dword ptr ds:[_gal_rate_45cea0]
        lea eax, [eax+eax*4]
        movzx ebx, byte ptr ds:[_gal_45ce06]
        shld edx, eax, 16
        shl ebx, 1
        div bx
        mov word ptr ds:[_gal_45cea6], ax
L2_83a0:
        mov eax, 0
L3_83a0:
        mov dword ptr [esp+0x1c], eax
        popad
        leave
        ret

/* 0x4386f3: forget the music: its channels and all settings as at the start. Here because of mov es */
        .globl _galaxy_4386f3
_galaxy_4386f3:
        push ds
        push es
        pushad
        mov eax, 2
        cmp byte ptr ds:[_gal_45ce9c], 1
        je L2_86f3
        cld
        mov ax, ds
        mov es, ax
        {load} xor eax, eax
        {load} xor ebx, ebx
        mov bl, byte ptr ds:[_gal_sfx_45ce58]
        shl ebx, 4
        lea ebx, [ebx+ebx*4]
        mov dl, 64
        sub dl, byte ptr ds:[_gal_sfx_45ce58]
L1_86f3:
        mov ecx, 80
        lea edi, [_gal_channels_45b2fc+ebx]
        rep stosb
        mov byte ptr [_gal_channels_45b2fc+0x25+ebx], 128
        mov byte ptr [_gal_channels_45b2fc+0x38+ebx], 0x7f
        add ebx, 80
        dec dl
        jne L1_86f3
        mov byte ptr ds:[_gal_volume_45ce4f], 128
        mov byte ptr ds:[_gal_45ce04], 255
        mov byte ptr ds:[_gal_45ce05], 0
        mov byte ptr ds:[_gal_45ce08], 255
        mov byte ptr ds:[_gal_speed_45ce99], 6
        mov byte ptr ds:[_gal_tempo_45ce9a], 0x7d
        mov byte ptr ds:[_gal_45ce07], 6
        mov byte ptr ds:[_gal_45ce06], 0x7d
        mov byte ptr ds:[_gal_45ce0b], 1
        mov byte ptr ds:[_gal_45ce0c], 1
        mov word ptr ds:[_gal_45cea8], 0x716
        mov word ptr ds:[_gal_45ceaa], 0x3580
        mov byte ptr ds:[_gal_last_45ce4d], 0
        mov byte ptr ds:[_gal_45ce9d], 1
        mov byte ptr ds:[_gal_45ce9e], 0
        mov eax, 0
L2_86f3:
        mov dword ptr [esp+0x1c], eax
        popad
        pop es
        pop ds
        ret

/* 0x43843d: look for MMX, and all variables of the library as at the start. Here because of mov es and cpuid */
        .globl _galaxy_43843d
_galaxy_43843d:
        push ds
        push es
        pushad
        mov eax, 5
        cmp byte ptr ds:[_gal_on_45ce9b], 1
        je L3_843d
        mov byte ptr ds:[_gal_45cee6], 0
        pushfd
        pop ebx
        {load} mov eax, ebx
        xor eax, 0x200000
        push eax
        popfd
        pushfd
        pop eax
        {load} xor eax, ebx
        je L1_843d
        mov eax, 1
        cpuid
        test edx, 0x800000
        je L1_843d
        mov byte ptr ds:[_gal_45cee6], 1
        mov dword ptr ds:[_gal_mmx_text_44f205], 0x21584d4d
L1_843d:
        mov word ptr ds:[_gal_45cee4], ds
        mov byte ptr ds:[_gal_card_45b2d0], 0
        mov byte ptr ds:[_gal_card_45b2d0+1], 7
        mov word ptr ds:[_gal_card_45b2d0+2], 0
        mov byte ptr ds:[_gal_card_45b2d0+4], 255
        mov byte ptr ds:[_gal_card_45b2d0+5], 0
        mov word ptr ds:[_gal_card_45b2d0+6], 0
        mov dword ptr ds:[_gal_card_45b2d0+8], 0
        mov ax, ds
        mov es, ax
        {load} xor eax, eax
        mov ecx, offset _gal_45ceb4
        mov edi, offset _gal_channels_45b2fc
        {load} sub ecx, edi
        shr ecx, 2
        rep stosd
        {load} xor ebx, ebx
        mov ecx, 64
L2_843d:
        mov byte ptr [_gal_channels_45b2fc+0x25+ebx], 128
        mov byte ptr [_gal_channels_45b2fc+0x38+ebx], 0x7f
        add ebx, 80
        loop L2_843d
        mov byte ptr ds:[_gal_45ce4e], 128
        mov byte ptr ds:[_gal_volume_45ce4f], 128
        mov byte ptr ds:[_gal_volume_45ce52], 128
        mov byte ptr ds:[_gal_45ce55], 128
        mov byte ptr ds:[_gal_45ce04], 255
        mov byte ptr ds:[_gal_45ce08], 255
        mov byte ptr ds:[_gal_speed_45ce99], 0x30
        mov byte ptr ds:[_gal_tempo_45ce9a], 0x78
        mov byte ptr ds:[_gal_45ce9d], 1
        mov byte ptr ds:[_gal_45ce07], 0x30
        mov byte ptr ds:[_gal_45ce06], 0x78
        mov byte ptr ds:[_gal_45ce0b], 1
        mov byte ptr ds:[_gal_45ce0c], 1
        mov word ptr ds:[_gal_rate_45cea0], 0x5622
        mov word ptr ds:[_gal_45cea6], 0xe5
        mov word ptr ds:[_gal_45ceb0], 0xe5
        mov word ptr ds:[_gal_45cea8], 0x716
        mov word ptr ds:[_gal_45ceaa], 0x3580
        mov dword ptr ds:[_gal_busy_45b2c4], 0
        mov dword ptr ds:[_gal_callback_45cef4], offset _gal_no_callback_438ed3
        mov eax, 0
L3_843d:
        mov dword ptr [esp+0x1c], eax
        popad
        pop es
        pop ds
        ret

/* 0x438edc: which processor: 3, 4, or what cpuid says. Here because of cpuid */
        .globl _cpu_id
_cpu_id:
        pushad
        {load} mov ebx, esp
        and esp, 0xfffffffc
        pushfd
        pop eax
        {load} mov ecx, eax
        xor eax, 0x40000
        push eax
        popfd
        pushfd
        pop eax
        {load} xor eax, ecx
        mov byte ptr ss:[_gal_cpu_44f2da], 3
        {load} mov esp, ebx
        je L1_8edc
        and esp, 0xfffffffc
        push ecx
        popfd
        {load} mov esp, ebx
        mov byte ptr ss:[_gal_cpu_44f2da], 4
        {load} mov eax, ecx
        xor eax, 0x200000
        push eax
        popfd
        pushfd
        pop eax
        {load} xor eax, ecx
        je L1_8edc
        mov byte ptr ss:[_gal_cpu_44f2dc], 1
        {load} xor eax, eax
        cpuid
        mov dword ptr ss:[_gal_cpu_44f2e0], ebx
        mov dword ptr ss:[_gal_cpu_44f2e4], edx
        mov dword ptr ss:[_gal_cpu_44f2e8], ecx
        cmp eax, 1
        jl L1_8edc
        mov eax, 1
        cpuid
        mov byte ptr ss:[_gal_cpu_44f2dd], al
        and byte ptr ss:[_gal_cpu_44f2dd], 0xf
        shr al, 4
        mov byte ptr ss:[_gal_cpu_44f2de], al
        and ax, 0xf00
        mov byte ptr ss:[_gal_cpu_44f2da], ah
        mov dword ptr ss:[_gal_cpu_44f2f0], edx
L1_8edc:
        popad
        ret

/* 0x438ff4: void f(Clock *): read the clock of the processor. No caller. Here because of rdtsc */
        .globl _gal_clock_start_438ff4
_gal_clock_start_438ff4:
        push ebp
        {load} mov ebp, esp
        push eax
        push edx
        push edi
        mov edi, dword ptr [ebp+8]
        cmp byte ptr ss:[_gal_cpu_44f2da], 5
        jb L1_8ff4
        rdtsc
        mov dword ptr [edi], eax
        mov dword ptr [edi+4], edx
L1_8ff4:
        pop edi
        pop edx
        pop eax
        {load} mov esp, ebp
        pop ebp
        ret

/* 0x439015: void f(Clock *): add the time since the start. No caller. Here because of rdtsc */
        .globl _gal_clock_stop_439015
_gal_clock_stop_439015:
        push ebp
        {load} mov ebp, esp
        push eax
        push edx
        push edi
        mov edi, dword ptr [ebp+8]
        cmp byte ptr ss:[_gal_cpu_44f2da], 5
        jb L1_9015
        rdtsc
        sub eax, dword ptr [edi]
        sbb edx, dword ptr [edi+4]
        inc dword ptr [edi+16]
        add dword ptr [edi+8], eax
        adc dword ptr [edi+0xc], edx
L1_9015:
        pop edi
        pop edx
        pop eax
        {load} mov esp, ebp
        pop ebp
        ret

        .set PAN_MIDDLE, 32     # here and not above: a constant that is not known yet gets the 16 bits it has in the original
