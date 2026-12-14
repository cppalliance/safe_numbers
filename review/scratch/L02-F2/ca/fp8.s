	.arch armv8.5-a
	.build_version macos,  27, 0
	.text
	.section __TEXT,__text_cold,regular,pure_instructions
	.align	2
	.globl __ZNK5boost10wrapexceptISt15underflow_errorE7rethrowEv
	.weak_definition __ZNK5boost10wrapexceptISt15underflow_errorE7rethrowEv
__ZNK5boost10wrapexceptISt15underflow_errorE7rethrowEv:
LFB9099:
	stp	x29, x30, [sp, -48]!
LCFI0:
	mov	x29, sp
LCFI1:
	str	x21, [sp, 32]
LCFI2:
	mov	x21, x0
	mov	x0, 64
	stp	x19, x20, [sp, 16]
LCFI3:
	bl	___cxa_allocate_exception
	mov	x19, x0
	mov	x20, x0
	adrp	x0, __ZTVN5boost16exception_detail10clone_baseE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost16exception_detail10clone_baseE@GOTPAGEOFF]
	add	x1, x21, 8
	add	x0, x0, 16
	str	x0, [x20], 8
	mov	x0, x20
	bl	__ZNSt13runtime_errorC2ERKS_
	adrp	x0, __ZTVSt15underflow_error@GOTPAGE
	ldr	x0, [x0, __ZTVSt15underflow_error@GOTPAGEOFF]
	adrp	x1, __ZTVN5boost9exceptionE@GOTPAGE
	ldr	x1, [x1, __ZTVN5boost9exceptionE@GOTPAGEOFF]
	add	x0, x0, 16
	str	x0, [x19, 8]
	add	x1, x1, 16
	ldr	x0, [x21, 32]
	stp	x1, x0, [x19, 24]
	cbnz	x0, L2
L3:
	ldr	q31, [x21, 40]
	adrp	x0, __ZTVN5boost10wrapexceptISt15underflow_errorEE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost10wrapexceptISt15underflow_errorEE@GOTPAGEOFF]
	str	q31, [x19, 40]
	ldr	d31, [x21, 56]
	add	x1, x0, 16
	add	x2, x0, 64
	add	x0, x0, 104
	stp	x1, x2, [x19]
	adrp	x2, __ZN5boost10wrapexceptISt15underflow_errorED1Ev@GOTPAGE
	ldr	x2, [x2, __ZN5boost10wrapexceptISt15underflow_errorED1Ev@GOTPAGEOFF]
	str	x0, [x19, 24]
	mov	x0, x19
	adrp	x1, __ZTIN5boost10wrapexceptISt15underflow_errorEE@GOTPAGE
	ldr	x1, [x1, __ZTIN5boost10wrapexceptISt15underflow_errorEE@GOTPAGEOFF]
	str	d31, [x19, 56]
LEHB0:
	bl	___cxa_throw
LEHE0:
L2:
	ldr	x1, [x0]
	ldr	x1, [x1, 24]
LEHB1:
	blr	x1
LEHE1:
	b	L3
L5:
	mov	x21, x0
	mov	x0, x20
	bl	__ZNSt15underflow_errorD2Ev
	mov	x0, x19
	bl	___cxa_free_exception
	mov	x0, x21
LEHB2:
	bl	__Unwind_Resume
LEHE2:
LFE9099:
	.section __TEXT,__gcc_except_tab
	.p2align	2
GCC_except_table0:
LLSDA9099:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 LLSDACSE9099-LLSDACSB9099
LLSDACSB9099:
	.uleb128 LEHB0-LFB9099
	.uleb128 LEHE0-LEHB0
	.uleb128 0
	.uleb128 0
	.uleb128 LEHB1-LFB9099
	.uleb128 LEHE1-LEHB1
	.uleb128 L5-LFB9099
	.uleb128 0
	.uleb128 LEHB2-LFB9099
	.uleb128 LEHE2-LEHB2
	.uleb128 0
	.uleb128 0
LLSDACSE9099:
	.section __TEXT,__text_cold,regular,pure_instructions
	.align	2
	.globl __ZNK5boost10wrapexceptISt12domain_errorE7rethrowEv
	.weak_definition __ZNK5boost10wrapexceptISt12domain_errorE7rethrowEv
__ZNK5boost10wrapexceptISt12domain_errorE7rethrowEv:
LFB9109:
	stp	x29, x30, [sp, -48]!
LCFI4:
	mov	x29, sp
LCFI5:
	str	x21, [sp, 32]
LCFI6:
	mov	x21, x0
	mov	x0, 64
	stp	x19, x20, [sp, 16]
LCFI7:
	bl	___cxa_allocate_exception
	mov	x19, x0
	mov	x20, x0
	adrp	x0, __ZTVN5boost16exception_detail10clone_baseE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost16exception_detail10clone_baseE@GOTPAGEOFF]
	add	x1, x21, 8
	add	x0, x0, 16
	str	x0, [x20], 8
	mov	x0, x20
	bl	__ZNSt11logic_errorC2ERKS_
	adrp	x0, __ZTVSt12domain_error@GOTPAGE
	ldr	x0, [x0, __ZTVSt12domain_error@GOTPAGEOFF]
	adrp	x1, __ZTVN5boost9exceptionE@GOTPAGE
	ldr	x1, [x1, __ZTVN5boost9exceptionE@GOTPAGEOFF]
	add	x0, x0, 16
	str	x0, [x19, 8]
	add	x1, x1, 16
	ldr	x0, [x21, 32]
	stp	x1, x0, [x19, 24]
	cbnz	x0, L9
L10:
	ldr	q31, [x21, 40]
	adrp	x0, __ZTVN5boost10wrapexceptISt12domain_errorEE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost10wrapexceptISt12domain_errorEE@GOTPAGEOFF]
	str	q31, [x19, 40]
	ldr	d31, [x21, 56]
	add	x1, x0, 16
	add	x2, x0, 64
	add	x0, x0, 104
	stp	x1, x2, [x19]
	adrp	x2, __ZN5boost10wrapexceptISt12domain_errorED1Ev@GOTPAGE
	ldr	x2, [x2, __ZN5boost10wrapexceptISt12domain_errorED1Ev@GOTPAGEOFF]
	str	x0, [x19, 24]
	mov	x0, x19
	adrp	x1, __ZTIN5boost10wrapexceptISt12domain_errorEE@GOTPAGE
	ldr	x1, [x1, __ZTIN5boost10wrapexceptISt12domain_errorEE@GOTPAGEOFF]
	str	d31, [x19, 56]
LEHB3:
	bl	___cxa_throw
LEHE3:
L9:
	ldr	x1, [x0]
	ldr	x1, [x1, 24]
LEHB4:
	blr	x1
LEHE4:
	b	L10
L12:
	mov	x21, x0
	mov	x0, x20
	bl	__ZNSt12domain_errorD2Ev
	mov	x0, x19
	bl	___cxa_free_exception
	mov	x0, x21
LEHB5:
	bl	__Unwind_Resume
LEHE5:
LFE9109:
	.section __TEXT,__gcc_except_tab
	.p2align	2
GCC_except_table1:
LLSDA9109:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 LLSDACSE9109-LLSDACSB9109
LLSDACSB9109:
	.uleb128 LEHB3-LFB9109
	.uleb128 LEHE3-LEHB3
	.uleb128 0
	.uleb128 0
	.uleb128 LEHB4-LFB9109
	.uleb128 LEHE4-LEHB4
	.uleb128 L12-LFB9109
	.uleb128 0
	.uleb128 LEHB5-LFB9109
	.uleb128 LEHE5-LEHB5
	.uleb128 0
	.uleb128 0
LLSDACSE9109:
	.section __TEXT,__text_cold,regular,pure_instructions
	.text
	.align	2
	.p2align 5,,15
	.globl __ZN5boost10wrapexceptISt12domain_errorED1Ev
	.weak_definition __ZN5boost10wrapexceptISt12domain_errorED1Ev
__ZN5boost10wrapexceptISt12domain_errorED1Ev:
LFB8027:
	mov	x1, x0
	adrp	x0, __ZTVN5boost10wrapexceptISt12domain_errorEE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost10wrapexceptISt12domain_errorEE@GOTPAGEOFF]
	add	x2, x0, 16
	add	x0, x0, 64
	stp	x2, x0, [x1]
	adrp	x0, __ZTVN5boost9exceptionE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost9exceptionE@GOTPAGEOFF]
	add	x0, x0, 16
	str	x0, [x1, 24]
	ldr	x0, [x1, 32]
	cbz	x0, L20
	stp	x29, x30, [sp, -32]!
LCFI8:
	mov	x29, sp
LCFI9:
	ldr	x2, [x0]
	str	x1, [x29, 24]
	ldr	x2, [x2, 32]
	blr	x2
	ldr	x1, [x29, 24]
	ldp	x29, x30, [sp], 32
LCFI10:
	add	x0, x1, 8
LEHB6:
	b	__ZNSt12domain_errorD2Ev
	.p2align 2,,3
L20:
	add	x0, x1, 8
	b	__ZNSt12domain_errorD2Ev
LEHE6:
LFE8027:
	.section __TEXT,__gcc_except_tab
	.p2align	2
GCC_except_table2:
LLSDA8027:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 LLSDACSE8027-LLSDACSB8027
LLSDACSB8027:
	.uleb128 LEHB6-LFB8027
	.uleb128 LEHE6-LEHB6
	.uleb128 0
	.uleb128 0
LLSDACSE8027:
	.text
	.align	2
	.p2align 5,,15
	.globl __ZN5boost10wrapexceptISt15underflow_errorED1Ev
	.weak_definition __ZN5boost10wrapexceptISt15underflow_errorED1Ev
__ZN5boost10wrapexceptISt15underflow_errorED1Ev:
LFB8037:
	mov	x1, x0
	adrp	x0, __ZTVN5boost10wrapexceptISt15underflow_errorEE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost10wrapexceptISt15underflow_errorEE@GOTPAGEOFF]
	add	x2, x0, 16
	add	x0, x0, 64
	stp	x2, x0, [x1]
	adrp	x0, __ZTVN5boost9exceptionE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost9exceptionE@GOTPAGEOFF]
	add	x0, x0, 16
	str	x0, [x1, 24]
	ldr	x0, [x1, 32]
	cbz	x0, L29
	stp	x29, x30, [sp, -32]!
LCFI11:
	mov	x29, sp
LCFI12:
	ldr	x2, [x0]
	str	x1, [x29, 24]
	ldr	x2, [x2, 32]
	blr	x2
	ldr	x1, [x29, 24]
	ldp	x29, x30, [sp], 32
LCFI13:
	add	x0, x1, 8
LEHB7:
	b	__ZNSt15underflow_errorD2Ev
	.p2align 2,,3
L29:
	add	x0, x1, 8
	b	__ZNSt15underflow_errorD2Ev
LEHE7:
LFE8037:
	.section __TEXT,__gcc_except_tab
	.p2align	2
