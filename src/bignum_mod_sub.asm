; @file bignum_mod_sub.asm
; @brief Optimized x86-64 modular subtraction for fixed-capacity bignum_t.
; @details Computes (a - b) mod modulus with transactional publication.

BITS 64
section .text
BIGNUM_CAPACITY equ 32
BIGNUM_LEN_OFFSET equ BIGNUM_CAPACITY * 8
RESULT_PTR equ -8
A_PTR equ -16
B_PTR equ -24
M_PTR equ -32
A_LEN equ -40
B_LEN equ -48
M_LEN equ -56
C_LEN equ -64
CANDIDATE_BASE equ -80
CANDIDATE_SIZE equ (BIGNUM_CAPACITY + 1) * 8
CANDIDATE equ CANDIDATE_BASE - CANDIDATE_SIZE
; Round the derived frame size up to a 16-byte System V stack boundary.
FRAME_SIZE equ ((-CANDIDATE + 15) / 16) * 16
ERROR_NULL equ -1
ERROR_LENGTH equ -2
ERROR_MOD_ZERO equ -3
ERROR_RANGE equ -4

global bignum_mod_sub
bignum_mod_sub:
    push    rbp
    mov     rbp, rsp
    sub     rsp, FRAME_SIZE
    mov     [rbp + RESULT_PTR], rdi
    mov     [rbp + A_PTR], rsi
    mov     [rbp + B_PTR], rdx
    mov     [rbp + M_PTR], rcx
    test    rdi, rdi
    jz      .error_null
    test    rsi, rsi
    jz      .error_null
    test    rdx, rdx
    jz      .error_null
    test    rcx, rcx
    jz      .error_null

    mov     r8, [rsi + BIGNUM_LEN_OFFSET]
    cmp     r8, BIGNUM_CAPACITY
    ja      .error_length
    mov     r9, r8
    test    r9, r9
    jz      .a_done
.trim_a:
    dec     r9
    cmp     qword [rsi + r9*8], 0
    jne     .a_top_nonzero
    test    r9, r9
    jnz     .trim_a
    xor     r9d, r9d
    jmp     .a_done
.a_top_nonzero:
    inc     r9
.a_done:
    mov     [rbp + A_LEN], r9

    mov     r8, [rdx + BIGNUM_LEN_OFFSET]
    cmp     r8, BIGNUM_CAPACITY
    ja      .error_length
    mov     r9, r8
    test    r9, r9
    jz      .b_done
.trim_b:
    dec     r9
    cmp     qword [rdx + r9*8], 0
    jne     .b_top_nonzero
    test    r9, r9
    jnz     .trim_b
    xor     r9d, r9d
    jmp     .b_done
.b_top_nonzero:
    inc     r9
.b_done:
    mov     [rbp + B_LEN], r9

    mov     r8, [rcx + BIGNUM_LEN_OFFSET]
    cmp     r8, BIGNUM_CAPACITY
    ja      .error_length
    mov     r9, r8
    test    r9, r9
    jz      .error_mod_zero
.trim_m:
    dec     r9
    cmp     qword [rcx + r9*8], 0
    jne     .m_top_nonzero
    test    r9, r9
    jnz     .trim_m
    jmp     .error_mod_zero
.m_top_nonzero:
    inc     r9
.m_done:
    mov     [rbp + M_LEN], r9

    ; Verify a < modulus by length and most-significant-word comparison.
    mov     r8, [rbp + A_LEN]
    mov     r9, [rbp + M_LEN]
    cmp     r8, r9
    ja      .error_range
    jb      .check_b_range
    mov     r10, r8
.compare_a:
    test    r10, r10
    jz      .check_b_range
    dec     r10
    mov     rax, [rsi + r10*8]
    cmp     rax, [rcx + r10*8]
    ja      .error_range
    jb      .check_b_range
    ; Equality after the final word means a == modulus and is invalid.
    test    r10, r10
    jz      .error_range
    jmp     .compare_a

.check_b_range:
    mov     r8, [rbp + B_LEN]
    mov     r9, [rbp + M_LEN]
    cmp     r8, r9
    ja      .error_range
    jb      .zero_candidate
    mov     r10, r8
.compare_b:
    test    r10, r10
    jz      .zero_candidate
    dec     r10
    mov     rax, [rdx + r10*8]
    cmp     rax, [rcx + r10*8]
    ja      .error_range
    jb      .zero_candidate
    ; Equality after the final word means b == modulus and is invalid.
    test    r10, r10
    jz      .error_range
    jmp     .compare_b

.zero_candidate:
    lea     rdi, [rbp + CANDIDATE]
    xor     eax, eax
    xor     r10d, r10d
