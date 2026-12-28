/* Pure ARM64 Linux executable — zero C, zero libc, zero crt1.o! */
.section .rodata
msg:
    .ascii "Hello from pure ARM64 assembly!\n"
    .equ msg_len, . - msg          /* '.' = current offset; subtracts start of msg! */

.section .text
.global _start
_start:
    /* write(fd=1, buf=msg, len=msg_len) */
    mov  x0, #1                    /* x0 = stdout (1) */
    adrp x1, msg                   /* x1 = 4 KiB page containing msg */
    add  x1, x1, :lo12:msg         /* x1 += offset of msg within that 4 KiB page */
    mov  x2, #msg_len              /* x2 = byte count */
    mov  x8, #64                   /* x8 = SYS_write (64) */
    svc  #0                        /* trap EL0 -> EL1! */

    /* exit_group(code=7) */
    mov  x0, #7                    /* x0 = exit status 7 */
    mov  x8, #94                   /* x8 = SYS_exit_group (94) */
    svc  #0                        /* trap EL0 -> EL1 (never returns!) */