GCC_except_table3:
LLSDA8037:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 LLSDACSE8037-LLSDACSB8037
LLSDACSB8037:
	.uleb128 LEHB7-LFB8037
	.uleb128 LEHE7-LEHB7
	.uleb128 0
	.uleb128 0
LLSDACSE8037:
	.text
	.align	2
	.p2align 5,,15
	.globl __ZThn8_N5boost10wrapexceptISt12domain_errorED1Ev
	.weak_definition __ZThn8_N5boost10wrapexceptISt12domain_errorED1Ev
__ZThn8_N5boost10wrapexceptISt12domain_errorED1Ev:
LFB9232:
	mov	x1, x0
	adrp	x0, __ZTVN5boost10wrapexceptISt12domain_errorEE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost10wrapexceptISt12domain_errorEE@GOTPAGEOFF]
	add	x2, x0, 16
	add	x0, x0, 64
	stp	x2, x0, [x1, -8]
	adrp	x0, __ZTVN5boost9exceptionE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost9exceptionE@GOTPAGEOFF]
	add	x0, x0, 16
	str	x0, [x1, 16]
	ldr	x0, [x1, 24]
	cbz	x0, L38
	stp	x29, x30, [sp, -32]!
LCFI14:
	mov	x29, sp
LCFI15:
	ldr	x2, [x0]
	str	x1, [x29, 24]
	ldr	x2, [x2, 32]
	blr	x2
	ldr	x1, [x29, 24]
	ldp	x29, x30, [sp], 32
LCFI16:
	mov	x0, x1
LEHB8:
	b	__ZNSt12domain_errorD2Ev
	.p2align 2,,3
L38:
	mov	x0, x1
	b	__ZNSt12domain_errorD2Ev
LEHE8:
LFE9232:
	.section __TEXT,__gcc_except_tab
	.p2align	2
GCC_except_table4:
LLSDA9232:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 LLSDACSE9232-LLSDACSB9232
LLSDACSB9232:
	.uleb128 LEHB8-LFB9232
	.uleb128 LEHE8-LEHB8
	.uleb128 0
	.uleb128 0
LLSDACSE9232:
	.text
	.align	2
	.p2align 5,,15
	.globl __ZThn24_N5boost10wrapexceptISt12domain_errorED1Ev
	.weak_definition __ZThn24_N5boost10wrapexceptISt12domain_errorED1Ev
__ZThn24_N5boost10wrapexceptISt12domain_errorED1Ev:
LFB9233:
	mov	x1, x0
	adrp	x0, __ZTVN5boost10wrapexceptISt12domain_errorEE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost10wrapexceptISt12domain_errorEE@GOTPAGEOFF]
	add	x2, x0, 16
	add	x0, x0, 64
	stp	x2, x0, [x1, -24]
	adrp	x0, __ZTVN5boost9exceptionE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost9exceptionE@GOTPAGEOFF]
	add	x0, x0, 16
	str	x0, [x1]
	ldr	x0, [x1, 8]
	cbz	x0, L47
	stp	x29, x30, [sp, -32]!
LCFI17:
	mov	x29, sp
LCFI18:
	ldr	x2, [x0]
	str	x1, [x29, 24]
	ldr	x2, [x2, 32]
	blr	x2
	ldr	x1, [x29, 24]
	ldp	x29, x30, [sp], 32
LCFI19:
	sub	x0, x1, #16
LEHB9:
	b	__ZNSt12domain_errorD2Ev
	.p2align 2,,3
L47:
	sub	x0, x1, #16
	b	__ZNSt12domain_errorD2Ev
LEHE9:
LFE9233:
	.section __TEXT,__gcc_except_tab
	.p2align	2
GCC_except_table5:
LLSDA9233:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 LLSDACSE9233-LLSDACSB9233
LLSDACSB9233:
	.uleb128 LEHB9-LFB9233
	.uleb128 LEHE9-LEHB9
	.uleb128 0
	.uleb128 0
LLSDACSE9233:
	.text
	.align	2
	.p2align 5,,15
	.globl __ZThn8_N5boost10wrapexceptISt15underflow_errorED1Ev
	.weak_definition __ZThn8_N5boost10wrapexceptISt15underflow_errorED1Ev
__ZThn8_N5boost10wrapexceptISt15underflow_errorED1Ev:
LFB9234:
	mov	x1, x0
	adrp	x0, __ZTVN5boost10wrapexceptISt15underflow_errorEE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost10wrapexceptISt15underflow_errorEE@GOTPAGEOFF]
	add	x2, x0, 16
	add	x0, x0, 64
	stp	x2, x0, [x1, -8]
	adrp	x0, __ZTVN5boost9exceptionE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost9exceptionE@GOTPAGEOFF]
	add	x0, x0, 16
	str	x0, [x1, 16]
	ldr	x0, [x1, 24]
	cbz	x0, L56
	stp	x29, x30, [sp, -32]!
LCFI20:
	mov	x29, sp
LCFI21:
	ldr	x2, [x0]
	str	x1, [x29, 24]
	ldr	x2, [x2, 32]
	blr	x2
	ldr	x1, [x29, 24]
	ldp	x29, x30, [sp], 32
LCFI22:
	mov	x0, x1
LEHB10:
	b	__ZNSt15underflow_errorD2Ev
	.p2align 2,,3
L56:
	mov	x0, x1
	b	__ZNSt15underflow_errorD2Ev
LEHE10:
LFE9234:
	.section __TEXT,__gcc_except_tab
	.p2align	2
GCC_except_table6:
LLSDA9234:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 LLSDACSE9234-LLSDACSB9234
LLSDACSB9234:
	.uleb128 LEHB10-LFB9234
	.uleb128 LEHE10-LEHB10
	.uleb128 0
	.uleb128 0
LLSDACSE9234:
	.text
	.align	2
	.p2align 5,,15
	.globl __ZThn24_N5boost10wrapexceptISt15underflow_errorED1Ev
	.weak_definition __ZThn24_N5boost10wrapexceptISt15underflow_errorED1Ev
__ZThn24_N5boost10wrapexceptISt15underflow_errorED1Ev:
LFB9235:
	mov	x1, x0
	adrp	x0, __ZTVN5boost10wrapexceptISt15underflow_errorEE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost10wrapexceptISt15underflow_errorEE@GOTPAGEOFF]
	add	x2, x0, 16
	add	x0, x0, 64
	stp	x2, x0, [x1, -24]
	adrp	x0, __ZTVN5boost9exceptionE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost9exceptionE@GOTPAGEOFF]
	add	x0, x0, 16
	str	x0, [x1]
	ldr	x0, [x1, 8]
	cbz	x0, L65
	stp	x29, x30, [sp, -32]!
LCFI23:
	mov	x29, sp
LCFI24:
	ldr	x2, [x0]
	str	x1, [x29, 24]
	ldr	x2, [x2, 32]
	blr	x2
	ldr	x1, [x29, 24]
	ldp	x29, x30, [sp], 32
LCFI25:
	sub	x0, x1, #16
LEHB11:
	b	__ZNSt15underflow_errorD2Ev
	.p2align 2,,3
L65:
	sub	x0, x1, #16
	b	__ZNSt15underflow_errorD2Ev
LEHE11:
LFE9235:
	.section __TEXT,__gcc_except_tab
	.p2align	2
GCC_except_table7:
LLSDA9235:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 LLSDACSE9235-LLSDACSB9235
LLSDACSB9235:
	.uleb128 LEHB11-LFB9235
	.uleb128 LEHE11-LEHB11
	.uleb128 0
	.uleb128 0
LLSDACSE9235:
	.text
	.align	2
	.p2align 5,,15
	.globl __ZN5boost10wrapexceptISt12domain_errorED0Ev
	.weak_definition __ZN5boost10wrapexceptISt12domain_errorED0Ev
__ZN5boost10wrapexceptISt12domain_errorED0Ev:
LFB8028:
	stp	x29, x30, [sp, -32]!
LCFI26:
	mov	x29, sp
LCFI27:
	str	x19, [sp, 16]
LCFI28:
	mov	x19, x0
	adrp	x0, __ZTVN5boost10wrapexceptISt12domain_errorEE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost10wrapexceptISt12domain_errorEE@GOTPAGEOFF]
	add	x1, x0, 16
	add	x0, x0, 64
	stp	x1, x0, [x19]
	adrp	x0, __ZTVN5boost9exceptionE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost9exceptionE@GOTPAGEOFF]
	add	x0, x0, 16
	str	x0, [x19, 24]
	ldr	x0, [x19, 32]
	cbz	x0, L69
	ldr	x1, [x0]
	ldr	x1, [x1, 32]
	blr	x1
L69:
	add	x0, x19, 8
	bl	__ZNSt12domain_errorD2Ev
	mov	x0, x19
	ldr	x19, [sp, 16]
	mov	x1, 64
	ldp	x29, x30, [sp], 32
LCFI29:
LEHB12:
	b	__ZdlPvm
LEHE12:
LFE8028:
	.section __TEXT,__gcc_except_tab
	.p2align	2
GCC_except_table8:
LLSDA8028:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 LLSDACSE8028-LLSDACSB8028
LLSDACSB8028:
	.uleb128 LEHB12-LFB8028
	.uleb128 LEHE12-LEHB12
	.uleb128 0
	.uleb128 0
LLSDACSE8028:
	.text
	.align	2
	.p2align 5,,15
	.globl __ZN5boost10wrapexceptISt15underflow_errorED0Ev
	.weak_definition __ZN5boost10wrapexceptISt15underflow_errorED0Ev
__ZN5boost10wrapexceptISt15underflow_errorED0Ev:
LFB8038:
	stp	x29, x30, [sp, -32]!
LCFI30:
	mov	x29, sp
LCFI31:
	str	x19, [sp, 16]
LCFI32:
	mov	x19, x0
	adrp	x0, __ZTVN5boost10wrapexceptISt15underflow_errorEE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost10wrapexceptISt15underflow_errorEE@GOTPAGEOFF]
	add	x1, x0, 16
	add	x0, x0, 64
	stp	x1, x0, [x19]
	adrp	x0, __ZTVN5boost9exceptionE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost9exceptionE@GOTPAGEOFF]
	add	x0, x0, 16
	str	x0, [x19, 24]
	ldr	x0, [x19, 32]
	cbz	x0, L75
	ldr	x1, [x0]
	ldr	x1, [x1, 32]
	blr	x1
L75:
	add	x0, x19, 8
	bl	__ZNSt15underflow_errorD2Ev
	mov	x0, x19
	ldr	x19, [sp, 16]
	mov	x1, 64
	ldp	x29, x30, [sp], 32
LCFI33:
LEHB13:
	b	__ZdlPvm
LEHE13:
LFE8038:
	.section __TEXT,__gcc_except_tab
	.p2align	2
GCC_except_table9:
LLSDA8038:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 LLSDACSE8038-LLSDACSB8038
LLSDACSB8038:
	.uleb128 LEHB13-LFB8038
	.uleb128 LEHE13-LEHB13
	.uleb128 0
	.uleb128 0
