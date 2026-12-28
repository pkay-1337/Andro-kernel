	.file	"my_ls.c"
                                        // Start of file scope inline assembly
	.globl	_start
_start:
	mov	x0, sp
	b	_minilib_c_start
                                        // End of file scope inline assembly
	.text
	.globl	app_main                        // -- Begin function app_main
	.p2align	2
	.type	app_main,@function
app_main:                               // @app_main
// %bb.0:
	stp	x29, x30, [sp, #-32]!           // 16-byte Folded Spill
	str	x28, [sp, #16]                  // 8-byte Spill
	mov	x29, sp
	sub	sp, sp, #1, lsl #12             // =4096
	sub	sp, sp, #96
	adrp	x8, :got:__stack_chk_guard
	ldr	x8, [x8, :got_lo12:__stack_chk_guard]
	ldr	x8, [x8]
	stur	x8, [x29, #-8]
	str	w0, [sp, #80]
	str	x1, [sp, #72]
	str	x2, [sp, #64]
	ldr	w8, [sp, #80]
	subs	w8, w8, #1
	b.gt	.LBB0_1
	b	.LBB0_2
.LBB0_1:
	ldr	x8, [sp, #72]
	ldr	x8, [x8, #8]
	str	x8, [sp, #16]                   // 8-byte Spill
	b	.LBB0_3
.LBB0_2:
	adrp	x8, .L.str
	add	x8, x8, :lo12:.L.str
	str	x8, [sp, #16]                   // 8-byte Spill
	b	.LBB0_3
.LBB0_3:
	ldr	x8, [sp, #16]                   // 8-byte Reload
	str	x8, [sp, #56]
	ldr	x1, [sp, #56]
	mov	w0, #-100                       // =0xffffff9c
	mov	w2, #16384                      // =0x4000
	mov	w3, wzr
	bl	m_openat
	mov	w8, w0
	str	w8, [sp, #52]
	ldr	w8, [sp, #52]
	tbnz	w8, #31, .LBB0_4
	b	.LBB0_5
.LBB0_4:
	mov	w0, #2                          // =0x2
	adrp	x1, .L.str.1
	add	x1, x1, :lo12:.L.str.1
	bl	m_printf
	mov	w8, #1                          // =0x1
	str	w8, [sp, #84]
	b	.LBB0_18
.LBB0_5:
	b	.LBB0_6
.LBB0_6:                                // =>This Loop Header: Depth=1
                                        //     Child Loop BB0_8 Depth 2
	ldr	w0, [sp, #52]
	add	x1, sp, #88
	mov	x2, #4096                       // =0x1000
	bl	m_getdents64
	str	x0, [sp, #40]
	subs	x8, x0, #0
	b.gt	.LBB0_7
	b	.LBB0_17
.LBB0_7:                                //   in Loop: Header=BB0_6 Depth=1
	str	xzr, [sp, #32]
	b	.LBB0_8
.LBB0_8:                                //   Parent Loop BB0_6 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldr	x8, [sp, #32]
	ldr	x9, [sp, #40]
	subs	x8, x8, x9
	b.lt	.LBB0_9
	b	.LBB0_16
.LBB0_9:                                //   in Loop: Header=BB0_8 Depth=2
	ldr	x9, [sp, #32]
	add	x8, sp, #88
	add	x8, x8, x9
	str	x8, [sp, #24]
	ldr	x8, [sp, #24]
	ldrb	w8, [x8, #18]
	subs	w8, w8, #4
	b.eq	.LBB0_10
	b	.LBB0_11
.LBB0_10:                               //   in Loop: Header=BB0_8 Depth=2
	ldr	x8, [sp, #24]
	add	x2, x8, #19
	mov	w0, #1                          // =0x1
	adrp	x1, .L.str.2
	add	x1, x1, :lo12:.L.str.2
	bl	m_printf
	b	.LBB0_15
.LBB0_11:                               //   in Loop: Header=BB0_8 Depth=2
	ldr	x8, [sp, #24]
	ldrb	w8, [x8, #18]
	subs	w8, w8, #10
	b.eq	.LBB0_12
	b	.LBB0_13
.LBB0_12:                               //   in Loop: Header=BB0_8 Depth=2
	ldr	x8, [sp, #24]
	add	x2, x8, #19
	mov	w0, #1                          // =0x1
	adrp	x1, .L.str.3
	add	x1, x1, :lo12:.L.str.3
	bl	m_printf
	b	.LBB0_14
.LBB0_13:                               //   in Loop: Header=BB0_8 Depth=2
	ldr	x8, [sp, #24]
	add	x2, x8, #19
	mov	w0, #1                          // =0x1
	adrp	x1, .L.str.4
	add	x1, x1, :lo12:.L.str.4
	bl	m_printf
	b	.LBB0_14
.LBB0_14:                               //   in Loop: Header=BB0_8 Depth=2
	b	.LBB0_15
.LBB0_15:                               //   in Loop: Header=BB0_8 Depth=2
	ldr	x8, [sp, #24]
	ldrh	w8, [x8, #16]
	mov	w9, w8
	ldr	x8, [sp, #32]
	add	x8, x8, x9
	str	x8, [sp, #32]
	b	.LBB0_8
.LBB0_16:                               //   in Loop: Header=BB0_6 Depth=1
	b	.LBB0_6
.LBB0_17:
	mov	w0, #1                          // =0x1
	adrp	x1, .L.str.5
	add	x1, x1, :lo12:.L.str.5
	bl	m_printf
	ldr	w0, [sp, #52]
	bl	m_close
	str	wzr, [sp, #84]
	b	.LBB0_18
.LBB0_18:
	ldr	w8, [sp, #84]
	str	w8, [sp, #12]                   // 4-byte Spill
	ldur	x9, [x29, #-8]
	adrp	x8, :got:__stack_chk_guard
	ldr	x8, [x8, :got_lo12:__stack_chk_guard]
	ldr	x8, [x8]
	subs	x8, x8, x9
	b.ne	.LBB0_19
	b	.LBB0_20
.LBB0_19:
	bl	__stack_chk_fail
.LBB0_20:
	ldr	w0, [sp, #12]                   // 4-byte Reload
	add	sp, sp, #1, lsl #12             // =4096
	add	sp, sp, #96
	ldr	x28, [sp, #16]                  // 8-byte Reload
	ldp	x29, x30, [sp], #32             // 16-byte Folded Reload
	ret
.Lfunc_end0:
	.size	app_main, .Lfunc_end0-app_main
                                        // -- End function
	.p2align	2                               // -- Begin function m_openat
	.type	m_openat,@function
m_openat:                               // @m_openat
// %bb.0:
	sub	sp, sp, #48
	stp	x29, x30, [sp, #32]             // 16-byte Folded Spill
	add	x29, sp, #32
	stur	w0, [x29, #-4]
	str	x1, [sp, #16]
	str	w2, [sp, #12]
	str	w3, [sp, #8]
	ldursw	x1, [x29, #-4]
	ldr	x2, [sp, #16]
	ldrsw	x3, [sp, #12]
	ldr	w8, [sp, #8]
	mov	w4, w8
	mov	x0, #56                         // =0x38
	bl	sys4
	ldp	x29, x30, [sp, #32]             // 16-byte Folded Reload
	add	sp, sp, #48
	ret
.Lfunc_end1:
	.size	m_openat, .Lfunc_end1-m_openat
                                        // -- End function
	.p2align	2                               // -- Begin function m_printf
	.type	m_printf,@function
m_printf:                               // @m_printf
// %bb.0:
	stp	x29, x30, [sp, #-32]!           // 16-byte Folded Spill
	str	x28, [sp, #16]                  // 8-byte Spill
	mov	x29, sp
	sub	sp, sp, #592
	sub	x8, x29, #256
	stur	x2, [x29, #-128]
	stur	x3, [x29, #-120]
	stur	x4, [x29, #-112]
	stur	x5, [x29, #-104]
	stur	x6, [x29, #-96]
	stur	x7, [x29, #-88]
	stur	q0, [x29, #-256]
	stur	q1, [x29, #-240]
	str	q2, [x8, #32]
	str	q3, [x8, #48]
	str	q4, [x8, #64]
	str	q5, [x8, #80]
	str	q6, [x8, #96]
	str	q7, [x8, #112]
	adrp	x8, :got:__stack_chk_guard
	ldr	x8, [x8, :got_lo12:__stack_chk_guard]
	ldr	x8, [x8]
	stur	x8, [x29, #-8]
	str	w0, [sp, #332]
	str	x1, [sp, #320]
	sub	x9, x29, #72
	add	x8, x29, #32
	str	x8, [x9]
	sub	x8, x29, #80
	str	x8, [x9, #8]
	sub	x8, x29, #128
	str	x8, [x9, #16]
	mov	w8, #-48                        // =0xffffffd0
	str	w8, [x9, #24]
	mov	w8, #-128                       // =0xffffff80
	str	w8, [x9, #28]
	ldr	x8, [sp, #320]
	str	x8, [sp, #312]
	b	.LBB2_1
.LBB2_1:                                // =>This Loop Header: Depth=1
                                        //     Child Loop BB2_4 Depth 2
	ldr	x8, [sp, #312]
	ldrb	w8, [x8]
	uxtb	w8, w8
	cbnz	w8, .LBB2_2
	b	.LBB2_85
.LBB2_2:                                //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #312]
	ldrb	w8, [x8]
	subs	w8, w8, #37
	b.ne	.LBB2_3
	b	.LBB2_11
.LBB2_3:                                //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #312]
	str	x8, [sp, #304]
	b	.LBB2_4
.LBB2_4:                                //   Parent Loop BB2_1 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldr	x8, [sp, #312]
	ldrb	w8, [x8]
	mov	w9, wzr
	str	w9, [sp, #228]                  // 4-byte Spill
	cbnz	w8, .LBB2_5
	b	.LBB2_6
.LBB2_5:                                //   in Loop: Header=BB2_4 Depth=2
	ldr	x8, [sp, #312]
	ldrb	w8, [x8]
	subs	w8, w8, #37
	cset	w8, ne
	str	w8, [sp, #228]                  // 4-byte Spill
	b	.LBB2_6
.LBB2_6:                                //   in Loop: Header=BB2_4 Depth=2
	ldr	w8, [sp, #228]                  // 4-byte Reload
	tbnz	w8, #0, .LBB2_7
	b	.LBB2_8
.LBB2_7:                                //   in Loop: Header=BB2_4 Depth=2
	ldr	x8, [sp, #312]
	add	x8, x8, #1
	str	x8, [sp, #312]
	b	.LBB2_4
.LBB2_8:                                //   in Loop: Header=BB2_1 Depth=1
	ldr	w0, [sp, #332]
	ldr	x1, [sp, #304]
	ldr	x8, [sp, #312]
	ldr	x9, [sp, #304]
	subs	x2, x8, x9
	bl	m_write
	ldr	x8, [sp, #312]
	ldrb	w8, [x8]
	uxtb	w8, w8
	cbnz	w8, .LBB2_10
	b	.LBB2_9
.LBB2_9:
	b	.LBB2_85
.LBB2_10:                               //   in Loop: Header=BB2_1 Depth=1
	b	.LBB2_11
.LBB2_11:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #312]
	add	x8, x8, #1
	str	x8, [sp, #312]
	ldr	x8, [sp, #312]
	ldrb	w8, [x8]
	uxtb	w8, w8
	cbnz	w8, .LBB2_13
	b	.LBB2_12
.LBB2_12:
	b	.LBB2_85
.LBB2_13:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #312]
	ldrb	w8, [x8]
	subs	w8, w8, #37
	b.eq	.LBB2_14
	b	.LBB2_15
.LBB2_14:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	w0, [sp, #332]
	adrp	x1, .L.str.6
	add	x1, x1, :lo12:.L.str.6
	mov	x2, #1                          // =0x1
	bl	m_write
	b	.LBB2_83
.LBB2_15:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #312]
	ldrb	w8, [x8]
	subs	w8, w8, #99
	b.eq	.LBB2_16
	b	.LBB2_21
.LBB2_16:                               //   in Loop: Header=BB2_1 Depth=1
	ldursw	x8, [x29, #-48]
	str	x8, [sp, #216]                  // 8-byte Spill
	tbz	w8, #31, .LBB2_19
	b	.LBB2_17
.LBB2_17:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #216]                  // 8-byte Reload
	add	w8, w8, #8
	stur	w8, [x29, #-48]
	subs	w8, w8, #0
	b.le	.LBB2_18
	b	.LBB2_19
.LBB2_18:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x9, [sp, #216]                  // 8-byte Reload
	ldur	x8, [x29, #-64]
	add	x8, x8, x9
	str	x8, [sp, #208]                  // 8-byte Spill
	b	.LBB2_20
.LBB2_19:                               //   in Loop: Header=BB2_1 Depth=1
	ldur	x8, [x29, #-72]
	mov	x9, x8
	add	x9, x9, #8
	stur	x9, [x29, #-72]
	str	x8, [sp, #208]                  // 8-byte Spill
	b	.LBB2_20
.LBB2_20:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #208]                  // 8-byte Reload
	ldr	w8, [x8]
	sub	x1, x29, #73
	sturb	w8, [x29, #-73]
	ldr	w0, [sp, #332]
	mov	x2, #1                          // =0x1
	bl	m_write
	b	.LBB2_82
.LBB2_21:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #312]
	ldrb	w8, [x8]
	subs	w8, w8, #115
	b.eq	.LBB2_22
	b	.LBB2_30
.LBB2_22:                               //   in Loop: Header=BB2_1 Depth=1
	ldursw	x8, [x29, #-48]
	str	x8, [sp, #200]                  // 8-byte Spill
	tbz	w8, #31, .LBB2_25
	b	.LBB2_23
.LBB2_23:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #200]                  // 8-byte Reload
	add	w8, w8, #8
	stur	w8, [x29, #-48]
	subs	w8, w8, #0
	b.le	.LBB2_24
	b	.LBB2_25
.LBB2_24:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x9, [sp, #200]                  // 8-byte Reload
	ldur	x8, [x29, #-64]
	add	x8, x8, x9
	str	x8, [sp, #192]                  // 8-byte Spill
	b	.LBB2_26
.LBB2_25:                               //   in Loop: Header=BB2_1 Depth=1
	ldur	x8, [x29, #-72]
	mov	x9, x8
	add	x9, x9, #8
	stur	x9, [x29, #-72]
	str	x8, [sp, #192]                  // 8-byte Spill
	b	.LBB2_26
.LBB2_26:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #192]                  // 8-byte Reload
	ldr	x8, [x8]
	str	x8, [sp, #296]
	ldr	w8, [sp, #332]
	str	w8, [sp, #188]                  // 4-byte Spill
	ldr	x8, [sp, #296]
	cbnz	x8, .LBB2_27
	b	.LBB2_28
.LBB2_27:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #296]
	str	x8, [sp, #176]                  // 8-byte Spill
	b	.LBB2_29
.LBB2_28:                               //   in Loop: Header=BB2_1 Depth=1
	adrp	x8, .L.str.7
	add	x8, x8, :lo12:.L.str.7
	str	x8, [sp, #176]                  // 8-byte Spill
	b	.LBB2_29
.LBB2_29:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	w0, [sp, #188]                  // 4-byte Reload
	ldr	x1, [sp, #176]                  // 8-byte Reload
	bl	m_puts_fd
	b	.LBB2_81
.LBB2_30:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #312]
	ldrb	w8, [x8]
	subs	w8, w8, #100
	b.eq	.LBB2_31
	b	.LBB2_36
.LBB2_31:                               //   in Loop: Header=BB2_1 Depth=1
	ldursw	x8, [x29, #-48]
	str	x8, [sp, #168]                  // 8-byte Spill
	tbz	w8, #31, .LBB2_34
	b	.LBB2_32
.LBB2_32:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #168]                  // 8-byte Reload
	add	w8, w8, #8
	stur	w8, [x29, #-48]
	subs	w8, w8, #0
	b.le	.LBB2_33
	b	.LBB2_34
.LBB2_33:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x9, [sp, #168]                  // 8-byte Reload
	ldur	x8, [x29, #-64]
	add	x8, x8, x9
	str	x8, [sp, #160]                  // 8-byte Spill
	b	.LBB2_35
.LBB2_34:                               //   in Loop: Header=BB2_1 Depth=1
	ldur	x8, [x29, #-72]
	mov	x9, x8
	add	x9, x9, #8
	stur	x9, [x29, #-72]
	str	x8, [sp, #160]                  // 8-byte Spill
	b	.LBB2_35
.LBB2_35:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #160]                  // 8-byte Reload
	ldrsw	x0, [x8]
	sub	x1, x29, #40
	str	x1, [sp, #152]                  // 8-byte Spill
	bl	m_itoa
	ldr	x1, [sp, #152]                  // 8-byte Reload
	str	x0, [sp, #288]
	ldr	w0, [sp, #332]
	ldr	x2, [sp, #288]
	bl	m_write
	b	.LBB2_80
.LBB2_36:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #312]
	ldrb	w8, [x8]
	subs	w8, w8, #117
	b.eq	.LBB2_37
	b	.LBB2_42
.LBB2_37:                               //   in Loop: Header=BB2_1 Depth=1
	ldursw	x8, [x29, #-48]
	str	x8, [sp, #144]                  // 8-byte Spill
	tbz	w8, #31, .LBB2_40
	b	.LBB2_38
.LBB2_38:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #144]                  // 8-byte Reload
	add	w8, w8, #8
	stur	w8, [x29, #-48]
	subs	w8, w8, #0
	b.le	.LBB2_39
	b	.LBB2_40
.LBB2_39:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x9, [sp, #144]                  // 8-byte Reload
	ldur	x8, [x29, #-64]
	add	x8, x8, x9
	str	x8, [sp, #136]                  // 8-byte Spill
	b	.LBB2_41
.LBB2_40:                               //   in Loop: Header=BB2_1 Depth=1
	ldur	x8, [x29, #-72]
	mov	x9, x8
	add	x9, x9, #8
	stur	x9, [x29, #-72]
	str	x8, [sp, #136]                  // 8-byte Spill
	b	.LBB2_41
.LBB2_41:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #136]                  // 8-byte Reload
	ldr	w8, [x8]
	mov	w0, w8
	sub	x1, x29, #40
	str	x1, [sp, #128]                  // 8-byte Spill
	bl	m_utoa
	ldr	x1, [sp, #128]                  // 8-byte Reload
	str	x0, [sp, #280]
	ldr	w0, [sp, #332]
	ldr	x2, [sp, #280]
	bl	m_write
	b	.LBB2_79
.LBB2_42:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #312]
	ldrb	w8, [x8]
	subs	w8, w8, #120
	b.eq	.LBB2_43
	b	.LBB2_48
.LBB2_43:                               //   in Loop: Header=BB2_1 Depth=1
	ldursw	x8, [x29, #-48]
	str	x8, [sp, #120]                  // 8-byte Spill
	tbz	w8, #31, .LBB2_46
	b	.LBB2_44
.LBB2_44:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #120]                  // 8-byte Reload
	add	w8, w8, #8
	stur	w8, [x29, #-48]
	subs	w8, w8, #0
	b.le	.LBB2_45
	b	.LBB2_46
.LBB2_45:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x9, [sp, #120]                  // 8-byte Reload
	ldur	x8, [x29, #-64]
	add	x8, x8, x9
	str	x8, [sp, #112]                  // 8-byte Spill
	b	.LBB2_47
.LBB2_46:                               //   in Loop: Header=BB2_1 Depth=1
	ldur	x8, [x29, #-72]
	mov	x9, x8
	add	x9, x9, #8
	stur	x9, [x29, #-72]
	str	x8, [sp, #112]                  // 8-byte Spill
	b	.LBB2_47
.LBB2_47:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #112]                  // 8-byte Reload
	ldr	w8, [x8]
	mov	w0, w8
	sub	x1, x29, #40
	str	x1, [sp, #104]                  // 8-byte Spill
	mov	w2, wzr
	bl	m_hex
	ldr	x1, [sp, #104]                  // 8-byte Reload
	str	x0, [sp, #272]
	ldr	w0, [sp, #332]
	ldr	x2, [sp, #272]
	bl	m_write
	b	.LBB2_78
.LBB2_48:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #312]
	ldrb	w8, [x8]
	subs	w8, w8, #112
	b.eq	.LBB2_49
	b	.LBB2_54
.LBB2_49:                               //   in Loop: Header=BB2_1 Depth=1
	ldursw	x8, [x29, #-48]
	str	x8, [sp, #96]                   // 8-byte Spill
	tbz	w8, #31, .LBB2_52
	b	.LBB2_50
.LBB2_50:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #96]                   // 8-byte Reload
	add	w8, w8, #8
	stur	w8, [x29, #-48]
	subs	w8, w8, #0
	b.le	.LBB2_51
	b	.LBB2_52
.LBB2_51:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x9, [sp, #96]                   // 8-byte Reload
	ldur	x8, [x29, #-64]
	add	x8, x8, x9
	str	x8, [sp, #88]                   // 8-byte Spill
	b	.LBB2_53
.LBB2_52:                               //   in Loop: Header=BB2_1 Depth=1
	ldur	x8, [x29, #-72]
	mov	x9, x8
	add	x9, x9, #8
	stur	x9, [x29, #-72]
	str	x8, [sp, #88]                   // 8-byte Spill
	b	.LBB2_53
.LBB2_53:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #88]                   // 8-byte Reload
	ldr	x8, [x8]
	str	x8, [sp, #264]
	ldr	w0, [sp, #332]
	adrp	x1, .L.str.8
	add	x1, x1, :lo12:.L.str.8
	mov	x2, #2                          // =0x2
	bl	m_write
	ldr	x0, [sp, #264]
	sub	x1, x29, #40
	str	x1, [sp, #80]                   // 8-byte Spill
	mov	w2, #1                          // =0x1
	bl	m_hex
	ldr	x1, [sp, #80]                   // 8-byte Reload
	str	x0, [sp, #256]
	ldr	w0, [sp, #332]
	ldr	x2, [sp, #256]
	bl	m_write
	b	.LBB2_77
.LBB2_54:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #312]
	ldrb	w8, [x8]
	subs	w8, w8, #108
	b.eq	.LBB2_55
	b	.LBB2_76
.LBB2_55:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #312]
	add	x8, x8, #1
	str	x8, [sp, #312]
	ldr	x8, [sp, #312]
	ldrb	w8, [x8]
	subs	w8, w8, #100
	b.eq	.LBB2_56
	b	.LBB2_61
.LBB2_56:                               //   in Loop: Header=BB2_1 Depth=1
	ldursw	x8, [x29, #-48]
	str	x8, [sp, #72]                   // 8-byte Spill
	tbz	w8, #31, .LBB2_59
	b	.LBB2_57
.LBB2_57:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #72]                   // 8-byte Reload
	add	w8, w8, #8
	stur	w8, [x29, #-48]
	subs	w8, w8, #0
	b.le	.LBB2_58
	b	.LBB2_59
.LBB2_58:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x9, [sp, #72]                   // 8-byte Reload
	ldur	x8, [x29, #-64]
	add	x8, x8, x9
	str	x8, [sp, #64]                   // 8-byte Spill
	b	.LBB2_60
.LBB2_59:                               //   in Loop: Header=BB2_1 Depth=1
	ldur	x8, [x29, #-72]
	mov	x9, x8
	add	x9, x9, #8
	stur	x9, [x29, #-72]
	str	x8, [sp, #64]                   // 8-byte Spill
	b	.LBB2_60
.LBB2_60:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #64]                   // 8-byte Reload
	ldr	x0, [x8]
	sub	x1, x29, #40
	str	x1, [sp, #56]                   // 8-byte Spill
	bl	m_itoa
	ldr	x1, [sp, #56]                   // 8-byte Reload
	str	x0, [sp, #248]
	ldr	w0, [sp, #332]
	ldr	x2, [sp, #248]
	bl	m_write
	b	.LBB2_75
.LBB2_61:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #312]
	ldrb	w8, [x8]
	subs	w8, w8, #117
	b.eq	.LBB2_62
	b	.LBB2_67
.LBB2_62:                               //   in Loop: Header=BB2_1 Depth=1
	ldursw	x8, [x29, #-48]
	str	x8, [sp, #48]                   // 8-byte Spill
	tbz	w8, #31, .LBB2_65
	b	.LBB2_63
.LBB2_63:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #48]                   // 8-byte Reload
	add	w8, w8, #8
	stur	w8, [x29, #-48]
	subs	w8, w8, #0
	b.le	.LBB2_64
	b	.LBB2_65
.LBB2_64:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x9, [sp, #48]                   // 8-byte Reload
	ldur	x8, [x29, #-64]
	add	x8, x8, x9
	str	x8, [sp, #40]                   // 8-byte Spill
	b	.LBB2_66
.LBB2_65:                               //   in Loop: Header=BB2_1 Depth=1
	ldur	x8, [x29, #-72]
	mov	x9, x8
	add	x9, x9, #8
	stur	x9, [x29, #-72]
	str	x8, [sp, #40]                   // 8-byte Spill
	b	.LBB2_66
.LBB2_66:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #40]                   // 8-byte Reload
	ldr	x0, [x8]
	sub	x1, x29, #40
	str	x1, [sp, #32]                   // 8-byte Spill
	bl	m_utoa
	ldr	x1, [sp, #32]                   // 8-byte Reload
	str	x0, [sp, #240]
	ldr	w0, [sp, #332]
	ldr	x2, [sp, #240]
	bl	m_write
	b	.LBB2_74
.LBB2_67:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #312]
	ldrb	w8, [x8]
	subs	w8, w8, #120
	b.eq	.LBB2_68
	b	.LBB2_73
.LBB2_68:                               //   in Loop: Header=BB2_1 Depth=1
	ldursw	x8, [x29, #-48]
	str	x8, [sp, #24]                   // 8-byte Spill
	tbz	w8, #31, .LBB2_71
	b	.LBB2_69
.LBB2_69:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #24]                   // 8-byte Reload
	add	w8, w8, #8
	stur	w8, [x29, #-48]
	subs	w8, w8, #0
	b.le	.LBB2_70
	b	.LBB2_71
.LBB2_70:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x9, [sp, #24]                   // 8-byte Reload
	ldur	x8, [x29, #-64]
	add	x8, x8, x9
	str	x8, [sp, #16]                   // 8-byte Spill
	b	.LBB2_72
.LBB2_71:                               //   in Loop: Header=BB2_1 Depth=1
	ldur	x8, [x29, #-72]
	mov	x9, x8
	add	x9, x9, #8
	stur	x9, [x29, #-72]
	str	x8, [sp, #16]                   // 8-byte Spill
	b	.LBB2_72
.LBB2_72:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #16]                   // 8-byte Reload
	ldr	x0, [x8]
	sub	x1, x29, #40
	str	x1, [sp, #8]                    // 8-byte Spill
	mov	w2, wzr
	bl	m_hex
	ldr	x1, [sp, #8]                    // 8-byte Reload
	str	x0, [sp, #232]
	ldr	w0, [sp, #332]
	ldr	x2, [sp, #232]
	bl	m_write
	b	.LBB2_73
.LBB2_73:                               //   in Loop: Header=BB2_1 Depth=1
	b	.LBB2_74
.LBB2_74:                               //   in Loop: Header=BB2_1 Depth=1
	b	.LBB2_75
.LBB2_75:                               //   in Loop: Header=BB2_1 Depth=1
	b	.LBB2_76
.LBB2_76:                               //   in Loop: Header=BB2_1 Depth=1
	b	.LBB2_77
.LBB2_77:                               //   in Loop: Header=BB2_1 Depth=1
	b	.LBB2_78
.LBB2_78:                               //   in Loop: Header=BB2_1 Depth=1
	b	.LBB2_79
.LBB2_79:                               //   in Loop: Header=BB2_1 Depth=1
	b	.LBB2_80
.LBB2_80:                               //   in Loop: Header=BB2_1 Depth=1
	b	.LBB2_81
.LBB2_81:                               //   in Loop: Header=BB2_1 Depth=1
	b	.LBB2_82
.LBB2_82:                               //   in Loop: Header=BB2_1 Depth=1
	b	.LBB2_83
.LBB2_83:                               //   in Loop: Header=BB2_1 Depth=1
	b	.LBB2_84
.LBB2_84:                               //   in Loop: Header=BB2_1 Depth=1
	ldr	x8, [sp, #312]
	add	x8, x8, #1
	str	x8, [sp, #312]
	b	.LBB2_1
.LBB2_85:
	ldur	x9, [x29, #-8]
	adrp	x8, :got:__stack_chk_guard
	ldr	x8, [x8, :got_lo12:__stack_chk_guard]
	ldr	x8, [x8]
	subs	x8, x8, x9
	b.ne	.LBB2_86
	b	.LBB2_87
.LBB2_86:
	bl	__stack_chk_fail
.LBB2_87:
	add	sp, sp, #592
	ldr	x28, [sp, #16]                  // 8-byte Reload
	ldp	x29, x30, [sp], #32             // 16-byte Folded Reload
	ret
.Lfunc_end2:
	.size	m_printf, .Lfunc_end2-m_printf
                                        // -- End function
	.p2align	2                               // -- Begin function m_getdents64
	.type	m_getdents64,@function
m_getdents64:                           // @m_getdents64
// %bb.0:
	sub	sp, sp, #48
	stp	x29, x30, [sp, #32]             // 16-byte Folded Spill
	add	x29, sp, #32
	stur	w0, [x29, #-4]
	str	x1, [sp, #16]
	str	x2, [sp, #8]
	ldursw	x1, [x29, #-4]
	ldr	x2, [sp, #16]
	ldr	x3, [sp, #8]
	mov	x0, #61                         // =0x3d
	bl	sys3
	ldp	x29, x30, [sp, #32]             // 16-byte Folded Reload
	add	sp, sp, #48
	ret
.Lfunc_end3:
	.size	m_getdents64, .Lfunc_end3-m_getdents64
                                        // -- End function
	.p2align	2                               // -- Begin function m_close
	.type	m_close,@function
m_close:                                // @m_close
// %bb.0:
	sub	sp, sp, #32
	stp	x29, x30, [sp, #16]             // 16-byte Folded Spill
	add	x29, sp, #16
	stur	w0, [x29, #-4]
	ldursw	x1, [x29, #-4]
	mov	x0, #57                         // =0x39
	bl	sys1
	ldp	x29, x30, [sp, #16]             // 16-byte Folded Reload
	add	sp, sp, #32
	ret
.Lfunc_end4:
	.size	m_close, .Lfunc_end4-m_close
                                        // -- End function
	.globl	_minilib_c_start                // -- Begin function _minilib_c_start
	.p2align	2
	.type	_minilib_c_start,@function
_minilib_c_start:                       // @_minilib_c_start
// %bb.0:
	sub	sp, sp, #48
	stp	x29, x30, [sp, #32]             // 16-byte Folded Spill
	add	x29, sp, #32
	stur	x0, [x29, #-8]
	ldur	x8, [x29, #-8]
	ldr	x8, [x8]
                                        // kill: def $w8 killed $w8 killed $x8
	stur	w8, [x29, #-12]
	ldur	x8, [x29, #-8]
	add	x8, x8, #8
	str	x8, [sp, #8]
	ldr	x8, [sp, #8]
	ldur	w9, [x29, #-12]
	add	w9, w9, #1
	add	x8, x8, w9, sxtw #3
	str	x8, [sp]
	ldur	w0, [x29, #-12]
	ldr	x1, [sp, #8]
	ldr	x2, [sp]
	bl	app_main
	bl	m_exit
.Lfunc_end5:
	.size	_minilib_c_start, .Lfunc_end5-_minilib_c_start
                                        // -- End function
	.p2align	2                               // -- Begin function m_exit
	.type	m_exit,@function
m_exit:                                 // @m_exit
// %bb.0:
	sub	sp, sp, #32
	stp	x29, x30, [sp, #16]             // 16-byte Folded Spill
	add	x29, sp, #16
	stur	w0, [x29, #-4]
	ldursw	x1, [x29, #-4]
	mov	x0, #94                         // =0x5e
	bl	sys1
.Lfunc_end6:
	.size	m_exit, .Lfunc_end6-m_exit
                                        // -- End function
	.p2align	2                               // -- Begin function sys4
	.type	sys4,@function
sys4:                                   // @sys4
// %bb.0:
	sub	sp, sp, #80
	str	x0, [sp, #72]
	str	x1, [sp, #64]
	str	x2, [sp, #56]
	str	x3, [sp, #48]
	str	x4, [sp, #40]
	ldr	x8, [sp, #72]
	str	x8, [sp, #32]
	ldr	x8, [sp, #64]
	str	x8, [sp, #24]
	ldr	x8, [sp, #56]
	str	x8, [sp, #16]
	ldr	x8, [sp, #48]
	str	x8, [sp, #8]
	ldr	x8, [sp, #40]
	str	x8, [sp]
	ldr	x0, [sp, #24]
	ldr	x8, [sp, #32]
	ldr	x1, [sp, #16]
	ldr	x2, [sp, #8]
	ldr	x3, [sp]
	//APP
	svc	#0
	//NO_APP
	str	x0, [sp, #24]
	ldr	x0, [sp, #24]
	add	sp, sp, #80
	ret
.Lfunc_end7:
	.size	sys4, .Lfunc_end7-sys4
                                        // -- End function
	.p2align	2                               // -- Begin function m_write
	.type	m_write,@function
m_write:                                // @m_write
// %bb.0:
	sub	sp, sp, #48
	stp	x29, x30, [sp, #32]             // 16-byte Folded Spill
	add	x29, sp, #32
	stur	w0, [x29, #-4]
	str	x1, [sp, #16]
	str	x2, [sp, #8]
	ldursw	x1, [x29, #-4]
	ldr	x2, [sp, #16]
	ldr	x3, [sp, #8]
	mov	x0, #64                         // =0x40
	bl	sys3
	ldp	x29, x30, [sp, #32]             // 16-byte Folded Reload
	add	sp, sp, #48
	ret
.Lfunc_end8:
	.size	m_write, .Lfunc_end8-m_write
                                        // -- End function
	.p2align	2                               // -- Begin function m_puts_fd
	.type	m_puts_fd,@function
m_puts_fd:                              // @m_puts_fd
// %bb.0:
	sub	sp, sp, #48
	stp	x29, x30, [sp, #32]             // 16-byte Folded Spill
	add	x29, sp, #32
	stur	w0, [x29, #-4]
	str	x1, [sp, #16]
	ldur	w8, [x29, #-4]
	str	w8, [sp, #12]                   // 4-byte Spill
	ldr	x8, [sp, #16]
	str	x8, [sp]                        // 8-byte Spill
	ldr	x0, [sp, #16]
	bl	m_strlen
	ldr	x1, [sp]                        // 8-byte Reload
	mov	x2, x0
	ldr	w0, [sp, #12]                   // 4-byte Reload
	bl	m_write
	ldp	x29, x30, [sp, #32]             // 16-byte Folded Reload
	add	sp, sp, #48
	ret
.Lfunc_end9:
	.size	m_puts_fd, .Lfunc_end9-m_puts_fd
                                        // -- End function
	.p2align	2                               // -- Begin function m_itoa
	.type	m_itoa,@function
m_itoa:                                 // @m_itoa
// %bb.0:
	sub	sp, sp, #48
	stp	x29, x30, [sp, #32]             // 16-byte Folded Spill
	add	x29, sp, #32
	str	x0, [sp, #16]
	str	x1, [sp, #8]
	ldr	x8, [sp, #16]
	tbnz	x8, #63, .LBB10_1
	b	.LBB10_2
.LBB10_1:
	ldr	x9, [sp, #8]
	mov	w8, #45                         // =0x2d
	strb	w8, [x9]
	ldr	x8, [sp, #16]
	add	x9, x8, #1
	mov	x8, xzr
	subs	x8, x8, x9
	add	x0, x8, #1
	ldr	x8, [sp, #8]
	add	x1, x8, #1
	bl	m_utoa
	add	x8, x0, #1
	stur	x8, [x29, #-8]
	b	.LBB10_3
.LBB10_2:
	ldr	x0, [sp, #16]
	ldr	x1, [sp, #8]
	bl	m_utoa
	stur	x0, [x29, #-8]
	b	.LBB10_3
.LBB10_3:
	ldur	x0, [x29, #-8]
	ldp	x29, x30, [sp, #32]             // 16-byte Folded Reload
	add	sp, sp, #48
	ret
.Lfunc_end10:
	.size	m_itoa, .Lfunc_end10-m_itoa
                                        // -- End function
	.p2align	2                               // -- Begin function m_utoa
	.type	m_utoa,@function
m_utoa:                                 // @m_utoa
// %bb.0:
	sub	sp, sp, #96
	stp	x29, x30, [sp, #80]             // 16-byte Folded Spill
	add	x29, sp, #80
	adrp	x8, :got:__stack_chk_guard
	ldr	x8, [x8, :got_lo12:__stack_chk_guard]
	ldr	x8, [x8]
	stur	x8, [x29, #-8]
	str	x0, [sp, #32]
	str	x1, [sp, #24]
	str	xzr, [sp, #16]
	ldr	x8, [sp, #32]
	cbz	x8, .LBB11_1
	b	.LBB11_2
.LBB11_1:
	ldr	x9, [sp, #24]
	mov	w8, #48                         // =0x30
	strb	w8, [x9]
	ldr	x8, [sp, #24]
	strb	wzr, [x8, #1]
	mov	x8, #1                          // =0x1
	str	x8, [sp, #40]
	b	.LBB11_10
.LBB11_2:
	b	.LBB11_3
.LBB11_3:                               // =>This Inner Loop Header: Depth=1
	ldr	x8, [sp, #32]
	cbnz	x8, .LBB11_4
	b	.LBB11_5
.LBB11_4:                               //   in Loop: Header=BB11_3 Depth=1
	ldr	x8, [sp, #32]
	mov	x9, #10                         // =0xa
	udiv	x10, x8, x9
	mul	x10, x10, x9
	subs	x8, x8, x10
	add	x8, x8, #48
	ldr	x11, [sp, #16]
	add	x10, x11, #1
	str	x10, [sp, #16]
	sub	x10, x29, #32
                                        // kill: def $w8 killed $w8 killed $x8
	strb	w8, [x10, x11]
	ldr	x8, [sp, #32]
	udiv	x8, x8, x9
	str	x8, [sp, #32]
	b	.LBB11_3
.LBB11_5:
	str	xzr, [sp, #8]
	b	.LBB11_6
.LBB11_6:                               // =>This Inner Loop Header: Depth=1
	ldr	x8, [sp, #8]
	ldr	x9, [sp, #16]
	subs	x8, x8, x9
	b.lo	.LBB11_7
	b	.LBB11_9
.LBB11_7:                               //   in Loop: Header=BB11_6 Depth=1
	ldr	x8, [sp, #16]
	subs	x8, x8, #1
	ldr	x9, [sp, #8]
	subs	x9, x8, x9
	sub	x8, x29, #32
	ldrb	w8, [x8, x9]
	ldr	x9, [sp, #24]
	ldr	x10, [sp, #8]
	strb	w8, [x9, x10]
	b	.LBB11_8
.LBB11_8:                               //   in Loop: Header=BB11_6 Depth=1
	ldr	x8, [sp, #8]
	add	x8, x8, #1
	str	x8, [sp, #8]
	b	.LBB11_6
.LBB11_9:
	ldr	x9, [sp, #24]
	ldr	x10, [sp, #16]
	mov	w8, wzr
	strb	w8, [x9, x10]
	ldr	x8, [sp, #16]
	str	x8, [sp, #40]
	b	.LBB11_10
.LBB11_10:
	ldr	x8, [sp, #40]
	str	x8, [sp]                        // 8-byte Spill
	ldur	x9, [x29, #-8]
	adrp	x8, :got:__stack_chk_guard
	ldr	x8, [x8, :got_lo12:__stack_chk_guard]
	ldr	x8, [x8]
	subs	x8, x8, x9
	b.ne	.LBB11_11
	b	.LBB11_12
.LBB11_11:
	bl	__stack_chk_fail
.LBB11_12:
	ldr	x0, [sp]                        // 8-byte Reload
	ldp	x29, x30, [sp, #80]             // 16-byte Folded Reload
	add	sp, sp, #96
	ret
.Lfunc_end11:
	.size	m_utoa, .Lfunc_end11-m_utoa
                                        // -- End function
	.p2align	2                               // -- Begin function m_hex
	.type	m_hex,@function
m_hex:                                  // @m_hex
// %bb.0:
	sub	sp, sp, #96
	stp	x29, x30, [sp, #80]             // 16-byte Folded Spill
	add	x29, sp, #80
	adrp	x8, :got:__stack_chk_guard
	ldr	x8, [x8, :got_lo12:__stack_chk_guard]
	ldr	x8, [x8]
	stur	x8, [x29, #-8]
	str	x0, [sp, #40]
	str	x1, [sp, #32]
	str	w2, [sp, #28]
	str	wzr, [sp, #24]
	ldr	w8, [sp, #28]
	cbnz	w8, .LBB12_1
	b	.LBB12_6
.LBB12_1:
	str	wzr, [sp, #20]
	b	.LBB12_2
.LBB12_2:                               // =>This Inner Loop Header: Depth=1
	ldr	w8, [sp, #20]
	subs	w8, w8, #16
	b.lt	.LBB12_3
	b	.LBB12_5
.LBB12_3:                               //   in Loop: Header=BB12_2 Depth=1
	ldr	x8, [sp, #40]
	ldr	w10, [sp, #20]
	mov	w9, #15                         // =0xf
	subs	w9, w9, w10
	lsl	w9, w9, #2
                                        // kill: def $x9 killed $w9
	lsr	x8, x8, x9
	and	x9, x8, #0xf
	adrp	x8, m_hex.h
	add	x8, x8, :lo12:m_hex.h
	ldrb	w8, [x8, x9]
	ldr	x9, [sp, #32]
	ldrsw	x10, [sp, #20]
	strb	w8, [x9, x10]
	b	.LBB12_4
.LBB12_4:                               //   in Loop: Header=BB12_2 Depth=1
	ldr	w8, [sp, #20]
	add	w8, w8, #1
	str	w8, [sp, #20]
	b	.LBB12_2
.LBB12_5:
	ldr	x8, [sp, #32]
	strb	wzr, [x8, #16]
	mov	x8, #16                         // =0x10
	stur	x8, [x29, #-32]
	b	.LBB12_16
.LBB12_6:
	ldr	x8, [sp, #40]
	cbz	x8, .LBB12_7
	b	.LBB12_8
.LBB12_7:
	ldr	x9, [sp, #32]
	mov	w8, #48                         // =0x30
	strb	w8, [x9]
	ldr	x8, [sp, #32]
	strb	wzr, [x8, #1]
	mov	x8, #1                          // =0x1
	stur	x8, [x29, #-32]
	b	.LBB12_16
.LBB12_8:
	b	.LBB12_9
.LBB12_9:                               // =>This Inner Loop Header: Depth=1
	ldr	x8, [sp, #40]
	cbnz	x8, .LBB12_10
	b	.LBB12_11
.LBB12_10:                              //   in Loop: Header=BB12_9 Depth=1
	ldr	x8, [sp, #40]
	and	x9, x8, #0xf
	adrp	x8, m_hex.h
	add	x8, x8, :lo12:m_hex.h
	ldrb	w8, [x8, x9]
	ldrsw	x10, [sp, #24]
	mov	w9, w10
	add	w9, w9, #1
	str	w9, [sp, #24]
	sub	x9, x29, #24
	strb	w8, [x9, x10]
	ldr	x8, [sp, #40]
	lsr	x8, x8, #4
	str	x8, [sp, #40]
	b	.LBB12_9
.LBB12_11:
	str	wzr, [sp, #16]
	b	.LBB12_12
.LBB12_12:                              // =>This Inner Loop Header: Depth=1
	ldr	w8, [sp, #16]
	ldr	w9, [sp, #24]
	subs	w8, w8, w9
	b.lt	.LBB12_13
	b	.LBB12_15
.LBB12_13:                              //   in Loop: Header=BB12_12 Depth=1
	ldr	w8, [sp, #24]
	subs	w8, w8, #1
	ldr	w9, [sp, #16]
	subs	w9, w8, w9
	sub	x8, x29, #24
	ldrb	w8, [x8, w9, sxtw]
	ldr	x9, [sp, #32]
	ldrsw	x10, [sp, #16]
	strb	w8, [x9, x10]
	b	.LBB12_14
.LBB12_14:                              //   in Loop: Header=BB12_12 Depth=1
	ldr	w8, [sp, #16]
	add	w8, w8, #1
	str	w8, [sp, #16]
	b	.LBB12_12
.LBB12_15:
	ldr	x9, [sp, #32]
	ldrsw	x10, [sp, #24]
	mov	w8, wzr
	strb	w8, [x9, x10]
	ldrsw	x8, [sp, #24]
	stur	x8, [x29, #-32]
	b	.LBB12_16
.LBB12_16:
	ldur	x8, [x29, #-32]
	str	x8, [sp, #8]                    // 8-byte Spill
	ldur	x9, [x29, #-8]
	adrp	x8, :got:__stack_chk_guard
	ldr	x8, [x8, :got_lo12:__stack_chk_guard]
	ldr	x8, [x8]
	subs	x8, x8, x9
	b.ne	.LBB12_17
	b	.LBB12_18
.LBB12_17:
	bl	__stack_chk_fail
.LBB12_18:
	ldr	x0, [sp, #8]                    // 8-byte Reload
	ldp	x29, x30, [sp, #80]             // 16-byte Folded Reload
	add	sp, sp, #96
	ret
.Lfunc_end12:
	.size	m_hex, .Lfunc_end12-m_hex
                                        // -- End function
	.p2align	2                               // -- Begin function sys3
	.type	sys3,@function
sys3:                                   // @sys3
// %bb.0:
	sub	sp, sp, #64
	str	x0, [sp, #56]
	str	x1, [sp, #48]
	str	x2, [sp, #40]
	str	x3, [sp, #32]
	ldr	x8, [sp, #56]
	str	x8, [sp, #24]
	ldr	x8, [sp, #48]
	str	x8, [sp, #16]
	ldr	x8, [sp, #40]
	str	x8, [sp, #8]
	ldr	x8, [sp, #32]
	str	x8, [sp]
	ldr	x0, [sp, #16]
	ldr	x8, [sp, #24]
	ldr	x1, [sp, #8]
	ldr	x2, [sp]
	//APP
	svc	#0
	//NO_APP
	str	x0, [sp, #16]
	ldr	x0, [sp, #16]
	add	sp, sp, #64
	ret
.Lfunc_end13:
	.size	sys3, .Lfunc_end13-sys3
                                        // -- End function
	.p2align	2                               // -- Begin function m_strlen
	.type	m_strlen,@function
m_strlen:                               // @m_strlen
// %bb.0:
	sub	sp, sp, #16
	str	x0, [sp, #8]
	str	xzr, [sp]
	b	.LBB14_1
.LBB14_1:                               // =>This Inner Loop Header: Depth=1
	ldr	x8, [sp, #8]
	ldr	x9, [sp]
	ldrb	w8, [x8, x9]
	uxtb	w8, w8
	cbnz	w8, .LBB14_2
	b	.LBB14_3
.LBB14_2:                               //   in Loop: Header=BB14_1 Depth=1
	ldr	x8, [sp]
	add	x8, x8, #1
	str	x8, [sp]
	b	.LBB14_1
.LBB14_3:
	ldr	x0, [sp]
	add	sp, sp, #16
	ret
.Lfunc_end14:
	.size	m_strlen, .Lfunc_end14-m_strlen
                                        // -- End function
	.p2align	2                               // -- Begin function sys1
	.type	sys1,@function
sys1:                                   // @sys1
// %bb.0:
	sub	sp, sp, #32
	str	x0, [sp, #24]
	str	x1, [sp, #16]
	ldr	x8, [sp, #24]
	str	x8, [sp, #8]
	ldr	x8, [sp, #16]
	str	x8, [sp]
	ldr	x0, [sp]
	ldr	x8, [sp, #8]
	//APP
	svc	#0
	//NO_APP
	str	x0, [sp]
	ldr	x0, [sp]
	add	sp, sp, #32
	ret
.Lfunc_end15:
	.size	sys1, .Lfunc_end15-sys1
                                        // -- End function
	.type	.L.str,@object                  // @.str
	.section	.rodata.str1.1,"aMS",@progbits,1
.L.str:
	.asciz	"."
	.size	.L.str, 2

	.type	.L.str.1,@object                // @.str.1
.L.str.1:
	.asciz	"Error opening directory\n"
	.size	.L.str.1, 25

	.type	.L.str.2,@object                // @.str.2
.L.str.2:
	.asciz	"%s/\t"
	.size	.L.str.2, 5

	.type	.L.str.3,@object                // @.str.3
.L.str.3:
	.asciz	"%s@\t"
	.size	.L.str.3, 5

	.type	.L.str.4,@object                // @.str.4
.L.str.4:
	.asciz	"%s\t"
	.size	.L.str.4, 4

	.type	.L.str.5,@object                // @.str.5
.L.str.5:
	.asciz	"\n"
	.size	.L.str.5, 2

	.type	.L.str.6,@object                // @.str.6
.L.str.6:
	.asciz	"%"
	.size	.L.str.6, 2

	.type	.L.str.7,@object                // @.str.7
.L.str.7:
	.asciz	"(null)"
	.size	.L.str.7, 7

	.type	.L.str.8,@object                // @.str.8
.L.str.8:
	.asciz	"0x"
	.size	.L.str.8, 3

	.type	m_hex.h,@object                 // @m_hex.h
	.section	.rodata,"a",@progbits
m_hex.h:
	.asciz	"0123456789abcdef"
	.size	m_hex.h, 17

	.ident	"clang version 23.1.7"
	.section	".note.GNU-stack","",@progbits
	.addrsig
	.addrsig_sym app_main
	.addrsig_sym m_openat
	.addrsig_sym m_printf
	.addrsig_sym m_getdents64
	.addrsig_sym m_close
	.addrsig_sym m_exit
	.addrsig_sym sys4
	.addrsig_sym m_write
	.addrsig_sym m_puts_fd
	.addrsig_sym m_itoa
	.addrsig_sym m_utoa
	.addrsig_sym m_hex
	.addrsig_sym sys3
	.addrsig_sym m_strlen
	.addrsig_sym sys1
	.addrsig_sym m_hex.h
