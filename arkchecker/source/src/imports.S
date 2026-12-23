	.set noreorder

#include "pspimport.s"

/* 0x4009 = weak import. If the running firmware has no such library or function
   the module still loads, and the stub starts with "syscall 0x15". */

	IMPORT_START	"SystemCtrlForUser",0x40090000
	IMPORT_FUNC	"SystemCtrlForUser",0x1090A2E1,sctrlHENGetVersion
	IMPORT_FUNC	"SystemCtrlForUser",0x5328B431,sctrlHENGetMinorVersion
	IMPORT_FUNC	"SystemCtrlForUser",0xB47C9D77,sctrlSEGetVersion
	IMPORT_FUNC	"SystemCtrlForUser",0xB00B1E55,ark4GetConfig

	IMPORT_START	"ArkCtrl",0x40090000
	IMPORT_FUNC	"ArkCtrl",0xB00B1E55,ark5GetConfig

	IMPORT_START	"KUBridge",0x40090000
	IMPORT_FUNC	"KUBridge",0x24331850,kuKernelGetModel

	IMPORT_START	"libinfinityUser",0x40090000
	IMPORT_FUNC	"libinfinityUser",0x0527FEC1,infGetVersion
	IMPORT_FUNC	"libinfinityUser",0x3AE45BE1,infGetRedirectionStatus

/* Bounds of the export and import tables, normally supplied by crt0. */
	.section .lib.ent.top, "a", @progbits
	.globl	__lib_ent_top
	.word	0
__lib_ent_top:
	.section .lib.ent.btm, "a", @progbits
	.globl	__lib_ent_bottom
__lib_ent_bottom:
	.word	0
	.section .lib.stub.top, "a", @progbits
	.globl	__lib_stub_top
	.word	0
__lib_stub_top:
	.section .lib.stub.btm, "a", @progbits
	.globl	__lib_stub_bottom
__lib_stub_bottom:
	.word	0