LLSDACSE8038:
	.text
	.align	2
	.p2align 5,,15
	.globl __ZThn24_N5boost10wrapexceptISt12domain_errorED0Ev
	.weak_definition __ZThn24_N5boost10wrapexceptISt12domain_errorED0Ev
__ZThn24_N5boost10wrapexceptISt12domain_errorED0Ev:
LFB9228:
	stp	x29, x30, [sp, -48]!
LCFI34:
	mov	x29, sp
LCFI35:
	mov	x1, x0
	str	x19, [sp, 16]
LCFI36:
	sub	x19, x0, #24
	adrp	x0, __ZTVN5boost10wrapexceptISt12domain_errorEE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost10wrapexceptISt12domain_errorEE@GOTPAGEOFF]
	add	x2, x0, 16
	add	x0, x0, 64
	str	x2, [x1, -24]
	str	x0, [x19, 8]
	adrp	x0, __ZTVN5boost9exceptionE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost9exceptionE@GOTPAGEOFF]
	add	x0, x0, 16
	str	x0, [x1]
	ldr	x0, [x1, 8]
	cbz	x0, L81
	ldr	x2, [x0]
	str	x1, [x29, 40]
	ldr	x2, [x2, 32]
	blr	x2
	ldr	x1, [x29, 40]
L81:
	sub	x0, x1, #16
	bl	__ZNSt12domain_errorD2Ev
	mov	x0, x19
	ldr	x19, [sp, 16]
	mov	x1, 64
	ldp	x29, x30, [sp], 48
LCFI37:
LEHB14:
	b	__ZdlPvm
LEHE14:
LFE9228:
	.section __TEXT,__gcc_except_tab
	.p2align	2
GCC_except_table10:
LLSDA9228:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 LLSDACSE9228-LLSDACSB9228
LLSDACSB9228:
	.uleb128 LEHB14-LFB9228
	.uleb128 LEHE14-LEHB14
	.uleb128 0
	.uleb128 0
LLSDACSE9228:
	.text
	.align	2
	.p2align 5,,15
	.globl __ZThn8_N5boost10wrapexceptISt12domain_errorED0Ev
	.weak_definition __ZThn8_N5boost10wrapexceptISt12domain_errorED0Ev
__ZThn8_N5boost10wrapexceptISt12domain_errorED0Ev:
LFB9229:
	stp	x29, x30, [sp, -48]!
LCFI38:
	mov	x29, sp
LCFI39:
	mov	x1, x0
	str	x19, [sp, 16]
LCFI40:
	mov	x19, x0
	adrp	x0, __ZTVN5boost10wrapexceptISt12domain_errorEE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost10wrapexceptISt12domain_errorEE@GOTPAGEOFF]
	add	x2, x0, 16
	add	x0, x0, 64
	str	x2, [x1, -8]
	str	x0, [x19], -8
	adrp	x0, __ZTVN5boost9exceptionE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost9exceptionE@GOTPAGEOFF]
	add	x0, x0, 16
	str	x0, [x1, 16]
	ldr	x0, [x1, 24]
	cbz	x0, L87
	ldr	x2, [x0]
	str	x1, [x29, 40]
	ldr	x2, [x2, 32]
	blr	x2
	ldr	x1, [x29, 40]
L87:
	mov	x0, x1
	bl	__ZNSt12domain_errorD2Ev
	mov	x0, x19
	ldr	x19, [sp, 16]
	mov	x1, 64
	ldp	x29, x30, [sp], 48
LCFI41:
LEHB15:
	b	__ZdlPvm
LEHE15:
LFE9229:
	.section __TEXT,__gcc_except_tab
	.p2align	2
GCC_except_table11:
LLSDA9229:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 LLSDACSE9229-LLSDACSB9229
LLSDACSB9229:
	.uleb128 LEHB15-LFB9229
	.uleb128 LEHE15-LEHB15
	.uleb128 0
	.uleb128 0
LLSDACSE9229:
	.text
	.align	2
	.p2align 5,,15
	.globl __ZThn24_N5boost10wrapexceptISt15underflow_errorED0Ev
	.weak_definition __ZThn24_N5boost10wrapexceptISt15underflow_errorED0Ev
__ZThn24_N5boost10wrapexceptISt15underflow_errorED0Ev:
LFB9230:
	stp	x29, x30, [sp, -48]!
LCFI42:
	mov	x29, sp
LCFI43:
	mov	x1, x0
	str	x19, [sp, 16]
LCFI44:
	sub	x19, x0, #24
	adrp	x0, __ZTVN5boost10wrapexceptISt15underflow_errorEE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost10wrapexceptISt15underflow_errorEE@GOTPAGEOFF]
	add	x2, x0, 16
	add	x0, x0, 64
	str	x2, [x1, -24]
	str	x0, [x19, 8]
	adrp	x0, __ZTVN5boost9exceptionE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost9exceptionE@GOTPAGEOFF]
	add	x0, x0, 16
	str	x0, [x1]
	ldr	x0, [x1, 8]
	cbz	x0, L93
	ldr	x2, [x0]
	str	x1, [x29, 40]
	ldr	x2, [x2, 32]
	blr	x2
	ldr	x1, [x29, 40]
L93:
	sub	x0, x1, #16
	bl	__ZNSt15underflow_errorD2Ev
	mov	x0, x19
	ldr	x19, [sp, 16]
	mov	x1, 64
	ldp	x29, x30, [sp], 48
LCFI45:
LEHB16:
	b	__ZdlPvm
LEHE16:
LFE9230:
	.section __TEXT,__gcc_except_tab
	.p2align	2
GCC_except_table12:
LLSDA9230:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 LLSDACSE9230-LLSDACSB9230
LLSDACSB9230:
	.uleb128 LEHB16-LFB9230
	.uleb128 LEHE16-LEHB16
	.uleb128 0
	.uleb128 0
LLSDACSE9230:
	.text
	.align	2
	.p2align 5,,15
	.globl __ZThn8_N5boost10wrapexceptISt15underflow_errorED0Ev
	.weak_definition __ZThn8_N5boost10wrapexceptISt15underflow_errorED0Ev
__ZThn8_N5boost10wrapexceptISt15underflow_errorED0Ev:
LFB9231:
	stp	x29, x30, [sp, -48]!
LCFI46:
	mov	x29, sp
LCFI47:
	mov	x1, x0
	str	x19, [sp, 16]
LCFI48:
	mov	x19, x0
	adrp	x0, __ZTVN5boost10wrapexceptISt15underflow_errorEE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost10wrapexceptISt15underflow_errorEE@GOTPAGEOFF]
	add	x2, x0, 16
	add	x0, x0, 64
	str	x2, [x1, -8]
	str	x0, [x19], -8
	adrp	x0, __ZTVN5boost9exceptionE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost9exceptionE@GOTPAGEOFF]
	add	x0, x0, 16
	str	x0, [x1, 16]
	ldr	x0, [x1, 24]
	cbz	x0, L99
	ldr	x2, [x0]
	str	x1, [x29, 40]
	ldr	x2, [x2, 32]
	blr	x2
	ldr	x1, [x29, 40]
L99:
	mov	x0, x1
	bl	__ZNSt15underflow_errorD2Ev
	mov	x0, x19
	ldr	x19, [sp, 16]
	mov	x1, 64
	ldp	x29, x30, [sp], 48
LCFI49:
LEHB17:
	b	__ZdlPvm
LEHE17:
LFE9231:
	.section __TEXT,__gcc_except_tab
	.p2align	2
GCC_except_table13:
LLSDA9231:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 LLSDACSE9231-LLSDACSB9231
LLSDACSB9231:
	.uleb128 LEHB17-LFB9231
	.uleb128 LEHE17-LEHB17
	.uleb128 0
	.uleb128 0
LLSDACSE9231:
	.text
	.align	2
	.p2align 5,,15
	.globl __ZN5boost6int128rmENS0_7uint128ES1_
	.weak_definition __ZN5boost6int128rmENS0_7uint128ES1_
__ZN5boost6int128rmENS0_7uint128ES1_:
LFB817:
	mov	x4, x0
	mov	x5, x1
	cbnz	x3, L105
	cmp	x1, 0
	ccmp	x2, x0, 0, eq
	bls	L124
	mov	x5, 0
L121:
	mov	x0, x4
	mov	x1, x5
	ret
	.p2align 2,,3
L105:
	cmp	x1, x3
	ccmp	x2, x0, 0, eq
	ccmp	x1, x3, 0, ls
	bcc	L121
	stp	x29, x30, [sp, -16]!
LCFI50:
	mov	x29, sp
LCFI51:
	bl	___umodti3
	ldp	x29, x30, [sp], 16
LCFI52:
	ret
	.p2align 2,,3
L124:
	cbz	x1, L125
	udiv	x9, x1, x2
	clz	x11, x2
	lsl	x4, x2, x11
	lsr	x5, x4, 32
	and	x7, x4, 4294967295
	msub	x9, x9, x2, x1
	cbz	x11, L110
	neg	w1, w11
	lsl	x9, x9, x11
	lsr	x1, x0, x1
	orr	x9, x1, x9
L110:
	udiv	x2, x9, x5
	lsl	x0, x0, x11
	mov	x8, 4294967295
	lsr	x10, x0, 32
	and	x6, x0, 4294967295
	mul	x3, x7, x2
	msub	x0, x2, x5, x9
	.p2align 5,,15
L111:
	cmp	x2, x8
	bhi	L113
	add	x1, x10, x0, lsl 32
	cmp	x3, x1
	bls	L112
L113:
	add	x0, x0, x5
	sub	x2, x2, #1
	sub	x3, x3, x7
	cmp	x0, x8
	bls	L111
L112:
	add	x9, x10, x9, lsl 32
	mov	x8, 4294967295
	msub	x2, x4, x2, x9
	udiv	x1, x2, x5
	msub	x0, x1, x5, x2
	mul	x3, x7, x1
	.p2align 5,,15
L114:
	cmp	x1, x8
	bhi	L116
	add	x9, x6, x0, lsl 32
	cmp	x9, x3
	bcs	L115
L116:
	add	x0, x0, x5
	sub	x1, x1, #1
	sub	x3, x3, x7
	cmp	x0, x8
	bls	L114
L115:
	add	x2, x6, x2, lsl 32
	mov	x5, 0
	msub	x4, x4, x1, x2
	mov	x1, x5
	lsr	x4, x4, x11
	mov	x0, x4
	ret
	.p2align 2,,3
L125:
	udiv	x0, x0, x2
	mov	x1, x5
	msub	x4, x0, x2, x4
	mov	x0, x4
	ret
LFE817:
	.align	2
	.p2align 5,,15
	.globl __ZN5boost16exception_detail12refcount_ptrINS0_20error_info_containerEE7releaseEv
	.weak_definition __ZN5boost16exception_detail12refcount_ptrINS0_20error_info_containerEE7releaseEv
__ZN5boost16exception_detail12refcount_ptrINS0_20error_info_containerEE7releaseEv:
LFB8411:
	mov	x1, x0
	ldr	x0, [x0]
	cbz	x0, L135
	stp	x29, x30, [sp, -32]!
