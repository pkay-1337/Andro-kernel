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
	stp	x29, x30, [sp, #-96]!           // 16-byte Folded Spill
	str	x28, [sp, #16]                  // 8-byte Spill
	mov	x29, sp
	stp	x26, x25, [sp, #32]             // 16-byte Folded Spill
	stp	x24, x23, [sp, #48]             // 16-byte Folded Spill
	stp	x22, x21, [sp, #64]             // 16-byte Folded Spill
	stp	x20, x19, [sp, #80]             // 16-byte Folded Spill
	sub	sp, sp, #1, lsl #12             // =4096
	sub	sp, sp, #16
	adrp	x8, :got:__stack_chk_guard
	cmp	w0, #2
	ldr	x8, [x8, :got_lo12:__stack_chk_guard]
	ldr	x8, [x8]
	stur	x8, [x29, #-8]
	b.lt	.LBB0_2
// %bb.1:
	ldr	x1, [x1, #8]
	b	.LBB0_3
.LBB0_2:
	adrp	x1, .L.str
	add	x1, x1, :lo12:.L.str
.LBB0_3:
	mov	x0, #-100                       // =0xffffffffffffff9c
	mov	w8, #56                         // =0x38
	mov	w2, #16384                      // =0x4000
	mov	x3, xzr
	//APP
	svc	#0
	//NO_APP
	mov	x19, x0
	tbnz	w19, #31, .LBB0_10
// %bb.4:
	and	x0, x19, #0x7fffffff
	add	x1, sp, #8
	mov	w8, #61                         // =0x3d
	mov	w2, #4096                       // =0x1000
	//APP
	svc	#0
	//NO_APP
	add	x21, sp, #8
	cmp	x0, #1
	b.lt	.LBB0_9
// %bb.5:
	mov	x20, x0
	adrp	x22, .L.str.4
	add	x22, x22, :lo12:.L.str.4
	adrp	x23, .L.str.3
	add	x23, x23, :lo12:.L.str.3
	adrp	x24, .L.str.2
	add	x24, x24, :lo12:.L.str.2
.LBB0_6:                                // =>This Loop Header: Depth=1
                                        //     Child Loop BB0_7 Depth 2
	mov	x25, xzr
.LBB0_7:                                //   Parent Loop BB0_6 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	add	x26, x21, x25
	mov	w0, #1                          // =0x1
	ldrb	w8, [x26, #18]
	add	x2, x26, #19
	cmp	w8, #10
	csel	x9, x23, x22, eq
	cmp	w8, #4
	csel	x1, x24, x9, eq
	bl	m_printf
	ldrh	w8, [x26, #16]
	add	x25, x25, x8
	cmp	x25, x20
	b.lo	.LBB0_7
// %bb.8:                               //   in Loop: Header=BB0_6 Depth=1
	and	x0, x19, #0x7fffffff
	add	x1, sp, #8
	mov	w8, #61                         // =0x3d
	mov	w2, #4096                       // =0x1000
	//APP
	svc	#0
	//NO_APP
	mov	x20, x0
	cmp	x0, #1
	b.ge	.LBB0_6
.LBB0_9:
	adrp	x1, .L.str.5
	add	x1, x1, :lo12:.L.str.5
	mov	w0, #1                          // =0x1
	bl	m_printf
	and	x0, x19, #0x7fffffff
	mov	w8, #57                         // =0x39
	//APP
	svc	#0
	//NO_APP
	mov	w0, wzr
	b	.LBB0_11
.LBB0_10:
	adrp	x1, .L.str.1
	add	x1, x1, :lo12:.L.str.1
	mov	w0, #2                          // =0x2
	bl	m_printf
	mov	w0, #1                          // =0x1
.LBB0_11:
	adrp	x8, :got:__stack_chk_guard
	ldr	x8, [x8, :got_lo12:__stack_chk_guard]
	ldur	x9, [x29, #-8]
	ldr	x8, [x8]
	cmp	x8, x9
	b.ne	.LBB0_13
// %bb.12:
	add	sp, sp, #1, lsl #12             // =4096
	add	sp, sp, #16
	ldp	x20, x19, [sp, #80]             // 16-byte Folded Reload
	ldr	x28, [sp, #16]                  // 8-byte Reload
	ldp	x22, x21, [sp, #64]             // 16-byte Folded Reload
	ldp	x24, x23, [sp, #48]             // 16-byte Folded Reload
	ldp	x26, x25, [sp, #32]             // 16-byte Folded Reload
	ldp	x29, x30, [sp], #96             // 16-byte Folded Reload
	ret
.LBB0_13:
	bl	__stack_chk_fail
.Lfunc_end0:
	.size	app_main, .Lfunc_end0-app_main
                                        // -- End function
	.p2align	2                               // -- Begin function m_printf
	.type	m_printf,@function
m_printf:                               // @m_printf
// %bb.0:
	sub	sp, sp, #368
	stp	x29, x30, [sp, #272]            // 16-byte Folded Spill
	adrp	x8, :got:__stack_chk_guard
	mov	x9, sp
	str	x28, [sp, #288]                 // 8-byte Spill
	add	x29, sp, #272
	mov	x11, #-48                       // =0xffffffffffffffd0
	stp	x26, x25, [sp, #304]            // 16-byte Folded Spill
	movk	x11, #65408, lsl #32
	sub	x12, x29, #64
	stp	x24, x23, [sp, #320]            // 16-byte Folded Spill
	sub	x14, x29, #32
	mov	x17, #-3689348814741910324      // =0xcccccccccccccccc
	stp	x22, x21, [sp, #336]            // 16-byte Folded Spill
	orr	x13, x12, #0x1
	adrp	x10, .L.str.6
	add	x10, x10, :lo12:.L.str.6
	stp	x20, x19, [sp, #352]            // 16-byte Folded Spill
	sub	x15, x14, #1
	stp	x2, x3, [sp, #128]
	add	x2, x9, #128
	add	x9, sp, #128
	stp	x4, x5, [sp, #144]
	add	x4, x9, #48
	add	x5, x29, #96
	stp	x6, x7, [sp, #160]
	mov	w9, w0
	mov	w16, #45                        // =0x2d
	stp	q0, q1, [sp]
	movk	x17, #52429
	mov	w18, #10                        // =0xa
	ldr	x8, [x8, :got_lo12:__stack_chk_guard]
	stp	q2, q3, [sp, #32]
	adrp	x3, m_hex.h
	add	x3, x3, :lo12:m_hex.h
	stp	q4, q5, [sp, #64]
	ldr	x8, [x8]
	stp	q6, q7, [sp, #96]
	stur	x8, [x29, #-8]
	stp	x2, x11, [x29, #-80]
	adrp	x11, .L.str.8
	add	x11, x11, :lo12:.L.str.8
	stp	x5, x4, [x29, #-96]
	mov	w4, #48                         // =0x30
	adrp	x5, .L.str.7
	add	x5, x5, :lo12:.L.str.7
	b	.LBB1_3
.LBB1_1:                                //   in Loop: Header=BB1_3 Depth=1
	cbz	w8, .LBB1_199
.LBB1_2:                                //   in Loop: Header=BB1_3 Depth=1
	add	x1, x6, #1
.LBB1_3:                                // =>This Loop Header: Depth=1
                                        //     Child Loop BB1_6 Depth 2
                                        //     Child Loop BB1_81 Depth 2
                                        //     Child Loop BB1_83 Depth 2
                                        //     Child Loop BB1_71 Depth 2
                                        //     Child Loop BB1_119 Depth 2
                                        //     Child Loop BB1_123 Depth 2
                                        //     Child Loop BB1_126 Depth 2
                                        //     Child Loop BB1_77 Depth 2
                                        //     Child Loop BB1_108 Depth 2
                                        //     Child Loop BB1_179 Depth 2
                                        //     Child Loop BB1_183 Depth 2
                                        //     Child Loop BB1_186 Depth 2
                                        //     Child Loop BB1_32 Depth 2
                                        //     Child Loop BB1_189 Depth 2
                                        //     Child Loop BB1_193 Depth 2
                                        //     Child Loop BB1_196 Depth 2
                                        //     Child Loop BB1_96 Depth 2
                                        //     Child Loop BB1_169 Depth 2
                                        //     Child Loop BB1_173 Depth 2
                                        //     Child Loop BB1_176 Depth 2
                                        //     Child Loop BB1_102 Depth 2
                                        //     Child Loop BB1_155 Depth 2
                                        //     Child Loop BB1_159 Depth 2
                                        //     Child Loop BB1_162 Depth 2
                                        //     Child Loop BB1_61 Depth 2
                                        //     Child Loop BB1_131 Depth 2
                                        //     Child Loop BB1_135 Depth 2
                                        //     Child Loop BB1_138 Depth 2
                                        //     Child Loop BB1_46 Depth 2
                                        //     Child Loop BB1_141 Depth 2
                                        //     Child Loop BB1_145 Depth 2
                                        //     Child Loop BB1_148 Depth 2
	ldrb	w8, [x1]
	cmp	w8, #37
	b.eq	.LBB1_9
// %bb.4:                               //   in Loop: Header=BB1_3 Depth=1
	cbz	w8, .LBB1_199
// %bb.5:                               //   in Loop: Header=BB1_3 Depth=1
	mov	x2, xzr
	mov	x7, x1
	ands	w8, w8, #0xff
	b.eq	.LBB1_8
.LBB1_6:                                //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	cmp	w8, #37
	b.eq	.LBB1_8
// %bb.7:                               //   in Loop: Header=BB1_6 Depth=2
	ldrb	w8, [x7, #1]!
	add	x2, x2, #1
	ands	w8, w8, #0xff
	b.ne	.LBB1_6
.LBB1_8:                                //   in Loop: Header=BB1_3 Depth=1
	mov	x0, x9
	mov	w8, #64                         // =0x40
	//APP
	svc	#0
	//NO_APP
	ldrb	w8, [x7]
	cbnz	w8, .LBB1_10
	b	.LBB1_199
.LBB1_9:                                //   in Loop: Header=BB1_3 Depth=1
	mov	x7, x1
.LBB1_10:                               //   in Loop: Header=BB1_3 Depth=1
	mov	x6, x7
	ldrb	w8, [x6, #1]!
	cmp	w8, #111
	b.gt	.LBB1_17
// %bb.11:                              //   in Loop: Header=BB1_3 Depth=1
	cmp	w8, #99
	b.gt	.LBB1_23
// %bb.12:                              //   in Loop: Header=BB1_3 Depth=1
	cmp	w8, #37
	b.eq	.LBB1_57
// %bb.13:                              //   in Loop: Header=BB1_3 Depth=1
	cmp	w8, #99
	b.ne	.LBB1_1
// %bb.14:                              //   in Loop: Header=BB1_3 Depth=1
	ldursw	x8, [x29, #-72]
	tbz	w8, #31, .LBB1_65
// %bb.15:                              //   in Loop: Header=BB1_3 Depth=1
	add	w0, w8, #8
	cmn	w8, #8
	stur	w0, [x29, #-72]
	b.hi	.LBB1_65
// %bb.16:                              //   in Loop: Header=BB1_3 Depth=1
	ldur	x0, [x29, #-88]
	add	x8, x0, x8
	b	.LBB1_66
.LBB1_17:                               //   in Loop: Header=BB1_3 Depth=1
	cmp	w8, #116
	b.gt	.LBB1_36
// %bb.18:                              //   in Loop: Header=BB1_3 Depth=1
	cmp	w8, #112
	b.eq	.LBB1_50
// %bb.19:                              //   in Loop: Header=BB1_3 Depth=1
	cmp	w8, #115
	b.ne	.LBB1_2
// %bb.20:                              //   in Loop: Header=BB1_3 Depth=1
	ldursw	x8, [x29, #-72]
	tbz	w8, #31, .LBB1_75
// %bb.21:                              //   in Loop: Header=BB1_3 Depth=1
	add	w0, w8, #8
	cmn	w8, #8
	stur	w0, [x29, #-72]
	b.hi	.LBB1_75
// %bb.22:                              //   in Loop: Header=BB1_3 Depth=1
	ldur	x0, [x29, #-88]
	add	x0, x0, x8
	b	.LBB1_76
.LBB1_23:                               //   in Loop: Header=BB1_3 Depth=1
	cmp	w8, #100
	b.eq	.LBB1_42
// %bb.24:                              //   in Loop: Header=BB1_3 Depth=1
	cmp	w8, #108
	b.ne	.LBB1_2
// %bb.25:                              //   in Loop: Header=BB1_3 Depth=1
	ldrb	w8, [x7, #2]!
	mov	x6, x7
	cmp	w8, #120
	b.eq	.LBB1_89
// %bb.26:                              //   in Loop: Header=BB1_3 Depth=1
	cmp	w8, #117
	b.eq	.LBB1_85
// %bb.27:                              //   in Loop: Header=BB1_3 Depth=1
	cmp	w8, #100
	b.ne	.LBB1_2
// %bb.28:                              //   in Loop: Header=BB1_3 Depth=1
	ldursw	x8, [x29, #-72]
	tbz	w8, #31, .LBB1_105
// %bb.29:                              //   in Loop: Header=BB1_3 Depth=1
	add	w0, w8, #8
	cmn	w8, #8
	stur	w0, [x29, #-72]
	b.hi	.LBB1_105
// %bb.30:                              //   in Loop: Header=BB1_3 Depth=1
	ldur	x0, [x29, #-88]
	add	x8, x0, x8
	ldr	x1, [x8]
	tbz	x1, #63, .LBB1_106
.LBB1_31:                               //   in Loop: Header=BB1_3 Depth=1
	mov	x8, xzr
	neg	x7, x1
	sub	x21, x29, #32
	sub	x23, x14, #7
	sub	x22, x14, #15
	mov	w24, #1                         // =0x1
	sturb	w16, [x29, #-64]
.LBB1_32:                               //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	umulh	x0, x7, x17
	cmp	x7, #10
	mov	x1, x24
	mov	x20, x22
	mov	x19, x23
	mov	x2, x21
	add	x24, x24, #1
	add	x22, x22, #1
	add	x23, x23, #1
	add	x21, x21, #1
	lsr	x25, x0, #3
	mov	x0, x8
	add	x8, x8, #1
	msub	w26, w25, w18, w7
	orr	w7, w26, #0x30
	strb	w7, [x14, x0]
	mov	x7, x25
	b.hs	.LBB1_32
// %bb.33:                              //   in Loop: Header=BB1_3 Depth=1
	cbz	x8, .LBB1_197
// %bb.34:                              //   in Loop: Header=BB1_3 Depth=1
	cmp	x1, #8
	b.hs	.LBB1_166
// %bb.35:                              //   in Loop: Header=BB1_3 Depth=1
	mov	x7, xzr
	b	.LBB1_195
.LBB1_36:                               //   in Loop: Header=BB1_3 Depth=1
	cmp	w8, #117
	b.eq	.LBB1_53
// %bb.37:                              //   in Loop: Header=BB1_3 Depth=1
	cmp	w8, #120
	b.ne	.LBB1_2
// %bb.38:                              //   in Loop: Header=BB1_3 Depth=1
	ldursw	x8, [x29, #-72]
	tbz	w8, #31, .LBB1_79
// %bb.39:                              //   in Loop: Header=BB1_3 Depth=1
	add	w0, w8, #8
	cmn	w8, #8
	stur	w0, [x29, #-72]
	b.hi	.LBB1_79
// %bb.40:                              //   in Loop: Header=BB1_3 Depth=1
	ldur	x0, [x29, #-88]
	add	x8, x0, x8
	ldr	w1, [x8]
	cbnz	w1, .LBB1_80
.LBB1_41:                               //   in Loop: Header=BB1_3 Depth=1
	sturb	w4, [x29, #-64]
	mov	w2, #1                          // =0x1
	b	.LBB1_84
.LBB1_42:                               //   in Loop: Header=BB1_3 Depth=1
	ldursw	x8, [x29, #-72]
	tbz	w8, #31, .LBB1_58
// %bb.43:                              //   in Loop: Header=BB1_3 Depth=1
	add	w0, w8, #8
	cmn	w8, #8
	stur	w0, [x29, #-72]
	b.hi	.LBB1_58
// %bb.44:                              //   in Loop: Header=BB1_3 Depth=1
	ldur	x0, [x29, #-88]
	add	x8, x0, x8
	ldrsw	x1, [x8]
	tbz	w1, #31, .LBB1_59
.LBB1_45:                               //   in Loop: Header=BB1_3 Depth=1
	mov	x8, xzr
	neg	x7, x1
	sub	x21, x29, #32
	sub	x23, x14, #7
	sub	x22, x14, #15
	mov	w24, #1                         // =0x1
	sturb	w16, [x29, #-64]
.LBB1_46:                               //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	umulh	x0, x7, x17
	cmp	x7, #10
	mov	x1, x24
	mov	x20, x22
	mov	x19, x23
	mov	x2, x21
	add	x24, x24, #1
	add	x22, x22, #1
	add	x23, x23, #1
	add	x21, x21, #1
	lsr	x25, x0, #3
	mov	x0, x8
	add	x8, x8, #1
	msub	w26, w25, w18, w7
	orr	w7, w26, #0x30
	strb	w7, [x14, x0]
	mov	x7, x25
	b.hs	.LBB1_46
// %bb.47:                              //   in Loop: Header=BB1_3 Depth=1
	cbz	x8, .LBB1_149
// %bb.48:                              //   in Loop: Header=BB1_3 Depth=1
	cmp	x1, #8
	b.hs	.LBB1_116
// %bb.49:                              //   in Loop: Header=BB1_3 Depth=1
	mov	x7, xzr
	b	.LBB1_147
.LBB1_50:                               //   in Loop: Header=BB1_3 Depth=1
	ldursw	x8, [x29, #-72]
	tbz	w8, #31, .LBB1_67
// %bb.51:                              //   in Loop: Header=BB1_3 Depth=1
	add	w0, w8, #8
	cmn	w8, #8
	stur	w0, [x29, #-72]
	b.hi	.LBB1_67
// %bb.52:                              //   in Loop: Header=BB1_3 Depth=1
	ldur	x0, [x29, #-88]
	add	x8, x0, x8
	b	.LBB1_68
.LBB1_53:                               //   in Loop: Header=BB1_3 Depth=1
	ldursw	x8, [x29, #-72]
	tbz	w8, #31, .LBB1_69
// %bb.54:                              //   in Loop: Header=BB1_3 Depth=1
	add	w0, w8, #8
	cmn	w8, #8
	stur	w0, [x29, #-72]
	b.hi	.LBB1_69
// %bb.55:                              //   in Loop: Header=BB1_3 Depth=1
	ldur	x0, [x29, #-88]
	add	x8, x0, x8
	ldr	w1, [x8]
	cbnz	w1, .LBB1_70
.LBB1_56:                               //   in Loop: Header=BB1_3 Depth=1
	sturb	w4, [x29, #-64]
	mov	w2, #1                          // =0x1
	b	.LBB1_127
.LBB1_57:                               //   in Loop: Header=BB1_3 Depth=1
	mov	x0, x9
	mov	w8, #64                         // =0x40
	mov	x1, x10
	mov	w2, #1                          // =0x1
	//APP
	svc	#0
	//NO_APP
	add	x1, x6, #1
	b	.LBB1_3
.LBB1_58:                               //   in Loop: Header=BB1_3 Depth=1
	ldur	x8, [x29, #-96]
	add	x0, x8, #8
	stur	x0, [x29, #-96]
	ldrsw	x1, [x8]
	tbnz	w1, #31, .LBB1_45
.LBB1_59:                               //   in Loop: Header=BB1_3 Depth=1
	cbz	w1, .LBB1_93
// %bb.60:                              //   in Loop: Header=BB1_3 Depth=1
	mov	x2, xzr
	sub	x20, x29, #32
	sub	x22, x14, #7
	sub	x21, x14, #15
	mov	w23, #1                         // =0x1
.LBB1_61:                               //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	umulh	x8, x1, x17
	cmp	x1, #10
	mov	x19, x21
	mov	x7, x22
	mov	x0, x20
	add	x21, x21, #1
	add	x22, x22, #1
	add	x20, x20, #1
	lsr	x24, x8, #3
	mov	x8, x23
	add	x23, x23, #1
	msub	w25, w24, w18, w1
	orr	w1, w25, #0x30
	strb	w1, [x14, x2]
	add	x2, x2, #1
	mov	x1, x24
	b.hs	.LBB1_61
// %bb.62:                              //   in Loop: Header=BB1_3 Depth=1
	cbz	x2, .LBB1_139
// %bb.63:                              //   in Loop: Header=BB1_3 Depth=1
	cmp	x8, #8
	b.hs	.LBB1_114
// %bb.64:                              //   in Loop: Header=BB1_3 Depth=1
	mov	x1, xzr
	b	.LBB1_137
.LBB1_65:                               //   in Loop: Header=BB1_3 Depth=1
	ldur	x8, [x29, #-96]
	add	x0, x8, #8
	stur	x0, [x29, #-96]
.LBB1_66:                               //   in Loop: Header=BB1_3 Depth=1
	ldr	w8, [x8]
	mov	x0, x9
	sub	x1, x29, #32
	mov	w2, #1                          // =0x1
	sturb	w8, [x29, #-32]
	mov	w8, #64                         // =0x40
	//APP
	svc	#0
	//NO_APP
	add	x1, x6, #1
	b	.LBB1_3
.LBB1_67:                               //   in Loop: Header=BB1_3 Depth=1
	ldur	x8, [x29, #-96]
	add	x0, x8, #8
	stur	x0, [x29, #-96]
.LBB1_68:                               //   in Loop: Header=BB1_3 Depth=1
	ldr	x7, [x8]
	mov	x0, x9
	mov	w8, #64                         // =0x40
	mov	x1, x11
	mov	w2, #2                          // =0x2
	//APP
	svc	#0
	//NO_APP
	lsr	x19, x7, #60
	ubfx	x8, x7, #56, #4
	ubfx	x0, x7, #52, #4
	ubfx	x2, x7, #48, #4
	sturb	wzr, [x29, #-48]
	ldrb	w1, [x3, x19]
	ldrb	w8, [x3, x8]
	ldrb	w0, [x3, x0]
	ldrb	w2, [x3, x2]
	sturb	w1, [x29, #-64]
	ubfx	x1, x7, #44, #4
	sturb	w8, [x29, #-63]
	ubfx	x8, x7, #40, #4
	sturb	w0, [x29, #-62]
	ubfx	x0, x7, #36, #4
	ldrb	w1, [x3, x1]
	sturb	w2, [x29, #-61]
	ldrb	w8, [x3, x8]
	ubfx	x2, x7, #32, #4
	sturb	w1, [x29, #-60]
	ldrb	w0, [x3, x0]
	lsr	w1, w7, #28
	sturb	w8, [x29, #-59]
	ldrb	w8, [x3, x2]
	ubfx	x2, x7, #24, #4
	sturb	w0, [x29, #-58]
	ldrb	w0, [x3, x1]
	ubfx	x1, x7, #20, #4
	sturb	w8, [x29, #-57]
	ldrb	w8, [x3, x2]
	ubfx	x2, x7, #16, #4
	sturb	w0, [x29, #-56]
	ldrb	w0, [x3, x1]
	ubfx	x1, x7, #12, #4
	sturb	w8, [x29, #-55]
	ldrb	w8, [x3, x2]
	ubfx	x2, x7, #8, #4
	sturb	w0, [x29, #-54]
	ldrb	w0, [x3, x1]
	ubfx	x1, x7, #4, #4
	sturb	w8, [x29, #-53]
	ldrb	w8, [x3, x2]
	mov	w2, #16                         // =0x10
	sturb	w0, [x29, #-52]
	ldrb	w0, [x3, x1]
	and	x1, x7, #0xf
	sturb	w8, [x29, #-51]
	ldrb	w8, [x3, x1]
	sub	x1, x29, #64
	sturb	w0, [x29, #-50]
	mov	x0, x9
	sturb	w8, [x29, #-49]
	mov	w8, #64                         // =0x40
	//APP
	svc	#0
	//NO_APP
	add	x1, x6, #1
	b	.LBB1_3
.LBB1_69:                               //   in Loop: Header=BB1_3 Depth=1
	ldur	x8, [x29, #-96]
	add	x0, x8, #8
	stur	x0, [x29, #-96]
	ldr	w1, [x8]
	cbz	w1, .LBB1_56
.LBB1_70:                               //   in Loop: Header=BB1_3 Depth=1
	mov	x2, xzr
	sub	x20, x29, #32
	sub	x22, x14, #7
	sub	x21, x14, #15
	mov	w23, #1                         // =0x1
.LBB1_71:                               //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	umulh	x8, x1, x17
	cmp	x1, #10
	mov	x19, x21
	mov	x7, x22
	mov	x0, x20
	add	x21, x21, #1
	add	x22, x22, #1
	add	x20, x20, #1
	lsr	x24, x8, #3
	mov	x8, x23
	add	x23, x23, #1
	msub	w25, w24, w18, w1
	orr	w1, w25, #0x30
	strb	w1, [x14, x2]
	add	x2, x2, #1
	mov	x1, x24
	b.hs	.LBB1_71
// %bb.72:                              //   in Loop: Header=BB1_3 Depth=1
	cbz	x2, .LBB1_127
// %bb.73:                              //   in Loop: Header=BB1_3 Depth=1
	cmp	x8, #8
	b.hs	.LBB1_112
// %bb.74:                              //   in Loop: Header=BB1_3 Depth=1
	mov	x1, xzr
	b	.LBB1_125
.LBB1_75:                               //   in Loop: Header=BB1_3 Depth=1
	ldur	x0, [x29, #-96]
	add	x8, x0, #8
	stur	x8, [x29, #-96]
.LBB1_76:                               //   in Loop: Header=BB1_3 Depth=1
	ldr	x0, [x0]
	mov	x8, xzr
	cmp	x0, #0
	csel	x1, x5, x0, eq
.LBB1_77:                               //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldrb	w0, [x1, x8]
	add	x8, x8, #1
	cbnz	w0, .LBB1_77
// %bb.78:                              //   in Loop: Header=BB1_3 Depth=1
	mov	x0, x9
	sub	x2, x8, #1
	mov	w8, #64                         // =0x40
	//APP
	svc	#0
	//NO_APP
	add	x1, x6, #1
	b	.LBB1_3
.LBB1_79:                               //   in Loop: Header=BB1_3 Depth=1
	ldur	x8, [x29, #-96]
	add	x0, x8, #8
	stur	x0, [x29, #-96]
	ldr	w1, [x8]
	cbz	w1, .LBB1_41
.LBB1_80:                               //   in Loop: Header=BB1_3 Depth=1
	mov	x2, xzr
	mov	w7, #1                          // =0x1
.LBB1_81:                               //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	and	x19, x1, #0xf
	lsr	x1, x1, #4
	mov	x8, x2
	mov	x0, x7
	ldrb	w7, [x3, x19]
	add	x2, x2, #1
	strb	w7, [x14, x8]
	add	x7, x0, #1
	cbnz	x1, .LBB1_81
// %bb.82:                              //   in Loop: Header=BB1_3 Depth=1
	sub	x1, x29, #64
.LBB1_83:                               //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldrb	w7, [x15, x0]
	sub	x8, x8, #1
	sub	x0, x0, #1
	cmn	x8, #1
	strb	w7, [x1], #1
	b.ne	.LBB1_83
.LBB1_84:                               //   in Loop: Header=BB1_3 Depth=1
	strb	wzr, [x12, x2]
	mov	x0, x9
	sub	x1, x29, #64
	mov	w8, #64                         // =0x40
	//APP
	svc	#0
	//NO_APP
	add	x1, x6, #1
	b	.LBB1_3
.LBB1_85:                               //   in Loop: Header=BB1_3 Depth=1
	ldursw	x8, [x29, #-72]
	tbz	w8, #31, .LBB1_94
// %bb.86:                              //   in Loop: Header=BB1_3 Depth=1
	add	w0, w8, #8
	cmn	w8, #8
	stur	w0, [x29, #-72]
	b.hi	.LBB1_94
// %bb.87:                              //   in Loop: Header=BB1_3 Depth=1
	ldur	x0, [x29, #-88]
	add	x8, x0, x8
	ldr	x1, [x8]
	cbnz	x1, .LBB1_95
.LBB1_88:                               //   in Loop: Header=BB1_3 Depth=1
	sturb	w4, [x29, #-64]
	mov	w2, #1                          // =0x1
	b	.LBB1_177
.LBB1_89:                               //   in Loop: Header=BB1_3 Depth=1
	ldursw	x8, [x29, #-72]
	tbz	w8, #31, .LBB1_100
// %bb.90:                              //   in Loop: Header=BB1_3 Depth=1
	add	w0, w8, #8
	cmn	w8, #8
	stur	w0, [x29, #-72]
	b.hi	.LBB1_100
// %bb.91:                              //   in Loop: Header=BB1_3 Depth=1
	ldur	x0, [x29, #-88]
	add	x8, x0, x8
	ldr	x7, [x8]
	cbnz	x7, .LBB1_101
.LBB1_92:                               //   in Loop: Header=BB1_3 Depth=1
	sturb	w4, [x29, #-64]
	mov	w2, #1                          // =0x1
	b	.LBB1_163
.LBB1_93:                               //   in Loop: Header=BB1_3 Depth=1
	sturb	w4, [x29, #-64]
	mov	w2, #1                          // =0x1
	b	.LBB1_139
.LBB1_94:                               //   in Loop: Header=BB1_3 Depth=1
	ldur	x8, [x29, #-96]
	add	x0, x8, #8
	stur	x0, [x29, #-96]
	ldr	x1, [x8]
	cbz	x1, .LBB1_88
.LBB1_95:                               //   in Loop: Header=BB1_3 Depth=1
	mov	x2, xzr
	sub	x20, x29, #32
	sub	x22, x14, #7
	sub	x21, x14, #15
	mov	w23, #1                         // =0x1
.LBB1_96:                               //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	umulh	x8, x1, x17
	cmp	x1, #10
	mov	x19, x21
	mov	x7, x22
	mov	x0, x20
	add	x21, x21, #1
	add	x22, x22, #1
	add	x20, x20, #1
	lsr	x24, x8, #3
	mov	x8, x23
	add	x23, x23, #1
	msub	w25, w24, w18, w1
	orr	w1, w25, #0x30
	strb	w1, [x14, x2]
	add	x2, x2, #1
	mov	x1, x24
	b.hs	.LBB1_96
// %bb.97:                              //   in Loop: Header=BB1_3 Depth=1
	cbz	x2, .LBB1_177
// %bb.98:                              //   in Loop: Header=BB1_3 Depth=1
	cmp	x8, #8
	b.hs	.LBB1_152
// %bb.99:                              //   in Loop: Header=BB1_3 Depth=1
	mov	x1, xzr
	b	.LBB1_175
.LBB1_100:                              //   in Loop: Header=BB1_3 Depth=1
	ldur	x8, [x29, #-96]
	add	x0, x8, #8
	stur	x0, [x29, #-96]
	ldr	x7, [x8]
	cbz	x7, .LBB1_92
.LBB1_101:                              //   in Loop: Header=BB1_3 Depth=1
	mov	x2, xzr
	sub	x21, x29, #32
	sub	x22, x14, #7
	sub	x23, x14, #15
	mov	w24, #1                         // =0x1
	mov	w25, #1                         // =0x1
.LBB1_102:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	and	x0, x7, #0xf
	mov	x19, x22
	lsr	x7, x7, #4
	ldrb	w22, [x3, x0]
	mov	x1, x25
	mov	x8, x24
	mov	x20, x23
	mov	x0, x21
	strb	w22, [x14, x2]
	add	x2, x2, #1
	add	x25, x25, #1
	add	x24, x24, #1
	add	x23, x23, #1
	add	x22, x19, #1
	add	x21, x21, #1
	cbnz	x7, .LBB1_102
// %bb.103:                             //   in Loop: Header=BB1_3 Depth=1
	cmp	x1, #8
	b.hs	.LBB1_128
// %bb.104:                             //   in Loop: Header=BB1_3 Depth=1
	mov	x7, xzr
	b	.LBB1_161
.LBB1_105:                              //   in Loop: Header=BB1_3 Depth=1
	ldur	x8, [x29, #-96]
	add	x0, x8, #8
	stur	x0, [x29, #-96]
	ldr	x1, [x8]
	tbnz	x1, #63, .LBB1_31
.LBB1_106:                              //   in Loop: Header=BB1_3 Depth=1
	cbz	x1, .LBB1_151
// %bb.107:                             //   in Loop: Header=BB1_3 Depth=1
	mov	x2, xzr
	sub	x20, x29, #32
	sub	x22, x14, #7
	sub	x21, x14, #15
	mov	w23, #1                         // =0x1
.LBB1_108:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	umulh	x8, x1, x17
	cmp	x1, #10
	mov	x19, x21
	mov	x7, x22
	mov	x0, x20
	add	x21, x21, #1
	add	x22, x22, #1
	add	x20, x20, #1
	lsr	x24, x8, #3
	mov	x8, x23
	add	x23, x23, #1
	msub	w25, w24, w18, w1
	orr	w1, w25, #0x30
	strb	w1, [x14, x2]
	add	x2, x2, #1
	mov	x1, x24
	b.hs	.LBB1_108
// %bb.109:                             //   in Loop: Header=BB1_3 Depth=1
	cbz	x2, .LBB1_187
// %bb.110:                             //   in Loop: Header=BB1_3 Depth=1
	cmp	x8, #8
	b.hs	.LBB1_164
// %bb.111:                             //   in Loop: Header=BB1_3 Depth=1
	mov	x1, xzr
	b	.LBB1_185
.LBB1_112:                              //   in Loop: Header=BB1_3 Depth=1
	cmp	x8, #32
	b.hs	.LBB1_118
// %bb.113:                             //   in Loop: Header=BB1_3 Depth=1
	mov	x1, xzr
	b	.LBB1_122
.LBB1_114:                              //   in Loop: Header=BB1_3 Depth=1
	cmp	x8, #32
	b.hs	.LBB1_130
// %bb.115:                             //   in Loop: Header=BB1_3 Depth=1
	mov	x1, xzr
	b	.LBB1_134
.LBB1_116:                              //   in Loop: Header=BB1_3 Depth=1
	cmp	x1, #32
	b.hs	.LBB1_140
// %bb.117:                             //   in Loop: Header=BB1_3 Depth=1
	mov	x7, xzr
	b	.LBB1_144
.LBB1_118:                              //   in Loop: Header=BB1_3 Depth=1
	and	x20, x8, #0x18
	and	x1, x8, #0xffffffffffffffe0
	add	x21, x12, #16
	and	x22, x8, #0xffffffffffffffe0
.LBB1_119:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldp	q1, q0, [x19, #-16]
	sub	x22, x22, #32
	sub	x19, x19, #32
	rev64	v0.16b, v0.16b
	rev64	v1.16b, v1.16b
	ext	v0.16b, v0.16b, v0.16b, #8
	ext	v1.16b, v1.16b, v1.16b, #8
	stp	q0, q1, [x21, #-16]
	add	x21, x21, #32
	cbnz	x22, .LBB1_119
// %bb.120:                             //   in Loop: Header=BB1_3 Depth=1
	cmp	x8, x1
	b.eq	.LBB1_127
// %bb.121:                             //   in Loop: Header=BB1_3 Depth=1
	cbz	x20, .LBB1_125
.LBB1_122:                              //   in Loop: Header=BB1_3 Depth=1
	mov	x21, x1
	and	x1, x8, #0xfffffffffffffff8
	sub	x19, x21, x1
	add	x20, x12, x21
	sub	x7, x7, x21
.LBB1_123:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldr	d0, [x7], #-8
	adds	x19, x19, #8
	rev64	v0.8b, v0.8b
	str	d0, [x20], #8
	b.ne	.LBB1_123
// %bb.124:                             //   in Loop: Header=BB1_3 Depth=1
	cmp	x8, x1
	b.eq	.LBB1_127
.LBB1_125:                              //   in Loop: Header=BB1_3 Depth=1
	sub	x0, x0, x1
.LBB1_126:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldrb	w7, [x0], #-1
	strb	w7, [x12, x1]
	add	x1, x1, #1
	cmp	x8, x1
	b.ne	.LBB1_126
.LBB1_127:                              //   in Loop: Header=BB1_3 Depth=1
	strb	wzr, [x12, x2]
	mov	x0, x9
	sub	x1, x29, #64
	mov	w8, #64                         // =0x40
	//APP
	svc	#0
	//NO_APP
	add	x1, x6, #1
	b	.LBB1_3
.LBB1_128:                              //   in Loop: Header=BB1_3 Depth=1
	cmp	x1, #32
	b.hs	.LBB1_154
// %bb.129:                             //   in Loop: Header=BB1_3 Depth=1
	mov	x7, xzr
	b	.LBB1_158
.LBB1_130:                              //   in Loop: Header=BB1_3 Depth=1
	and	x20, x8, #0x18
	and	x1, x8, #0xffffffffffffffe0
	add	x21, x12, #16
	and	x22, x8, #0xffffffffffffffe0
.LBB1_131:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldp	q1, q0, [x19, #-16]
	sub	x22, x22, #32
	sub	x19, x19, #32
	rev64	v0.16b, v0.16b
	rev64	v1.16b, v1.16b
	ext	v0.16b, v0.16b, v0.16b, #8
	ext	v1.16b, v1.16b, v1.16b, #8
	stp	q0, q1, [x21, #-16]
	add	x21, x21, #32
	cbnz	x22, .LBB1_131
// %bb.132:                             //   in Loop: Header=BB1_3 Depth=1
	cmp	x8, x1
	b.eq	.LBB1_139
// %bb.133:                             //   in Loop: Header=BB1_3 Depth=1
	cbz	x20, .LBB1_137
.LBB1_134:                              //   in Loop: Header=BB1_3 Depth=1
	mov	x21, x1
	and	x1, x8, #0xfffffffffffffff8
	sub	x19, x21, x1
	add	x20, x12, x21
	sub	x7, x7, x21
.LBB1_135:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldr	d0, [x7], #-8
	adds	x19, x19, #8
	rev64	v0.8b, v0.8b
	str	d0, [x20], #8
	b.ne	.LBB1_135
// %bb.136:                             //   in Loop: Header=BB1_3 Depth=1
	cmp	x8, x1
	b.eq	.LBB1_139
.LBB1_137:                              //   in Loop: Header=BB1_3 Depth=1
	sub	x0, x0, x1
.LBB1_138:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldrb	w7, [x0], #-1
	strb	w7, [x12, x1]
	add	x1, x1, #1
	cmp	x8, x1
	b.ne	.LBB1_138
.LBB1_139:                              //   in Loop: Header=BB1_3 Depth=1
	strb	wzr, [x12, x2]
	b	.LBB1_150
.LBB1_140:                              //   in Loop: Header=BB1_3 Depth=1
	and	x21, x1, #0x18
	and	x7, x1, #0xffffffffffffffe0
	add	x22, x12, #17
	and	x23, x1, #0xffffffffffffffe0
.LBB1_141:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldp	q1, q0, [x20, #-16]
	sub	x23, x23, #32
	sub	x20, x20, #32
	rev64	v0.16b, v0.16b
	rev64	v1.16b, v1.16b
	ext	v0.16b, v0.16b, v0.16b, #8
	ext	v1.16b, v1.16b, v1.16b, #8
	stp	q0, q1, [x22, #-16]
	add	x22, x22, #32
	cbnz	x23, .LBB1_141
// %bb.142:                             //   in Loop: Header=BB1_3 Depth=1
	cmp	x1, x7
	b.eq	.LBB1_149
// %bb.143:                             //   in Loop: Header=BB1_3 Depth=1
	cbz	x21, .LBB1_147
.LBB1_144:                              //   in Loop: Header=BB1_3 Depth=1
	mov	x22, x7
	and	x7, x1, #0xfffffffffffffff8
	sub	x20, x22, x7
	add	x21, x13, x22
	sub	x19, x19, x22
.LBB1_145:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldr	d0, [x19], #-8
	adds	x20, x20, #8
	rev64	v0.8b, v0.8b
	str	d0, [x21], #8
	b.ne	.LBB1_145
// %bb.146:                             //   in Loop: Header=BB1_3 Depth=1
	cmp	x1, x7
	b.eq	.LBB1_149
.LBB1_147:                              //   in Loop: Header=BB1_3 Depth=1
	sub	x2, x2, x7
.LBB1_148:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldrb	w19, [x2], #-1
	strb	w19, [x13, x7]
	add	x7, x7, #1
	cmp	x1, x7
	b.ne	.LBB1_148
.LBB1_149:                              //   in Loop: Header=BB1_3 Depth=1
	strb	wzr, [x13, x8]
	add	x2, x0, #2
.LBB1_150:                              //   in Loop: Header=BB1_3 Depth=1
	mov	x0, x9
	sub	x1, x29, #64
	mov	w8, #64                         // =0x40
	//APP
	svc	#0
	//NO_APP
	add	x1, x6, #1
	b	.LBB1_3
.LBB1_151:                              //   in Loop: Header=BB1_3 Depth=1
	sturb	w4, [x29, #-64]
	mov	w2, #1                          // =0x1
	b	.LBB1_187
.LBB1_152:                              //   in Loop: Header=BB1_3 Depth=1
	cmp	x8, #32
	b.hs	.LBB1_168
// %bb.153:                             //   in Loop: Header=BB1_3 Depth=1
	mov	x1, xzr
	b	.LBB1_172
.LBB1_154:                              //   in Loop: Header=BB1_3 Depth=1
	and	x21, x1, #0x18
	and	x7, x1, #0x7fffffe0
	and	x22, x8, #0xffffffffffffffe0
	add	x23, x12, #16
.LBB1_155:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldp	q1, q0, [x20, #-16]
	sub	x22, x22, #32
	sub	x20, x20, #32
	rev64	v0.16b, v0.16b
	rev64	v1.16b, v1.16b
	ext	v0.16b, v0.16b, v0.16b, #8
	ext	v1.16b, v1.16b, v1.16b, #8
	stp	q0, q1, [x23, #-16]
	add	x23, x23, #32
	cbnz	x22, .LBB1_155
// %bb.156:                             //   in Loop: Header=BB1_3 Depth=1
	cmp	x1, x7
	b.eq	.LBB1_163
// %bb.157:                             //   in Loop: Header=BB1_3 Depth=1
	cbz	x21, .LBB1_161
.LBB1_158:                              //   in Loop: Header=BB1_3 Depth=1
	and	x20, x8, #0xfffffffffffffff8
	add	x21, x12, x7
	sub	x19, x19, x7
	sub	x20, x7, x20
	and	x7, x1, #0x7ffffff8
.LBB1_159:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldr	d0, [x19], #-8
	adds	x20, x20, #8
	rev64	v0.8b, v0.8b
	str	d0, [x21], #8
	b.ne	.LBB1_159
// %bb.160:                             //   in Loop: Header=BB1_3 Depth=1
	cmp	x1, x7
	b.eq	.LBB1_163
.LBB1_161:                              //   in Loop: Header=BB1_3 Depth=1
	sub	x0, x0, x7
.LBB1_162:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldrb	w1, [x0], #-1
	strb	w1, [x12, x7]
	add	x7, x7, #1
	cmp	x8, x7
	b.ne	.LBB1_162
.LBB1_163:                              //   in Loop: Header=BB1_3 Depth=1
	strb	wzr, [x12, x2]
	mov	x0, x9
	sub	x1, x29, #64
	mov	w8, #64                         // =0x40
	//APP
	svc	#0
	//NO_APP
	b	.LBB1_2
.LBB1_164:                              //   in Loop: Header=BB1_3 Depth=1
	cmp	x8, #32
	b.hs	.LBB1_178
// %bb.165:                             //   in Loop: Header=BB1_3 Depth=1
	mov	x1, xzr
	b	.LBB1_182
.LBB1_166:                              //   in Loop: Header=BB1_3 Depth=1
	cmp	x1, #32
	b.hs	.LBB1_188
// %bb.167:                             //   in Loop: Header=BB1_3 Depth=1
	mov	x7, xzr
	b	.LBB1_192
.LBB1_168:                              //   in Loop: Header=BB1_3 Depth=1
	and	x20, x8, #0x18
	and	x1, x8, #0xffffffffffffffe0
	add	x21, x12, #16
	and	x22, x8, #0xffffffffffffffe0
.LBB1_169:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldp	q1, q0, [x19, #-16]
	sub	x22, x22, #32
	sub	x19, x19, #32
	rev64	v0.16b, v0.16b
	rev64	v1.16b, v1.16b
	ext	v0.16b, v0.16b, v0.16b, #8
	ext	v1.16b, v1.16b, v1.16b, #8
	stp	q0, q1, [x21, #-16]
	add	x21, x21, #32
	cbnz	x22, .LBB1_169
// %bb.170:                             //   in Loop: Header=BB1_3 Depth=1
	cmp	x8, x1
	b.eq	.LBB1_177
// %bb.171:                             //   in Loop: Header=BB1_3 Depth=1
	cbz	x20, .LBB1_175
.LBB1_172:                              //   in Loop: Header=BB1_3 Depth=1
	mov	x21, x1
	and	x1, x8, #0xfffffffffffffff8
	sub	x19, x21, x1
	add	x20, x12, x21
	sub	x7, x7, x21
.LBB1_173:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldr	d0, [x7], #-8
	adds	x19, x19, #8
	rev64	v0.8b, v0.8b
	str	d0, [x20], #8
	b.ne	.LBB1_173
// %bb.174:                             //   in Loop: Header=BB1_3 Depth=1
	cmp	x8, x1
	b.eq	.LBB1_177
.LBB1_175:                              //   in Loop: Header=BB1_3 Depth=1
	sub	x0, x0, x1
.LBB1_176:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldrb	w7, [x0], #-1
	strb	w7, [x12, x1]
	add	x1, x1, #1
	cmp	x8, x1
	b.ne	.LBB1_176
.LBB1_177:                              //   in Loop: Header=BB1_3 Depth=1
	strb	wzr, [x12, x2]
	mov	x0, x9
	sub	x1, x29, #64
	mov	w8, #64                         // =0x40
	//APP
	svc	#0
	//NO_APP
	add	x1, x6, #1
	b	.LBB1_3
.LBB1_178:                              //   in Loop: Header=BB1_3 Depth=1
	and	x20, x8, #0x18
	and	x1, x8, #0xffffffffffffffe0
	add	x21, x12, #16
	and	x22, x8, #0xffffffffffffffe0
.LBB1_179:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldp	q1, q0, [x19, #-16]
	sub	x22, x22, #32
	sub	x19, x19, #32
	rev64	v0.16b, v0.16b
	rev64	v1.16b, v1.16b
	ext	v0.16b, v0.16b, v0.16b, #8
	ext	v1.16b, v1.16b, v1.16b, #8
	stp	q0, q1, [x21, #-16]
	add	x21, x21, #32
	cbnz	x22, .LBB1_179
// %bb.180:                             //   in Loop: Header=BB1_3 Depth=1
	cmp	x8, x1
	b.eq	.LBB1_187
// %bb.181:                             //   in Loop: Header=BB1_3 Depth=1
	cbz	x20, .LBB1_185
.LBB1_182:                              //   in Loop: Header=BB1_3 Depth=1
	mov	x21, x1
	and	x1, x8, #0xfffffffffffffff8
	sub	x19, x21, x1
	add	x20, x12, x21
	sub	x7, x7, x21
.LBB1_183:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldr	d0, [x7], #-8
	adds	x19, x19, #8
	rev64	v0.8b, v0.8b
	str	d0, [x20], #8
	b.ne	.LBB1_183
// %bb.184:                             //   in Loop: Header=BB1_3 Depth=1
	cmp	x8, x1
	b.eq	.LBB1_187
.LBB1_185:                              //   in Loop: Header=BB1_3 Depth=1
	sub	x0, x0, x1
.LBB1_186:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldrb	w7, [x0], #-1
	strb	w7, [x12, x1]
	add	x1, x1, #1
	cmp	x8, x1
	b.ne	.LBB1_186
.LBB1_187:                              //   in Loop: Header=BB1_3 Depth=1
	strb	wzr, [x12, x2]
	b	.LBB1_198
.LBB1_188:                              //   in Loop: Header=BB1_3 Depth=1
	and	x21, x1, #0x18
	and	x7, x1, #0xffffffffffffffe0
	add	x22, x12, #17
	and	x23, x1, #0xffffffffffffffe0
.LBB1_189:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldp	q1, q0, [x20, #-16]
	sub	x23, x23, #32
	sub	x20, x20, #32
	rev64	v0.16b, v0.16b
	rev64	v1.16b, v1.16b
	ext	v0.16b, v0.16b, v0.16b, #8
	ext	v1.16b, v1.16b, v1.16b, #8
	stp	q0, q1, [x22, #-16]
	add	x22, x22, #32
	cbnz	x23, .LBB1_189
// %bb.190:                             //   in Loop: Header=BB1_3 Depth=1
	cmp	x1, x7
	b.eq	.LBB1_197
// %bb.191:                             //   in Loop: Header=BB1_3 Depth=1
	cbz	x21, .LBB1_195
.LBB1_192:                              //   in Loop: Header=BB1_3 Depth=1
	mov	x22, x7
	and	x7, x1, #0xfffffffffffffff8
	sub	x20, x22, x7
	add	x21, x13, x22
	sub	x19, x19, x22
.LBB1_193:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldr	d0, [x19], #-8
	adds	x20, x20, #8
	rev64	v0.8b, v0.8b
	str	d0, [x21], #8
	b.ne	.LBB1_193
// %bb.194:                             //   in Loop: Header=BB1_3 Depth=1
	cmp	x1, x7
	b.eq	.LBB1_197
.LBB1_195:                              //   in Loop: Header=BB1_3 Depth=1
	sub	x2, x2, x7
.LBB1_196:                              //   Parent Loop BB1_3 Depth=1
                                        // =>  This Inner Loop Header: Depth=2
	ldrb	w19, [x2], #-1
	strb	w19, [x13, x7]
	add	x7, x7, #1
	cmp	x1, x7
	b.ne	.LBB1_196
.LBB1_197:                              //   in Loop: Header=BB1_3 Depth=1
	strb	wzr, [x13, x8]
	add	x2, x0, #2
.LBB1_198:                              //   in Loop: Header=BB1_3 Depth=1
	mov	x0, x9
	sub	x1, x29, #64
	mov	w8, #64                         // =0x40
	//APP
	svc	#0
	//NO_APP
	add	x1, x6, #1
	b	.LBB1_3
.LBB1_199:
	adrp	x8, :got:__stack_chk_guard
	ldr	x8, [x8, :got_lo12:__stack_chk_guard]
	ldur	x9, [x29, #-8]
	ldr	x8, [x8]
	cmp	x8, x9
	b.ne	.LBB1_201
// %bb.200:
	ldp	x20, x19, [sp, #352]            // 16-byte Folded Reload
	ldr	x28, [sp, #288]                 // 8-byte Reload
	ldp	x22, x21, [sp, #336]            // 16-byte Folded Reload
	ldp	x24, x23, [sp, #320]            // 16-byte Folded Reload
	ldp	x26, x25, [sp, #304]            // 16-byte Folded Reload
	ldp	x29, x30, [sp, #272]            // 16-byte Folded Reload
	add	sp, sp, #368
	ret
.LBB1_201:
	bl	__stack_chk_fail
.Lfunc_end1:
	.size	m_printf, .Lfunc_end1-m_printf
                                        // -- End function
	.globl	_minilib_c_start                // -- Begin function _minilib_c_start
	.p2align	2
	.type	_minilib_c_start,@function
_minilib_c_start:                       // @_minilib_c_start
// %bb.0:
	stp	x29, x30, [sp, #-16]!           // 16-byte Folded Spill
	mov	x1, x0
	mov	x29, sp
	ldr	w0, [x1], #8
	bl	app_main
	mov	w0, w0
	mov	w8, #94                         // =0x5e
	//APP
	svc	#0
	//NO_APP
.Lfunc_end2:
	.size	_minilib_c_start, .Lfunc_end2-_minilib_c_start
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
m_hex.h:
	.asciz	"0123456789abcdef"
	.size	m_hex.h, 17

	.ident	"clang version 23.1.7"
	.section	".note.GNU-stack","",@progbits
	.addrsig
