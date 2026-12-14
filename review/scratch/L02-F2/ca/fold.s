	.arch armv8.5-a
	.build_version macos,  27, 0
	.text
	.align	2
	.p2align 5,,15
	.globl __Z7q_smallv
__Z7q_smallv:
LFB7700:
	mov	x0, -1
	mov	x1, 9223372036854775807
	ret
LFE7700:
	.align	2
	.p2align 5,,15
	.globl __Z5q_bigv
__Z5q_bigv:
LFB7714:
	mov	x0, 16777215
	mov	x1, 0
	ret
LFE7714:
	.align	2
	.p2align 5,,15
	.globl __Z9raw_smallv
__Z9raw_smallv:
LFB7715:
	mov	x0, -1
	mov	x1, 9223372036854775807
	ret
LFE7715:
	.align	2
	.p2align 5,,15
	.globl __Z7raw_bigv
__Z7raw_bigv:
LFB7716:
	mov	x0, 16777215
	mov	x1, 0
	ret
LFE7716:
	.align	2
	.p2align 5,,15
	.globl __Z3q64v
__Z3q64v:
LFB7717:
	mov	x0, 6148914691236517205
	ret
LFE7717:
	.section __TEXT,__text_startup,regular,pure_instructions
	.align	2
	.p2align 5,,15
	.globl _main
_main:
LFB7728:
	stp	x29, x30, [sp, -16]!
LCFI0:
	mov	x29, sp
LCFI1:
	bl	__Z7q_smallv
	mov	x2, x0
	bl	__Z5q_bigv
	add	w2, w0, w2
	bl	__Z9raw_smallv
	mov	x3, x0
	bl	__Z7raw_bigv
	add	w3, w0, w3
	bl	__Z3q64v
	add	w0, w2, w0
	ldp	x29, x30, [sp], 16
LCFI2:
	add	w0, w0, w3
	and	w0, w0, 1
	ret
LFE7728:
	.section	__TEXT,__StaticInit,regular,pure_instructions
	.align	2
	.p2align 5,,15
__GLOBAL__sub_I_fold.cpp:
LFB9226:
	adrp	x1, __ZStL8__ioinit@PAGE
	stp	x29, x30, [sp, -32]!
LCFI3:
	mov	x29, sp
LCFI4:
	add	x1, x1, __ZStL8__ioinit@PAGEOFF;
	mov	x0, x1
	str	x1, [x29, 24]
	bl	__ZNSt8ios_base4InitC1Ev
	adrp	x2, ___dso_handle@PAGE
	ldr	x1, [x29, 24]
	add	x2, x2, ___dso_handle@PAGEOFF;
	ldp	x29, x30, [sp], 32
LCFI5:
	adrp	x0, __ZNSt8ios_base4InitD1Ev@GOTPAGE
	ldr	x0, [x0, __ZNSt8ios_base4InitD1Ev@GOTPAGEOFF]
	b	___cxa_atexit
LFE9226:
	.zerofill __DATA,__bss,__ZStL8__ioinit,1,0
	.section __TEXT,__eh_frame,coalesced,no_toc+strip_static_syms+live_support
EH_frame1:
	.set L$set$0,LECIE1-LSCIE1
	.long L$set$0
LSCIE1:
	.long	0
	.byte	0x3
	.ascii "zR\0"
	.uleb128 0x1
	.sleb128 -8
	.uleb128 0x1e
	.uleb128 0x1
	.byte	0x10
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.align	3
LECIE1:
LSFDE1:
	.set L$set$1,LEFDE1-LASFDE1
	.long L$set$1
LASFDE1:
	.long	LASFDE1-EH_frame1
	.quad	LFB7700-.
	.set L$set$2,LFE7700-LFB7700
	.quad L$set$2
	.uleb128 0
	.align	3
LEFDE1:
LSFDE3:
	.set L$set$3,LEFDE3-LASFDE3
	.long L$set$3
LASFDE3:
	.long	LASFDE3-EH_frame1
	.quad	LFB7714-.
	.set L$set$4,LFE7714-LFB7714
	.quad L$set$4
	.uleb128 0
	.align	3
LEFDE3:
LSFDE5:
	.set L$set$5,LEFDE5-LASFDE5
	.long L$set$5
LASFDE5:
	.long	LASFDE5-EH_frame1
	.quad	LFB7715-.
	.set L$set$6,LFE7715-LFB7715
	.quad L$set$6
	.uleb128 0
	.align	3
LEFDE5:
LSFDE7:
	.set L$set$7,LEFDE7-LASFDE7
	.long L$set$7
LASFDE7:
	.long	LASFDE7-EH_frame1
	.quad	LFB7716-.
	.set L$set$8,LFE7716-LFB7716
	.quad L$set$8
	.uleb128 0
	.align	3
LEFDE7:
LSFDE9:
	.set L$set$9,LEFDE9-LASFDE9
	.long L$set$9
LASFDE9:
	.long	LASFDE9-EH_frame1
	.quad	LFB7717-.
	.set L$set$10,LFE7717-LFB7717
	.quad L$set$10
	.uleb128 0
	.align	3
LEFDE9:
LSFDE11:
	.set L$set$11,LEFDE11-LASFDE11
	.long L$set$11
LASFDE11:
	.long	LASFDE11-EH_frame1
	.quad	LFB7728-.
	.set L$set$12,LFE7728-LFB7728
	.quad L$set$12
	.uleb128 0
	.byte	0x4
	.set L$set$13,LCFI0-LFB7728
	.long L$set$13
	.byte	0xe
	.uleb128 0x10
	.byte	0x9d
	.uleb128 0x2
	.byte	0x9e
	.uleb128 0x1
	.byte	0x4
	.set L$set$14,LCFI1-LCFI0
	.long L$set$14
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$15,LCFI2-LCFI1
	.long L$set$15
	.byte	0xde
	.byte	0xdd
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.align	3
LEFDE11:
LSFDE13:
	.set L$set$16,LEFDE13-LASFDE13
	.long L$set$16
LASFDE13:
	.long	LASFDE13-EH_frame1
	.quad	LFB9226-.
	.set L$set$17,LFE9226-LFB9226
	.quad L$set$17
	.uleb128 0
	.byte	0x4
	.set L$set$18,LCFI3-LFB9226
	.long L$set$18
	.byte	0xe
	.uleb128 0x20
	.byte	0x9d
	.uleb128 0x4
	.byte	0x9e
	.uleb128 0x3
	.byte	0x4
	.set L$set$19,LCFI4-LCFI3
	.long L$set$19
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$20,LCFI5-LCFI4
	.long L$set$20
	.byte	0xde
	.byte	0xdd
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.align	3
LEFDE13:
	.private_extern ___dso_handle
	.ident	"GCC: (Homebrew GCC 16.2.0) 16.2.0"
	.mod_init_func
_Mod.init:
	.align	3
	.quad	__GLOBAL__sub_I_fold.cpp
	.subsections_via_symbols