LCFI53:
	mov	x29, sp
LCFI54:
	ldr	x2, [x0]
	str	x1, [x29, 24]
	ldr	x2, [x2, 32]
	blr	x2
	tbz	x0, 0, L126
	ldr	x1, [x29, 24]
	str	xzr, [x1]
L126:
	ldp	x29, x30, [sp], 32
LCFI55:
	ret
	.p2align 2,,3
L135:
	ret
LFE8411:
	.align	2
	.p2align 5,,15
	.globl __ZN5boost16exception_detail20copy_boost_exceptionEPNS_9exceptionEPKS1_
	.weak_definition __ZN5boost16exception_detail20copy_boost_exceptionEPNS_9exceptionEPKS1_
__ZN5boost16exception_detail20copy_boost_exceptionEPNS_9exceptionEPKS1_:
LFB2768:
	stp	x29, x30, [sp, -64]!
LCFI56:
	mov	x29, sp
LCFI57:
	stp	x19, x20, [sp, 16]
LCFI58:
	mov	x20, x0
	stp	x21, x22, [sp, 32]
LCFI59:
	mov	x21, x1
	ldr	x19, [x1, 8]
	cbz	x19, L139
	ldr	x0, [x19]
	add	x22, x29, 56
	mov	x8, x22
	ldr	x1, [x0, 40]
	mov	x0, x19
LEHB18:
	blr	x1
LEHE18:
	ldr	x19, [x29, 56]
	cbz	x19, L139
	ldr	x0, [x19]
	ldr	x1, [x0, 24]
	mov	x0, x19
LEHB19:
	blr	x1
LEHE19:
	ldr	x0, [x29, 56]
	cbz	x0, L139
	ldr	x1, [x0]
	ldr	x1, [x1, 32]
	blr	x1
L139:
	ldr	q30, [x21, 16]
	ldr	d31, [x21, 32]
	ldr	x0, [x20, 8]
	str	q30, [x20, 16]
	str	d31, [x20, 32]
	cbz	x0, L147
	ldr	x1, [x0]
	ldr	x1, [x1, 32]
LEHB20:
	blr	x1
L147:
	str	x19, [x20, 8]
	cbz	x19, L138
	ldr	x0, [x19]
	ldr	x1, [x0, 24]
	mov	x0, x19
	blr	x1
LEHE20:
	ldr	x0, [x19]
	ldr	x1, [x0, 32]
	mov	x0, x19
	blr	x1
L138:
	ldp	x19, x20, [sp, 16]
	ldp	x21, x22, [sp, 32]
	ldp	x29, x30, [sp], 64
LCFI60:
	ret
L151:
LCFI61:
	mov	x20, x0
	mov	x19, 0
	b	L142
L152:
	mov	x20, x0
	add	x22, x29, 56
	b	L142
L150:
	mov	x20, x0
	mov	x0, x22
	bl	__ZN5boost16exception_detail12refcount_ptrINS0_20error_info_containerEE7releaseEv
L142:
	mov	x0, x22
	str	x19, [x29, 56]
	bl	__ZN5boost16exception_detail12refcount_ptrINS0_20error_info_containerEE7releaseEv
	mov	x0, x20
LEHB21:
	bl	__Unwind_Resume
LEHE21:
LFE2768:
	.section __TEXT,__gcc_except_tab
	.p2align	2
GCC_except_table14:
LLSDA2768:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 LLSDACSE2768-LLSDACSB2768
LLSDACSB2768:
	.uleb128 LEHB18-LFB2768
	.uleb128 LEHE18-LEHB18
	.uleb128 L151-LFB2768
	.uleb128 0
	.uleb128 LEHB19-LFB2768
	.uleb128 LEHE19-LEHB19
	.uleb128 L150-LFB2768
	.uleb128 0
	.uleb128 LEHB20-LFB2768
	.uleb128 LEHE20-LEHB20
	.uleb128 L152-LFB2768
	.uleb128 0
	.uleb128 LEHB21-LFB2768
	.uleb128 LEHE21-LEHB21
	.uleb128 0
	.uleb128 0
LLSDACSE2768:
	.text
	.align	2
	.p2align 5,,15
	.globl __ZNK5boost10wrapexceptISt15underflow_errorE5cloneEv
	.weak_definition __ZNK5boost10wrapexceptISt15underflow_errorE5cloneEv
__ZNK5boost10wrapexceptISt15underflow_errorE5cloneEv:
LFB9095:
	stp	x29, x30, [sp, -48]!
LCFI62:
	mov	x29, sp
LCFI63:
	stp	x19, x20, [sp, 16]
LCFI64:
	mov	x20, x0
	mov	x0, 64
	str	x21, [sp, 32]
LCFI65:
LEHB22:
	bl	__Znwm
LEHE22:
	mov	x19, x0
	mov	x21, x0
	adrp	x0, __ZTVN5boost16exception_detail10clone_baseE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost16exception_detail10clone_baseE@GOTPAGEOFF]
	add	x1, x20, 8
	add	x0, x0, 16
	str	x0, [x21], 8
	mov	x0, x21
	bl	__ZNSt13runtime_errorC2ERKS_
	adrp	x0, __ZTVSt15underflow_error@GOTPAGE
	ldr	x0, [x0, __ZTVSt15underflow_error@GOTPAGEOFF]
	adrp	x1, __ZTVN5boost9exceptionE@GOTPAGE
	ldr	x1, [x1, __ZTVN5boost9exceptionE@GOTPAGEOFF]
	add	x0, x0, 16
	str	x0, [x19, 8]
	add	x1, x1, 16
	ldr	x0, [x20, 32]
	stp	x1, x0, [x19, 24]
	cbz	x0, L167
	ldr	x1, [x0]
	ldr	x1, [x1, 24]
LEHB23:
	blr	x1
LEHE23:
L167:
	ldr	q31, [x20, 40]
	adrp	x0, __ZTVN5boost10wrapexceptISt15underflow_errorEE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost10wrapexceptISt15underflow_errorEE@GOTPAGEOFF]
	str	q31, [x19, 40]
	ldr	d31, [x20, 56]
	add	x1, x0, 16
	add	x2, x0, 64
	stp	x1, x2, [x19]
	add	x1, x0, 104
	mov	x0, x19
	str	d31, [x19, 56]
	str	x1, [x0, 24]!
	add	x1, x20, 24
LEHB24:
	bl	__ZN5boost16exception_detail20copy_boost_exceptionEPNS_9exceptionEPKS1_
LEHE24:
	ldr	x21, [sp, 32]
	mov	x0, x19
	ldp	x19, x20, [sp, 16]
	ldp	x29, x30, [sp], 48
LCFI66:
	ret
L171:
LCFI67:
	mov	x20, x0
	mov	x0, x21
	bl	__ZNSt15underflow_errorD2Ev
	mov	x0, x19
	mov	x1, 64
	bl	__ZdlPvm
	mov	x0, x20
LEHB25:
	bl	__Unwind_Resume
L170:
	mov	x20, x0
	ldr	x0, [x19]
	ldr	x1, [x0, 24]
	mov	x0, x19
	blr	x1
	mov	x0, x20
	bl	__Unwind_Resume
LEHE25:
LFE9095:
	.section __TEXT,__gcc_except_tab
	.p2align	2
GCC_except_table15:
LLSDA9095:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 LLSDACSE9095-LLSDACSB9095
LLSDACSB9095:
	.uleb128 LEHB22-LFB9095
	.uleb128 LEHE22-LEHB22
	.uleb128 0
	.uleb128 0
	.uleb128 LEHB23-LFB9095
	.uleb128 LEHE23-LEHB23
	.uleb128 L171-LFB9095
	.uleb128 0
	.uleb128 LEHB24-LFB9095
	.uleb128 LEHE24-LEHB24
	.uleb128 L170-LFB9095
	.uleb128 0
	.uleb128 LEHB25-LFB9095
	.uleb128 LEHE25-LEHB25
	.uleb128 0
	.uleb128 0
LLSDACSE9095:
	.text
	.align	2
	.p2align 5,,15
	.globl __ZNK5boost10wrapexceptISt12domain_errorE5cloneEv
	.weak_definition __ZNK5boost10wrapexceptISt12domain_errorE5cloneEv
__ZNK5boost10wrapexceptISt12domain_errorE5cloneEv:
LFB9105:
	stp	x29, x30, [sp, -48]!
LCFI68:
	mov	x29, sp
LCFI69:
	stp	x19, x20, [sp, 16]
LCFI70:
	mov	x20, x0
	mov	x0, 64
	str	x21, [sp, 32]
LCFI71:
LEHB26:
	bl	__Znwm
LEHE26:
	mov	x19, x0
	mov	x21, x0
	adrp	x0, __ZTVN5boost16exception_detail10clone_baseE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost16exception_detail10clone_baseE@GOTPAGEOFF]
	add	x1, x20, 8
	add	x0, x0, 16
	str	x0, [x21], 8
	mov	x0, x21
	bl	__ZNSt11logic_errorC2ERKS_
	adrp	x0, __ZTVSt12domain_error@GOTPAGE
	ldr	x0, [x0, __ZTVSt12domain_error@GOTPAGEOFF]
	adrp	x1, __ZTVN5boost9exceptionE@GOTPAGE
	ldr	x1, [x1, __ZTVN5boost9exceptionE@GOTPAGEOFF]
	add	x0, x0, 16
	str	x0, [x19, 8]
	add	x1, x1, 16
	ldr	x0, [x20, 32]
	stp	x1, x0, [x19, 24]
	cbz	x0, L177
	ldr	x1, [x0]
	ldr	x1, [x1, 24]
LEHB27:
	blr	x1
LEHE27:
L177:
	ldr	q31, [x20, 40]
	adrp	x0, __ZTVN5boost10wrapexceptISt12domain_errorEE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost10wrapexceptISt12domain_errorEE@GOTPAGEOFF]
	str	q31, [x19, 40]
	ldr	d31, [x20, 56]
	add	x1, x0, 16
	add	x2, x0, 64
	stp	x1, x2, [x19]
	add	x1, x0, 104
	mov	x0, x19
	str	d31, [x19, 56]
	str	x1, [x0, 24]!
	add	x1, x20, 24
LEHB28:
	bl	__ZN5boost16exception_detail20copy_boost_exceptionEPNS_9exceptionEPKS1_
LEHE28:
	ldr	x21, [sp, 32]
	mov	x0, x19
	ldp	x19, x20, [sp, 16]
	ldp	x29, x30, [sp], 48
LCFI72:
	ret
L181:
LCFI73:
	mov	x20, x0
	mov	x0, x21
	bl	__ZNSt12domain_errorD2Ev
	mov	x0, x19
	mov	x1, 64
	bl	__ZdlPvm
	mov	x0, x20
LEHB29:
	bl	__Unwind_Resume
L180:
	mov	x20, x0
	ldr	x0, [x19]
	ldr	x1, [x0, 24]
	mov	x0, x19
	blr	x1
	mov	x0, x20
	bl	__Unwind_Resume