.zero_loop:
    mov     [rdi + r10*8], rax
    inc     r10
    cmp     r10, BIGNUM_CAPACITY + 1
    jb      .zero_loop

    ; Compare a and b to choose a-b or modulus-b+a.
    mov     r8, [rbp + A_LEN]
    mov     r9, [rbp + B_LEN]
    cmp     r8, r9
    ja      .direct_setup
    jb      .wrapped_setup
    mov     r10, r8
.compare_ab:
    test    r10, r10
    jz      .direct_setup
    dec     r10
    mov     rax, [rsi + r10*8]
    cmp     rax, [rdx + r10*8]
    ja      .direct_setup
    jb      .wrapped_setup
    jmp     .compare_ab

.direct_setup:
    mov     r8, [rbp + A_LEN]
    mov     [rbp + C_LEN], r8
    lea     rdi, [rbp + CANDIDATE]
    xor     r10d, r10d
.copy_a:
    cmp     r10, r8
    jae     .direct_sub_setup
    mov     rax, [rsi + r10*8]
    mov     [rdi + r10*8], rax
    inc     r10
    jmp     .copy_a
.direct_sub_setup:
    xor     r10d, r10d
    xor     r11d, r11d
.direct_sub:
    mov     rax, [rdi + r10*8]
    xor     r9d, r9d
    cmp     r10, [rbp + B_LEN]
    jae     .direct_no_b
    mov     r9, [rdx + r10*8]
.direct_no_b:
    test    r11, r11
    jz      .direct_no_borrow
    stc
    jmp     .direct_borrow_ready
.direct_no_borrow:
    clc
.direct_borrow_ready:
    sbb     rax, r9
    setc    r11b
    movzx   r11, r11b
    mov     [rdi + r10*8], rax
    inc     r10
    cmp     r10, r8
    jb      .direct_sub
    jmp     .normalize

.wrapped_setup:
    mov     r8, [rbp + M_LEN]
    mov     [rbp + C_LEN], r8
    lea     rdi, [rbp + CANDIDATE]
    xor     r10d, r10d
.copy_m:
    cmp     r10, r8
    jae     .wrapped_sub_setup
    mov     rax, [rcx + r10*8]
    mov     [rdi + r10*8], rax
    inc     r10
    jmp     .copy_m
.wrapped_sub_setup:
    xor     r10d, r10d
    xor     r11d, r11d
.wrapped_sub:
    test    r11, r11
    jz      .wrapped_no_borrow
    stc
    jmp     .wrapped_borrow_ready
.wrapped_no_borrow:
    clc
.wrapped_borrow_ready:
    mov     rax, [rdi + r10*8]
    mov     r9, [rdx + r10*8]
    sbb     rax, r9
    setc    r11b
    movzx   r11, r11b
    mov     [rdi + r10*8], rax
    inc     r10
    cmp     r10, r8
    jb      .wrapped_sub
    ; Add a to modulus-b with ADC. INC and DEC preserve CF, so the
    ; arithmetic carry survives loop control without setc/or bookkeeping.
    mov     r8, [rbp + A_LEN]
    xor     r10d, r10d
    clc
    test    r8, r8
    jz      .wrapped_add_done
.wrapped_add:
    mov     rax, [rdi + r10*8]
    adc     rax, [rsi + r10*8]
    mov     [rdi + r10*8], rax
    inc     r10
    dec     r8
    jnz     .wrapped_add
.wrapped_add_done:
    jnc     .normalize
    mov     r10, [rbp + A_LEN]
.propagate:
    cmp     r10, [rbp + C_LEN]
    jae     .normalize
    mov     rax, [rdi + r10*8]
    add     rax, 1
    mov     [rdi + r10*8], rax
    jnc     .normalize
    inc     r10
    jmp     .propagate

.normalize:
    lea     rdi, [rbp + CANDIDATE]
    mov     r8, [rbp + C_LEN]
.trim_c:
    test    r8, r8
    jz      .publish
    cmp     qword [rdi + r8*8 - 8], 0
    jne     .publish
    dec     r8
    jmp     .trim_c
.publish:
    mov     [rbp + C_LEN], r8
    mov     rdi, [rbp + RESULT_PTR]
    lea     rsi, [rbp + CANDIDATE]
    xor     r10d, r10d
.copy_result:
    mov     rax, [rsi + r10*8]
    mov     [rdi + r10*8], rax
    inc     r10
    cmp     r10, BIGNUM_CAPACITY
    jb      .copy_result
    mov     rax, [rbp + C_LEN]
    mov     [rdi + BIGNUM_LEN_OFFSET], rax
    xor     eax, eax
    leave
    ret

.error_null:
    mov     rax, ERROR_NULL
    leave
    ret
.error_length:
    mov     rax, ERROR_LENGTH
    leave
    ret
.error_mod_zero:
    mov     rax, ERROR_MOD_ZERO
    leave
    ret
.error_range:
    mov     rax, ERROR_RANGE
    leave
    ret

section .note.GNU-stack noalloc noexec nowrite progbits
