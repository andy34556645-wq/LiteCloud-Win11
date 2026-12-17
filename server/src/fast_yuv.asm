; Windows x64 NASM primitive: void rgba_to_luma(const uint8_t* src, uint8_t* dst, size_t pixels)
; ABI: RCX=src, RDX=dst, R8=pixel count. This scalar helper is not a video encoder.
global rgba_to_luma
section .text
rgba_to_luma:
    xor r9d, r9d
.loop:
    cmp r9, r8
    jae .done
    mov r10, r9
    shl r10, 2
    movzx eax, byte [rcx + r10]
    imul eax, eax, 77
    movzx r11d, byte [rcx + r10 + 1]
    imul r11d, r11d, 150
    add eax, r11d
    movzx r11d, byte [rcx + r10 + 2]
    imul r11d, r11d, 29
    add eax, r11d
    shr eax, 8
    mov [rdx + r9], al
    inc r9
    jmp .loop
.done:
    ret