LEHE29:
LFE9105:
	.section __TEXT,__gcc_except_tab
	.p2align	2
GCC_except_table16:
LLSDA9105:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 LLSDACSE9105-LLSDACSB9105
LLSDACSB9105:
	.uleb128 LEHB26-LFB9105
	.uleb128 LEHE26-LEHB26
	.uleb128 0
	.uleb128 0
	.uleb128 LEHB27-LFB9105
	.uleb128 LEHE27-LEHB27
	.uleb128 L181-LFB9105
	.uleb128 0
	.uleb128 LEHB28-LFB9105
	.uleb128 LEHE28-LEHB28
	.uleb128 L180-LFB9105
	.uleb128 0
	.uleb128 LEHB29-LFB9105
	.uleb128 LEHE29-LEHB29
	.uleb128 0
	.uleb128 0
LLSDACSE9105:
	.text
	.section __TEXT,__text_cold,regular,pure_instructions
	.align	2
	.globl __ZN5boost12safe_numbers6detail24throw_exception_outlinedISt12domain_errorEEvPKcRKNS_15source_locationE
	.weak_definition __ZN5boost12safe_numbers6detail24throw_exception_outlinedISt12domain_errorEEvPKcRKNS_15source_locationE
__ZN5boost12safe_numbers6detail24throw_exception_outlinedISt12domain_errorEEvPKcRKNS_15source_locationE:
LFB8944:
	stp	x29, x30, [sp, -48]!
LCFI74:
	mov	x29, sp
LCFI75:
	stp	x19, x20, [sp, 16]
LCFI76:
	mov	x20, x1
	mov	x1, x0
	add	x0, x29, 32
LEHB30:
	bl	__ZNSt12domain_errorC1EPKc
LEHE30:
	mov	x0, 64
	bl	___cxa_allocate_exception
	adrp	x1, __ZTVN5boost16exception_detail10clone_baseE@GOTPAGE
	ldr	x1, [x1, __ZTVN5boost16exception_detail10clone_baseE@GOTPAGEOFF]
	mov	x19, x0
	add	x1, x1, 16
	str	x1, [x0], 8
	add	x1, x29, 32
	bl	__ZNSt11logic_errorC2ERKS_
	adrp	x0, __ZTVN5boost10wrapexceptISt12domain_errorEE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost10wrapexceptISt12domain_errorEE@GOTPAGEOFF]
	add	x1, x0, 16
	add	x2, x0, 64
	add	x0, x0, 104
	stp	x1, x2, [x19]
	stp	x0, xzr, [x19, 24]
	mov	x0, x19
	ldr	q31, [x20]
	ldr	d30, [x20, 16]
	adrp	x2, __ZN5boost10wrapexceptISt12domain_errorED1Ev@GOTPAGE
	ldr	x2, [x2, __ZN5boost10wrapexceptISt12domain_errorED1Ev@GOTPAGEOFF]
	ext	v31.16b, v31.16b, v31.16b, #8
	adrp	x1, __ZTIN5boost10wrapexceptISt12domain_errorEE@GOTPAGE
	ldr	x1, [x1, __ZTIN5boost10wrapexceptISt12domain_errorEE@GOTPAGEOFF]
	str	d30, [x19, 56]
	str	q31, [x19, 40]
LEHB31:
	bl	___cxa_throw
LEHE31:
L186:
	mov	x19, x0
	add	x0, x29, 32
	bl	__ZNSt12domain_errorD1Ev
	mov	x0, x19
LEHB32:
	bl	__Unwind_Resume
LEHE32:
LFE8944:
	.section __TEXT,__gcc_except_tab
	.p2align	2
GCC_except_table17:
LLSDA8944:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 LLSDACSE8944-LLSDACSB8944
LLSDACSB8944:
	.uleb128 LEHB30-LFB8944
	.uleb128 LEHE30-LEHB30
	.uleb128 0
	.uleb128 0
	.uleb128 LEHB31-LFB8944
	.uleb128 LEHE31-LEHB31
	.uleb128 L186-LFB8944
	.uleb128 0
	.uleb128 LEHB32-LFB8944
	.uleb128 LEHE32-LEHB32
	.uleb128 0
	.uleb128 0
LLSDACSE8944:
	.section __TEXT,__text_cold,regular,pure_instructions
	.align	2
	.globl __ZN5boost12safe_numbers6detail24throw_exception_outlinedISt15underflow_errorEEvPKcRKNS_15source_locationE
	.weak_definition __ZN5boost12safe_numbers6detail24throw_exception_outlinedISt15underflow_errorEEvPKcRKNS_15source_locationE
__ZN5boost12safe_numbers6detail24throw_exception_outlinedISt15underflow_errorEEvPKcRKNS_15source_locationE:
LFB8945:
	stp	x29, x30, [sp, -48]!
LCFI77:
	mov	x29, sp
LCFI78:
	stp	x19, x20, [sp, 16]
LCFI79:
	mov	x20, x1
	mov	x1, x0
	add	x0, x29, 32
LEHB33:
	bl	__ZNSt15underflow_errorC1EPKc
LEHE33:
	mov	x0, 64
	bl	___cxa_allocate_exception
	adrp	x1, __ZTVN5boost16exception_detail10clone_baseE@GOTPAGE
	ldr	x1, [x1, __ZTVN5boost16exception_detail10clone_baseE@GOTPAGEOFF]
	mov	x19, x0
	add	x1, x1, 16
	str	x1, [x0], 8
	add	x1, x29, 32
	bl	__ZNSt13runtime_errorC2ERKS_
	adrp	x0, __ZTVN5boost10wrapexceptISt15underflow_errorEE@GOTPAGE
	ldr	x0, [x0, __ZTVN5boost10wrapexceptISt15underflow_errorEE@GOTPAGEOFF]
	add	x1, x0, 16
	add	x2, x0, 64
	add	x0, x0, 104
	stp	x1, x2, [x19]
	stp	x0, xzr, [x19, 24]
	mov	x0, x19
	ldr	q31, [x20]
	ldr	d30, [x20, 16]
	adrp	x2, __ZN5boost10wrapexceptISt15underflow_errorED1Ev@GOTPAGE
	ldr	x2, [x2, __ZN5boost10wrapexceptISt15underflow_errorED1Ev@GOTPAGEOFF]
	ext	v31.16b, v31.16b, v31.16b, #8
	adrp	x1, __ZTIN5boost10wrapexceptISt15underflow_errorEE@GOTPAGE
	ldr	x1, [x1, __ZTIN5boost10wrapexceptISt15underflow_errorEE@GOTPAGEOFF]
	str	d30, [x19, 56]
	str	q31, [x19, 40]
LEHB34:
	bl	___cxa_throw
LEHE34:
L190:
	mov	x19, x0
	add	x0, x29, 32
	bl	__ZNSt15underflow_errorD1Ev
	mov	x0, x19
LEHB35:
	bl	__Unwind_Resume
LEHE35:
LFE8945:
	.section __TEXT,__gcc_except_tab
	.p2align	2
GCC_except_table18:
LLSDA8945:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 LLSDACSE8945-LLSDACSB8945
LLSDACSB8945:
	.uleb128 LEHB33-LFB8945
	.uleb128 LEHE33-LEHB33
	.uleb128 0
	.uleb128 0
	.uleb128 LEHB34-LFB8945
	.uleb128 LEHE34-LEHB34
	.uleb128 L190-LFB8945
	.uleb128 0
	.uleb128 LEHB35-LFB8945
	.uleb128 LEHE35-LEHB35
	.uleb128 0
	.uleb128 0
LLSDACSE8945:
	.section __TEXT,__text_cold,regular,pure_instructions
	.cstring
	.align	3
l.str.0:
	.ascii "include/boost/safe_numbers/detail/unsigned_integer_basis.hpp\0"
	.align	3
l.str.3:
	.ascii "boost::safe_numbers::detail::sub_helper<boost::safe_numbers::overflow_policy::throw_exception, boost::int128::uint128>::apply<boost::safe_numbers::overflow_policy::throw_exception>(boost::safe_numbers::detail::unsigned_integer_basis<boost::int128::uint128>, boost::safe_numbers::detail::unsigned_integer_basis<boost::int128::uint128>)::<lambda()>\0"
	.align	3
l.str.6:
	.ascii "Underflow detected in u128 subtraction\0"
	.text
	.align	2
	.p2align 5,,15
	.globl __Z1fv
__Z1fv:
LFB7700:
	stp	x29, x30, [sp, -48]!
LCFI80:
	mov	x2, 7
	mov	x29, sp
LCFI81:
	mov	x3, 0
	mov	x0, 6
	mov	x1, 0
	bl	__ZN5boost6int128rmENS0_7uint128ES1_
	cmp	x1, 0
	cset	w1, eq
	cmp	w1, 0
	ccmp	x0, 4, 2, ne
	bhi	L193
