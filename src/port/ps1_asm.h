/* What C cannot express, in assembler:
 * - access to the status register of COP0 ($12), to mask the interrupts;
 * - KEEP(x), a barrier without instruction, for the hot loops (char_render.c);
 * - FlushCache of the BIOS and the entry of the overlay thunks (ovl.c);
 * - the entry point of the program.
 *
 * And the file calls of the port, which go to the disc reader (cdrom.c). */
#ifndef PORT_PS1_ASM_H
#define PORT_PS1_ASM_H

#include "port.h"

/* No instruction: gcc forgets what it knows of x, which keeps a constant or an address in its register. */
#define KEEP(x) __asm__("" : "+r"(x))

/* Files, with the usual calls: an offset counts from the start of the file; the numbers returned by pc_open are
 * those of the name table of the disc reader (cdrom.c), -1 = no such file. */
s32 cd_open(const char *name);
void cd_seek(s32 fd, u32 offset);
void cd_read(s32 fd, u32 len, void *buf);

static inline s32 pc_open(const char *name, s32 mode)
{
    return cd_open(name);
}

static inline void pc_lseek(s32 fd, u32 offset, s32 whence)
{
    cd_seek(fd, offset);
}

static inline void pc_read(s32 fd, u32 len, void *buf)
{
    cd_read(fd, len, buf);
}

/* COP0 status register SR (bit 0 IEc: 0 inside an interrupt) */
static inline u32 cop0_sr(void)
{
    u32 sr;
    __asm__ volatile("mfc0 %0, $12\n\tnop" : "=r"(sr));
    return sr;
}

/* Disable interrupts (SR.IEc = 0) and return previous SR for irq_restore */
static inline u32 irq_off(void)
{
    u32 sr = cop0_sr();
    __asm__ volatile("mtc0 %0, $12\n\tnop\n\tnop" : : "r"(sr & ~1u) : "memory");
    return sr;
}

/* Restore previous SR register */
static inline void irq_restore(u32 sr)
{
    __asm__ volatile("mtc0 %0, $12\n\tnop\n\tnop" : : "r"(sr) : "memory");
}

/* BIOS A(44h) FlushCache: invalidates the instruction cache once an overlay is in ovl_slot. Interrupts off: it jumps
 * through $k0, which the exception handler overwrites, and would then loop for ever (psx-spx, FlushCache). */
static inline void flush_cache(void)
{
    u32 sr = irq_off();

    __asm__ volatile("li $9, 0x44\n\tli $10, 0xA0\n\tjalr $10\n\tnop"
                     : : : "$2", "$3", "$4", "$5", "$6", "$7", "$8", "$9", "$10", "$11", "$12", "$13", "$14", "$15",
                       "$24", "$25", "$31", "memory");
    irq_restore(sr);
}

#ifdef OVL_ENTER_DEFINE
/* Common entry of the overlay thunks (`j ovl_enter`, $t8 = entry index), defined by ovl.c only. */
__asm__(
    "\t.text\n"
    "\t.set noreorder\n"
    "\t.set noat\n"
    "\t.globl ovl_enter\n"
    "\t.ent ovl_enter\n"
    "ovl_enter:\n"                  /* $t8 = entry index */
    "\tlui $25, %hi(ovl_ent)\n"
    "\tsll $24, $24, 3\n"
    "\taddiu $25, $25, %lo(ovl_ent)\n"
    "\taddu $25, $25, $24\n"
    "\tlw $24, 0($25)\n"            /* target overlay id */
    "\tlw $25, 4($25)\n"            /* function body address in ovl_slot */
    "\tlui $1, %hi(ovl_cur)\n"
    "\tlw $1, %lo(ovl_cur)($1)\n"
    "\tnop\n"
    "\tbeq $1, $24, 1f\n"
    "\tnop\n"
    "\taddiu $29, $29, -32\n"       /* overlay not resident: save args, load overlay, restore */
    "\tsw $4, 0($29)\n"
    "\tsw $5, 4($29)\n"
    "\tsw $6, 8($29)\n"
    "\tsw $7, 12($29)\n"
    "\tsw $31, 16($29)\n"
    "\tsw $25, 20($29)\n"
    "\tmove $4, $24\n"
    "\tmove $5, $31\n"
    "\tjal ovl_load\n"
    "\taddiu $6, $29, 32\n"
    "\tlw $4, 0($29)\n"
    "\tlw $5, 4($29)\n"
    "\tlw $6, 8($29)\n"
    "\tlw $7, 12($29)\n"
    "\tlw $31, 16($29)\n"
    "\tlw $25, 20($29)\n"
    "\taddiu $29, $29, 32\n"
    "1:\tjr $25\n"
    "\tnop\n"
    "\t.end ovl_enter\n"
    "\t.set at\n"
    "\t.set reorder\n");
#endif

#ifdef PORT_ENTRY_DEFINE
/* Entry point for the 2 MiB of the PS1, in place of the one of the System 12 (4 MiB): zeroes [D_802434A0, bss_END),
 * sets $sp = $fp = 0x80200000 and $gp = _gp, then calls main. */
__asm__(
    "\t.text\n"
    "\t.set noreorder\n"
    "\t.set noat\n"
    "\t.globl __SN_ENTRY_POINT\n"
    "\t.ent __SN_ENTRY_POINT\n"
    "__SN_ENTRY_POINT:\n"
    "\tlui $2, %hi(D_802434A0)\n"
    "\taddiu $2, $2, %lo(D_802434A0)\n"
    "\tlui $3, %hi(bss_END)\n"
    "\taddiu $3, $3, %lo(bss_END)\n"
    "1:\tsw $0, 0($2)\n"
    "\taddiu $2, $2, 4\n"
    "\tsltu $1, $2, $3\n"
    "\tbnez $1, 1b\n"
    "\tnop\n"
    "\tlui $29, 0x8020\n"
    "\tlui $28, %hi(_gp)\n"
    "\taddiu $28, $28, %lo(_gp)\n"
    "\taddu $30, $29, $0\n"
    "\tlui $1, %hi(D_80243CB0)\n"
    "\tsw $31, %lo(D_80243CB0)($1)\n"
    "\tjal main\n"
    "\tnop\n"
    "\tbreak 0, 1\n"
    "\t.end __SN_ENTRY_POINT\n"
    "\t.set at\n"
    "\t.set reorder\n");
#endif

#endif
