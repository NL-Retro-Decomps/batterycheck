/* One routine of the original's assembler file; the other eight are in unpack.c. GNU assembler, Intel syntax.
 *
 * Here and not in __asm because of the size of two jumps. The original's assembler made each jump long and shortened it only when the
 * distance fitted before the jump itself had become shorter: STRONGLY SUPPORTED, that rule gives the size of all 176 jumps of the nine
 * routines, and the usual rule is wrong for these two. `.d32` asks for the long form. `{load}` picks, for register to register, the same one
 * of two equal encodings as the original. */
        .intel_syntax noprefix
        .text

/* 0x41b9f3: as picture_unpack_holes, then 4 bits of every pixel with 4 bits of the next one above them; no caller
 *
 * void picture_unpack_nibbles(const void *pic, void *dst) */
        .globl _picture_unpack_nibbles
_picture_unpack_nibbles:
        push ebp
        {load} mov ebp, esp
        pushad
        mov esi, [ebp+8]
        mov edi, [ebp+12]
        mov eax, [esi]
        add esi, 4
        {load} mov ebx, eax
        shr eax, 16
        and ebx, 0x7fff
        mov dword ptr ss:[_unpack_lines_44b7f4], eax
        mov dword ptr ss:[_unpack_width_44b7f8], ebx
        {load} xor ecx, ecx
L1:
        mov cl, [esi]
        inc esi
        test cl, cl
        jns.d32 L5
        and ecx, 127
        je L4
        {load} sub ebx, ecx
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
        {load} add edi, ebx
        mov ebx, dword ptr ss:[_unpack_width_44b7f8]
        dec dword ptr ss:[_unpack_lines_44b7f4]
        jne.d32 L1
        jmp L6
L5:
        {load} sub ebx, ecx
        {load} add edi, ecx
        jmp L1
L6:
        sub edi, [ebp+12]
        {load} xor ebx, ebx
        {load} mov ecx, edi
        mov edi, [ebp+12]
        shr ecx, 2
L7:
        mov eax, [edi]
        mov ebx, [edi+1]
        and eax, 0xf0f0f0f
        and ebx, 0xf0f0f0f
        shl ebx, 4
        {load} add eax, ebx
        mov [edi], eax
        add edi, 4
        dec ecx
        jns L7
        popad
        {load} mov esp, ebp
        pop ebp
        ret