L194:
	adrp	x0, l.str.0@PAGE
	add	x1, x29, 24
	add	x0, x0, l.str.0@PAGEOFF;
	str	x0, [x29, 24]
	adrp	x0, l.str.3@PAGE
	add	x0, x0, l.str.3@PAGEOFF;
	str	x0, [x29, 32]
	adrp	x0, lC5@PAGE
	ldr	d31, [x0, #lC5@PAGEOFF]
	adrp	x0, l.str.6@PAGE
	add	x0, x0, l.str.6@PAGEOFF;
	str	d31, [x29, 40]
	bl	__ZN5boost12safe_numbers6detail24throw_exception_outlinedISt15underflow_errorEEvPKcRKNS_15source_locationE
	.p2align 2,,3
L193:
	cmp	w1, 0
	ccmp	x0, 5, 0, ne
	beq	L194
	mov	x0, 0
	mov	x1, 0
	ldp	x29, x30, [sp], 48
LCFI82:
	ret
LFE7700:
	.cstring
	.align	3
l.str.7:
	.ascii "returned\0"
	.align	3
l.str.8:
	.ascii "threw %s\12\0"
	.section __TEXT,__text_startup,regular,pure_instructions
	.align	2
	.p2align 5,,15
	.globl _main
_main:
LFB7711:
	sub	sp, sp, #48
LCFI83:
	stp	x29, x30, [sp, 16]
LCFI84:
	add	x29, sp, 16
LCFI85:
LEHB36:
	bl	__Z1fv
	adrp	x0, l.str.7@PAGE
	add	x0, x0, l.str.7@PAGEOFF;
	bl	_puts
LEHE36:
L203:
	ldp	x29, x30, [sp, 16]
	mov	w0, 0
	add	sp, sp, 48
LCFI86:
	ret
L201:
LCFI87:
	cmp	x1, 1
	bne	L205
	bl	___cxa_begin_catch
	ldr	x1, [x0]
	ldr	x1, [x1, 16]
	blr	x1
	str	x0, [sp]
	adrp	x0, l.str.8@PAGE
	add	x0, x0, l.str.8@PAGEOFF;
LEHB37:
	bl	_printf
LEHE37:
	bl	___cxa_end_catch
	b	L203
L202:
	str	x0, [x29, 24]
	bl	___cxa_end_catch
	ldr	x0, [x29, 24]
L205:
LEHB38:
	bl	__Unwind_Resume
LEHE38:
LFE7711:
	.section __TEXT,__gcc_except_tab
	.p2align	2
GCC_except_table19:
	.align	2
LLSDA7711:
	.byte	0xff
	.byte	0x9b
	.uleb128 LLSDATT7711-LLSDATTD7711
LLSDATTD7711:
	.byte	0x1
	.uleb128 LLSDACSE7711-LLSDACSB7711
LLSDACSB7711:
	.uleb128 LEHB36-LFB7711
	.uleb128 LEHE36-LEHB36
	.uleb128 L201-LFB7711
	.uleb128 0x1
	.uleb128 LEHB37-LFB7711
	.uleb128 LEHE37-LEHB37
	.uleb128 L202-LFB7711
	.uleb128 0
	.uleb128 LEHB38-LFB7711
	.uleb128 LEHE38-LEHB38
	.uleb128 0
	.uleb128 0
LLSDACSE7711:
	.byte	0x1
	.byte	0
	.align	2
L_got_pcr0:
	.long	__ZTISt9exception@GOT-L_got_pcr0
LLSDATT7711:
	.section __TEXT,__text_startup,regular,pure_instructions
	.section	__TEXT,__StaticInit,regular,pure_instructions
	.align	2
	.p2align 5,,15
__GLOBAL__sub_I_fp.cpp:
LFB9226:
	adrp	x1, __ZStL8__ioinit@PAGE
	stp	x29, x30, [sp, -32]!
LCFI88:
	mov	x29, sp
LCFI89:
	add	x1, x1, __ZStL8__ioinit@PAGEOFF;
	mov	x0, x1
	str	x1, [x29, 24]
	bl	__ZNSt8ios_base4InitC1Ev
	adrp	x2, ___dso_handle@PAGE
	ldr	x1, [x29, 24]
	add	x2, x2, ___dso_handle@PAGEOFF;
	ldp	x29, x30, [sp], 32
LCFI90:
	adrp	x0, __ZNSt8ios_base4InitD1Ev@GOTPAGE
	ldr	x0, [x0, __ZNSt8ios_base4InitD1Ev@GOTPAGEOFF]
	b	___cxa_atexit
LFE9226:
	.globl __ZTSN5boost9exceptionE
	.weak_definition __ZTSN5boost9exceptionE
	.const
	.align	3
__ZTSN5boost9exceptionE:
	.ascii "N5boost9exceptionE\0"
	.globl __ZTIN5boost9exceptionE
	.weak_definition __ZTIN5boost9exceptionE
	.const_data
	.align	3
__ZTIN5boost9exceptionE:
	.quad	__ZTVN10__cxxabiv117__class_type_infoE+16
	.quad	__ZTSN5boost9exceptionE
	.globl __ZTSN5boost16exception_detail10clone_baseE
	.weak_definition __ZTSN5boost16exception_detail10clone_baseE
	.const
	.align	3
__ZTSN5boost16exception_detail10clone_baseE:
	.ascii "N5boost16exception_detail10clone_baseE\0"
	.globl __ZTIN5boost16exception_detail10clone_baseE
	.weak_definition __ZTIN5boost16exception_detail10clone_baseE
	.const_data
	.align	3
__ZTIN5boost16exception_detail10clone_baseE:
	.quad	__ZTVN10__cxxabiv117__class_type_infoE+16
	.quad	__ZTSN5boost16exception_detail10clone_baseE
	.globl __ZTSN5boost10wrapexceptISt12domain_errorEE
	.weak_definition __ZTSN5boost10wrapexceptISt12domain_errorEE
	.const
	.align	3
__ZTSN5boost10wrapexceptISt12domain_errorEE:
	.ascii "N5boost10wrapexceptISt12domain_errorEE\0"
	.globl __ZTIN5boost10wrapexceptISt12domain_errorEE
	.weak_definition __ZTIN5boost10wrapexceptISt12domain_errorEE
	.const_data
	.align	3
__ZTIN5boost10wrapexceptISt12domain_errorEE:
	.quad	__ZTVN10__cxxabiv121__vmi_class_type_infoE+16
	.quad	__ZTSN5boost10wrapexceptISt12domain_errorEE
	.long	0
	.long	3
	.quad	__ZTIN5boost16exception_detail10clone_baseE
	.quad	2
	.quad	__ZTISt12domain_error
	.quad	2050
	.quad	__ZTIN5boost9exceptionE
	.quad	6146
	.globl __ZTSN5boost10wrapexceptISt15underflow_errorEE
	.weak_definition __ZTSN5boost10wrapexceptISt15underflow_errorEE
	.const
	.align	3
__ZTSN5boost10wrapexceptISt15underflow_errorEE:
	.ascii "N5boost10wrapexceptISt15underflow_errorEE\0"
	.globl __ZTIN5boost10wrapexceptISt15underflow_errorEE
	.weak_definition __ZTIN5boost10wrapexceptISt15underflow_errorEE
	.const_data
	.align	3
__ZTIN5boost10wrapexceptISt15underflow_errorEE:
	.quad	__ZTVN10__cxxabiv121__vmi_class_type_infoE+16
	.quad	__ZTSN5boost10wrapexceptISt15underflow_errorEE
	.long	0
	.long	3
	.quad	__ZTIN5boost16exception_detail10clone_baseE
	.quad	2
	.quad	__ZTISt15underflow_error
	.quad	2050
	.quad	__ZTIN5boost9exceptionE
	.quad	6146
	.globl __ZTVN5boost9exceptionE
	.weak_definition __ZTVN5boost9exceptionE
	.align	3
__ZTVN5boost9exceptionE:
	.quad	0
	.quad	__ZTIN5boost9exceptionE
	.quad	___cxa_pure_virtual
	.quad	___cxa_pure_virtual
	.globl __ZTVN5boost16exception_detail10clone_baseE
	.weak_definition __ZTVN5boost16exception_detail10clone_baseE
	.align	3
__ZTVN5boost16exception_detail10clone_baseE:
	.quad	0
	.quad	__ZTIN5boost16exception_detail10clone_baseE
	.quad	___cxa_pure_virtual
	.quad	___cxa_pure_virtual
	.quad	0
	.quad	0
	.globl __ZTVN5boost10wrapexceptISt12domain_errorEE
	.weak_definition __ZTVN5boost10wrapexceptISt12domain_errorEE
	.align	3
__ZTVN5boost10wrapexceptISt12domain_errorEE:
	.quad	0
	.quad	__ZTIN5boost10wrapexceptISt12domain_errorEE
	.quad	__ZNK5boost10wrapexceptISt12domain_errorE5cloneEv
	.quad	__ZNK5boost10wrapexceptISt12domain_errorE7rethrowEv
	.quad	__ZN5boost10wrapexceptISt12domain_errorED1Ev
	.quad	__ZN5boost10wrapexceptISt12domain_errorED0Ev
	.quad	-8
	.quad	__ZTIN5boost10wrapexceptISt12domain_errorEE
	.quad	__ZThn8_N5boost10wrapexceptISt12domain_errorED1Ev
	.quad	__ZThn8_N5boost10wrapexceptISt12domain_errorED0Ev
	.quad	__ZNKSt11logic_error4whatEv
	.quad	-24
	.quad	__ZTIN5boost10wrapexceptISt12domain_errorEE
	.quad	__ZThn24_N5boost10wrapexceptISt12domain_errorED1Ev
	.quad	__ZThn24_N5boost10wrapexceptISt12domain_errorED0Ev
	.globl __ZTVN5boost10wrapexceptISt15underflow_errorEE
	.weak_definition __ZTVN5boost10wrapexceptISt15underflow_errorEE
	.align	3
__ZTVN5boost10wrapexceptISt15underflow_errorEE:
	.quad	0
	.quad	__ZTIN5boost10wrapexceptISt15underflow_errorEE
	.quad	__ZNK5boost10wrapexceptISt15underflow_errorE5cloneEv
	.quad	__ZNK5boost10wrapexceptISt15underflow_errorE7rethrowEv
	.quad	__ZN5boost10wrapexceptISt15underflow_errorED1Ev
	.quad	__ZN5boost10wrapexceptISt15underflow_errorED0Ev
	.quad	-8
	.quad	__ZTIN5boost10wrapexceptISt15underflow_errorEE
	.quad	__ZThn8_N5boost10wrapexceptISt15underflow_errorED1Ev
	.quad	__ZThn8_N5boost10wrapexceptISt15underflow_errorED0Ev
	.quad	__ZNKSt13runtime_error4whatEv
	.quad	-24
	.quad	__ZTIN5boost10wrapexceptISt15underflow_errorEE
	.quad	__ZThn24_N5boost10wrapexceptISt15underflow_errorED1Ev
	.quad	__ZThn24_N5boost10wrapexceptISt15underflow_errorED0Ev
	.zerofill __DATA,__bss,__ZStL8__ioinit,1,0
	.const
	.align	3
lC5:
	.long	1189
	.long	21
	.weak_reference ___cxa_pure_virtual
	.section __TEXT,__eh_frame,coalesced,no_toc+strip_static_syms+live_support
EH_frame1:
	.set L$set$0,LECIE1-LSCIE1
	.long L$set$0
LSCIE1:
	.long	0
	.byte	0x3
	.ascii "zPLR\0"
	.uleb128 0x1
	.sleb128 -8
	.uleb128 0x1e
	.uleb128 0x7
	.byte	0x9b
L_got_pcr1:
	.long	___gxx_personality_v0@GOT-L_got_pcr1
	.byte	0x10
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
	.quad	LFB9099-.
	.set L$set$2,LFE9099-LFB9099
	.quad L$set$2
	.uleb128 0x8
	.quad	LLSDA9099-.
	.byte	0x4
	.set L$set$3,LCFI0-LFB9099
	.long L$set$3
	.byte	0xe
	.uleb128 0x30
	.byte	0x9d
	.uleb128 0x6
	.byte	0x9e
	.uleb128 0x5
	.byte	0x4
	.set L$set$4,LCFI1-LCFI0
	.long L$set$4
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$5,LCFI2-LCFI1
	.long L$set$5
	.byte	0x95
	.uleb128 0x2
	.byte	0x4
	.set L$set$6,LCFI3-LCFI2
	.long L$set$6
	.byte	0x93
	.uleb128 0x4
	.byte	0x94
	.uleb128 0x3
	.align	3
LEFDE1:
LSFDE3:
	.set L$set$7,LEFDE3-LASFDE3
	.long L$set$7
LASFDE3:
	.long	LASFDE3-EH_frame1
	.quad	LFB9109-.
	.set L$set$8,LFE9109-LFB9109
	.quad L$set$8
	.uleb128 0x8
	.quad	LLSDA9109-.
	.byte	0x4
	.set L$set$9,LCFI4-LFB9109
	.long L$set$9
	.byte	0xe
	.uleb128 0x30
	.byte	0x9d
	.uleb128 0x6
	.byte	0x9e
	.uleb128 0x5
	.byte	0x4
	.set L$set$10,LCFI5-LCFI4
	.long L$set$10
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$11,LCFI6-LCFI5
	.long L$set$11
	.byte	0x95
	.uleb128 0x2
	.byte	0x4
	.set L$set$12,LCFI7-LCFI6
	.long L$set$12
	.byte	0x93
	.uleb128 0x4
	.byte	0x94
	.uleb128 0x3
	.align	3
LEFDE3:
LSFDE5:
	.set L$set$13,LEFDE5-LASFDE5
	.long L$set$13
LASFDE5:
	.long	LASFDE5-EH_frame1
	.quad	LFB8027-.
	.set L$set$14,LFE8027-LFB8027
	.quad L$set$14
	.uleb128 0x8
	.quad	LLSDA8027-.
	.byte	0x4
	.set L$set$15,LCFI8-LFB8027
	.long L$set$15
	.byte	0xe
	.uleb128 0x20
	.byte	0x9d
	.uleb128 0x4
	.byte	0x9e
	.uleb128 0x3
	.byte	0x4
	.set L$set$16,LCFI9-LCFI8
	.long L$set$16
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$17,LCFI10-LCFI9
	.long L$set$17
	.byte	0xde
	.byte	0xdd
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.align	3
LEFDE5:
LSFDE7:
	.set L$set$18,LEFDE7-LASFDE7
	.long L$set$18
LASFDE7:
	.long	LASFDE7-EH_frame1
	.quad	LFB8037-.
	.set L$set$19,LFE8037-LFB8037
	.quad L$set$19
	.uleb128 0x8
	.quad	LLSDA8037-.
	.byte	0x4
	.set L$set$20,LCFI11-LFB8037
	.long L$set$20
	.byte	0xe
	.uleb128 0x20
	.byte	0x9d
	.uleb128 0x4
	.byte	0x9e
	.uleb128 0x3
	.byte	0x4
	.set L$set$21,LCFI12-LCFI11
	.long L$set$21
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$22,LCFI13-LCFI12
	.long L$set$22
	.byte	0xde
	.byte	0xdd
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.align	3
LEFDE7:
LSFDE9:
	.set L$set$23,LEFDE9-LASFDE9
	.long L$set$23
LASFDE9:
	.long	LASFDE9-EH_frame1
	.quad	LFB9232-.
	.set L$set$24,LFE9232-LFB9232
	.quad L$set$24
	.uleb128 0x8
	.quad	LLSDA9232-.
	.byte	0x4
	.set L$set$25,LCFI14-LFB9232
	.long L$set$25
	.byte	0xe
	.uleb128 0x20
	.byte	0x9d
	.uleb128 0x4
	.byte	0x9e
	.uleb128 0x3
	.byte	0x4
	.set L$set$26,LCFI15-LCFI14
	.long L$set$26
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$27,LCFI16-LCFI15
	.long L$set$27
	.byte	0xde
	.byte	0xdd
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.align	3
LEFDE9:
LSFDE11:
	.set L$set$28,LEFDE11-LASFDE11
	.long L$set$28
LASFDE11:
	.long	LASFDE11-EH_frame1
	.quad	LFB9233-.
	.set L$set$29,LFE9233-LFB9233
	.quad L$set$29
	.uleb128 0x8
	.quad	LLSDA9233-.
	.byte	0x4
	.set L$set$30,LCFI17-LFB9233
	.long L$set$30
	.byte	0xe
	.uleb128 0x20
	.byte	0x9d
	.uleb128 0x4
	.byte	0x9e
	.uleb128 0x3
	.byte	0x4
	.set L$set$31,LCFI18-LCFI17
	.long L$set$31
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$32,LCFI19-LCFI18
	.long L$set$32
	.byte	0xde
	.byte	0xdd
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.align	3
LEFDE11:
LSFDE13:
	.set L$set$33,LEFDE13-LASFDE13
	.long L$set$33
LASFDE13:
	.long	LASFDE13-EH_frame1
	.quad	LFB9234-.
	.set L$set$34,LFE9234-LFB9234
	.quad L$set$34
	.uleb128 0x8
	.quad	LLSDA9234-.
	.byte	0x4
	.set L$set$35,LCFI20-LFB9234
	.long L$set$35
	.byte	0xe
	.uleb128 0x20
	.byte	0x9d
	.uleb128 0x4
	.byte	0x9e
	.uleb128 0x3
	.byte	0x4
	.set L$set$36,LCFI21-LCFI20
	.long L$set$36
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$37,LCFI22-LCFI21
	.long L$set$37
	.byte	0xde
	.byte	0xdd
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.align	3
LEFDE13:
LSFDE15:
	.set L$set$38,LEFDE15-LASFDE15
	.long L$set$38
LASFDE15:
	.long	LASFDE15-EH_frame1
	.quad	LFB9235-.
	.set L$set$39,LFE9235-LFB9235
	.quad L$set$39
	.uleb128 0x8
	.quad	LLSDA9235-.
	.byte	0x4
	.set L$set$40,LCFI23-LFB9235
	.long L$set$40
	.byte	0xe
	.uleb128 0x20
	.byte	0x9d
	.uleb128 0x4
	.byte	0x9e
	.uleb128 0x3
	.byte	0x4
	.set L$set$41,LCFI24-LCFI23
	.long L$set$41
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$42,LCFI25-LCFI24
	.long L$set$42
	.byte	0xde
	.byte	0xdd
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.align	3
LEFDE15:
LSFDE17:
	.set L$set$43,LEFDE17-LASFDE17
	.long L$set$43
LASFDE17:
	.long	LASFDE17-EH_frame1
	.quad	LFB8028-.
	.set L$set$44,LFE8028-LFB8028
	.quad L$set$44
	.uleb128 0x8
	.quad	LLSDA8028-.
	.byte	0x4
	.set L$set$45,LCFI26-LFB8028
	.long L$set$45
	.byte	0xe
	.uleb128 0x20
	.byte	0x9d
	.uleb128 0x4
	.byte	0x9e
	.uleb128 0x3
	.byte	0x4
	.set L$set$46,LCFI27-LCFI26
	.long L$set$46
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$47,LCFI28-LCFI27
	.long L$set$47
	.byte	0x93
	.uleb128 0x2
	.byte	0x4
	.set L$set$48,LCFI29-LCFI28
	.long L$set$48
	.byte	0xde
	.byte	0xdd
	.byte	0xd3
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.align	3
LEFDE17:
LSFDE19:
	.set L$set$49,LEFDE19-LASFDE19
	.long L$set$49
LASFDE19:
	.long	LASFDE19-EH_frame1
	.quad	LFB8038-.
	.set L$set$50,LFE8038-LFB8038
	.quad L$set$50
	.uleb128 0x8
	.quad	LLSDA8038-.
	.byte	0x4
	.set L$set$51,LCFI30-LFB8038
	.long L$set$51
	.byte	0xe
	.uleb128 0x20
	.byte	0x9d
	.uleb128 0x4
	.byte	0x9e
	.uleb128 0x3
	.byte	0x4
	.set L$set$52,LCFI31-LCFI30
	.long L$set$52
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$53,LCFI32-LCFI31
	.long L$set$53
	.byte	0x93
	.uleb128 0x2
	.byte	0x4
	.set L$set$54,LCFI33-LCFI32
	.long L$set$54
	.byte	0xde
	.byte	0xdd
	.byte	0xd3
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.align	3
LEFDE19:
LSFDE21:
	.set L$set$55,LEFDE21-LASFDE21
	.long L$set$55
LASFDE21:
	.long	LASFDE21-EH_frame1
	.quad	LFB9228-.
	.set L$set$56,LFE9228-LFB9228
	.quad L$set$56
	.uleb128 0x8
	.quad	LLSDA9228-.
	.byte	0x4
	.set L$set$57,LCFI34-LFB9228
	.long L$set$57
	.byte	0xe
	.uleb128 0x30
	.byte	0x9d
	.uleb128 0x6
	.byte	0x9e
	.uleb128 0x5
	.byte	0x4
	.set L$set$58,LCFI35-LCFI34
	.long L$set$58
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$59,LCFI36-LCFI35
	.long L$set$59
	.byte	0x93
	.uleb128 0x4
	.byte	0x4
	.set L$set$60,LCFI37-LCFI36
	.long L$set$60
	.byte	0xde
	.byte	0xdd
	.byte	0xd3
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.align	3
LEFDE21:
LSFDE23:
	.set L$set$61,LEFDE23-LASFDE23
	.long L$set$61
LASFDE23:
	.long	LASFDE23-EH_frame1
	.quad	LFB9229-.
	.set L$set$62,LFE9229-LFB9229
	.quad L$set$62
	.uleb128 0x8
	.quad	LLSDA9229-.
	.byte	0x4
	.set L$set$63,LCFI38-LFB9229
	.long L$set$63
	.byte	0xe
	.uleb128 0x30
	.byte	0x9d
	.uleb128 0x6
	.byte	0x9e
	.uleb128 0x5
	.byte	0x4
	.set L$set$64,LCFI39-LCFI38
	.long L$set$64
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$65,LCFI40-LCFI39
	.long L$set$65
	.byte	0x93
	.uleb128 0x4
	.byte	0x4
	.set L$set$66,LCFI41-LCFI40
	.long L$set$66
	.byte	0xde
	.byte	0xdd
	.byte	0xd3
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.align	3
LEFDE23:
LSFDE25:
	.set L$set$67,LEFDE25-LASFDE25
	.long L$set$67
LASFDE25:
	.long	LASFDE25-EH_frame1
	.quad	LFB9230-.
	.set L$set$68,LFE9230-LFB9230
	.quad L$set$68
	.uleb128 0x8
	.quad	LLSDA9230-.
	.byte	0x4
	.set L$set$69,LCFI42-LFB9230
	.long L$set$69
	.byte	0xe
	.uleb128 0x30
	.byte	0x9d
	.uleb128 0x6
	.byte	0x9e
	.uleb128 0x5
	.byte	0x4
	.set L$set$70,LCFI43-LCFI42
	.long L$set$70
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$71,LCFI44-LCFI43
	.long L$set$71
	.byte	0x93
	.uleb128 0x4
	.byte	0x4
	.set L$set$72,LCFI45-LCFI44
	.long L$set$72
	.byte	0xde
	.byte	0xdd
	.byte	0xd3
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.align	3
LEFDE25:
LSFDE27:
	.set L$set$73,LEFDE27-LASFDE27
	.long L$set$73
LASFDE27:
	.long	LASFDE27-EH_frame1
	.quad	LFB9231-.
	.set L$set$74,LFE9231-LFB9231
	.quad L$set$74
	.uleb128 0x8
	.quad	LLSDA9231-.
	.byte	0x4
	.set L$set$75,LCFI46-LFB9231
	.long L$set$75
	.byte	0xe
	.uleb128 0x30
	.byte	0x9d
	.uleb128 0x6
	.byte	0x9e
	.uleb128 0x5
	.byte	0x4
	.set L$set$76,LCFI47-LCFI46
	.long L$set$76
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$77,LCFI48-LCFI47
	.long L$set$77
	.byte	0x93
	.uleb128 0x4
	.byte	0x4
	.set L$set$78,LCFI49-LCFI48
	.long L$set$78
	.byte	0xde
	.byte	0xdd
	.byte	0xd3
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.align	3
LEFDE27:
LSFDE29:
	.set L$set$79,LEFDE29-LASFDE29
	.long L$set$79
LASFDE29:
	.long	LASFDE29-EH_frame1
	.quad	LFB817-.
	.set L$set$80,LFE817-LFB817
	.quad L$set$80
	.uleb128 0x8
	.quad	0
	.byte	0x4
	.set L$set$81,LCFI50-LFB817
	.long L$set$81
	.byte	0xe
	.uleb128 0x10
	.byte	0x9d
	.uleb128 0x2
	.byte	0x9e
	.uleb128 0x1
	.byte	0x4
	.set L$set$82,LCFI51-LCFI50
	.long L$set$82
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$83,LCFI52-LCFI51
	.long L$set$83
	.byte	0xde
	.byte	0xdd
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.align	3
LEFDE29:
LSFDE31:
	.set L$set$84,LEFDE31-LASFDE31
	.long L$set$84
LASFDE31:
	.long	LASFDE31-EH_frame1
	.quad	LFB8411-.
	.set L$set$85,LFE8411-LFB8411
	.quad L$set$85
	.uleb128 0x8
	.quad	0
	.byte	0x4
	.set L$set$86,LCFI53-LFB8411
	.long L$set$86
	.byte	0xe
	.uleb128 0x20
	.byte	0x9d
	.uleb128 0x4
	.byte	0x9e
	.uleb128 0x3
	.byte	0x4
	.set L$set$87,LCFI54-LCFI53
	.long L$set$87
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$88,LCFI55-LCFI54
	.long L$set$88
	.byte	0xde
	.byte	0xdd
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.align	3
LEFDE31:
LSFDE33:
	.set L$set$89,LEFDE33-LASFDE33
	.long L$set$89
LASFDE33:
	.long	LASFDE33-EH_frame1
	.quad	LFB2768-.
	.set L$set$90,LFE2768-LFB2768
	.quad L$set$90
	.uleb128 0x8
	.quad	LLSDA2768-.
	.byte	0x4
	.set L$set$91,LCFI56-LFB2768
	.long L$set$91
	.byte	0xe
	.uleb128 0x40
	.byte	0x9d
	.uleb128 0x8
	.byte	0x9e
	.uleb128 0x7
	.byte	0x4
	.set L$set$92,LCFI57-LCFI56
	.long L$set$92
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$93,LCFI58-LCFI57
	.long L$set$93
	.byte	0x93
	.uleb128 0x6
	.byte	0x94
	.uleb128 0x5
	.byte	0x4
	.set L$set$94,LCFI59-LCFI58
	.long L$set$94
	.byte	0x95
	.uleb128 0x4
	.byte	0x96
	.uleb128 0x3
	.byte	0x4
	.set L$set$95,LCFI60-LCFI59
	.long L$set$95
	.byte	0xa
	.byte	0xde
	.byte	0xdd
	.byte	0xd5
	.byte	0xd6
	.byte	0xd3
	.byte	0xd4
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.byte	0x4
	.set L$set$96,LCFI61-LCFI60
	.long L$set$96
	.byte	0xb
	.align	3
LEFDE33:
LSFDE35:
	.set L$set$97,LEFDE35-LASFDE35
	.long L$set$97
LASFDE35:
	.long	LASFDE35-EH_frame1
	.quad	LFB9095-.
	.set L$set$98,LFE9095-LFB9095
	.quad L$set$98
	.uleb128 0x8
	.quad	LLSDA9095-.
	.byte	0x4
	.set L$set$99,LCFI62-LFB9095
	.long L$set$99
	.byte	0xe
	.uleb128 0x30
	.byte	0x9d
	.uleb128 0x6
	.byte	0x9e
	.uleb128 0x5
	.byte	0x4
	.set L$set$100,LCFI63-LCFI62
	.long L$set$100
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$101,LCFI64-LCFI63
	.long L$set$101
	.byte	0x93
	.uleb128 0x4
	.byte	0x94
	.uleb128 0x3
	.byte	0x4
	.set L$set$102,LCFI65-LCFI64
	.long L$set$102
	.byte	0x95
	.uleb128 0x2
	.byte	0x4
	.set L$set$103,LCFI66-LCFI65
	.long L$set$103
	.byte	0xa
	.byte	0xde
	.byte	0xdd
	.byte	0xd5
	.byte	0xd3
	.byte	0xd4
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.byte	0x4
	.set L$set$104,LCFI67-LCFI66
	.long L$set$104
	.byte	0xb
	.align	3
LEFDE35:
LSFDE37:
	.set L$set$105,LEFDE37-LASFDE37
	.long L$set$105
LASFDE37:
	.long	LASFDE37-EH_frame1
	.quad	LFB9105-.
	.set L$set$106,LFE9105-LFB9105
	.quad L$set$106
	.uleb128 0x8
	.quad	LLSDA9105-.
	.byte	0x4
	.set L$set$107,LCFI68-LFB9105
	.long L$set$107
	.byte	0xe
	.uleb128 0x30
	.byte	0x9d
	.uleb128 0x6
	.byte	0x9e
	.uleb128 0x5
	.byte	0x4
	.set L$set$108,LCFI69-LCFI68
	.long L$set$108
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$109,LCFI70-LCFI69
	.long L$set$109
	.byte	0x93
	.uleb128 0x4
	.byte	0x94
	.uleb128 0x3
	.byte	0x4
	.set L$set$110,LCFI71-LCFI70
	.long L$set$110
	.byte	0x95
	.uleb128 0x2
	.byte	0x4
	.set L$set$111,LCFI72-LCFI71
	.long L$set$111
	.byte	0xa
	.byte	0xde
	.byte	0xdd
	.byte	0xd5
	.byte	0xd3
	.byte	0xd4
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.byte	0x4
	.set L$set$112,LCFI73-LCFI72
	.long L$set$112
	.byte	0xb
	.align	3
LEFDE37:
LSFDE39:
	.set L$set$113,LEFDE39-LASFDE39
	.long L$set$113
LASFDE39:
	.long	LASFDE39-EH_frame1
	.quad	LFB8944-.
	.set L$set$114,LFE8944-LFB8944
	.quad L$set$114
	.uleb128 0x8
	.quad	LLSDA8944-.
	.byte	0x4
	.set L$set$115,LCFI74-LFB8944
	.long L$set$115
	.byte	0xe
	.uleb128 0x30
	.byte	0x9d
	.uleb128 0x6
	.byte	0x9e
	.uleb128 0x5
	.byte	0x4
	.set L$set$116,LCFI75-LCFI74
	.long L$set$116
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$117,LCFI76-LCFI75
	.long L$set$117
	.byte	0x93
	.uleb128 0x4
	.byte	0x94
	.uleb128 0x3
	.align	3
LEFDE39:
LSFDE41:
	.set L$set$118,LEFDE41-LASFDE41
	.long L$set$118
LASFDE41:
	.long	LASFDE41-EH_frame1
	.quad	LFB8945-.
	.set L$set$119,LFE8945-LFB8945
	.quad L$set$119
	.uleb128 0x8
	.quad	LLSDA8945-.
	.byte	0x4
	.set L$set$120,LCFI77-LFB8945
	.long L$set$120
	.byte	0xe
	.uleb128 0x30
	.byte	0x9d
	.uleb128 0x6
	.byte	0x9e
	.uleb128 0x5
	.byte	0x4
	.set L$set$121,LCFI78-LCFI77
	.long L$set$121
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$122,LCFI79-LCFI78
	.long L$set$122
	.byte	0x93
	.uleb128 0x4
	.byte	0x94
	.uleb128 0x3
	.align	3
LEFDE41:
LSFDE43:
	.set L$set$123,LEFDE43-LASFDE43
	.long L$set$123
LASFDE43:
	.long	LASFDE43-EH_frame1
	.quad	LFB7700-.
	.set L$set$124,LFE7700-LFB7700
	.quad L$set$124
	.uleb128 0x8
	.quad	0
	.byte	0x4
	.set L$set$125,LCFI80-LFB7700
	.long L$set$125
	.byte	0xe
	.uleb128 0x30
	.byte	0x9d
	.uleb128 0x6
	.byte	0x9e
	.uleb128 0x5
	.byte	0x4
	.set L$set$126,LCFI81-LCFI80
	.long L$set$126
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$127,LCFI82-LCFI81
	.long L$set$127
	.byte	0xde
	.byte	0xdd
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.align	3
LEFDE43:
LSFDE45:
	.set L$set$128,LEFDE45-LASFDE45
	.long L$set$128
LASFDE45:
	.long	LASFDE45-EH_frame1
	.quad	LFB7711-.
	.set L$set$129,LFE7711-LFB7711
	.quad L$set$129
	.uleb128 0x8
	.quad	LLSDA7711-.
	.byte	0x4
	.set L$set$130,LCFI83-LFB7711
	.long L$set$130
	.byte	0xe
	.uleb128 0x30
	.byte	0x4
	.set L$set$131,LCFI84-LCFI83
	.long L$set$131
	.byte	0x9d
	.uleb128 0x4
	.byte	0x9e
	.uleb128 0x3
	.byte	0x4
	.set L$set$132,LCFI85-LCFI84
	.long L$set$132
	.byte	0xc
	.uleb128 0x1d
	.uleb128 0x20
	.byte	0x4
	.set L$set$133,LCFI86-LCFI85
	.long L$set$133
	.byte	0xa
	.byte	0xdd
	.byte	0xde
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.byte	0x4
	.set L$set$134,LCFI87-LCFI86
	.long L$set$134
	.byte	0xb
	.align	3
LEFDE45:
LSFDE47:
	.set L$set$135,LEFDE47-LASFDE47
	.long L$set$135
LASFDE47:
	.long	LASFDE47-EH_frame1
	.quad	LFB9226-.
	.set L$set$136,LFE9226-LFB9226
	.quad L$set$136
	.uleb128 0x8
	.quad	0
	.byte	0x4
	.set L$set$137,LCFI88-LFB9226
	.long L$set$137
	.byte	0xe
	.uleb128 0x20
	.byte	0x9d
	.uleb128 0x4
	.byte	0x9e
	.uleb128 0x3
	.byte	0x4
	.set L$set$138,LCFI89-LCFI88
	.long L$set$138
	.byte	0xd
	.uleb128 0x1d
	.byte	0x4
	.set L$set$139,LCFI90-LCFI89
	.long L$set$139
	.byte	0xde
	.byte	0xdd
	.byte	0xc
	.uleb128 0x1f
	.uleb128 0
	.align	3
LEFDE47:
	.private_extern ___dso_handle
	.ident	"GCC: (Homebrew GCC 16.2.0) 16.2.0"
	.mod_init_func
_Mod.init:
	.align	3
	.quad	__GLOBAL__sub_I_fp.cpp
	.subsections_via_symbols
