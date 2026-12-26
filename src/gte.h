/* GTE (coprocessor 2) of the PlayStation.

   Each macro emits one instruction: register transfers with operands (the compiler chooses the registers around them),
   commands as their word. Nothing is added: the load delay of mfc2/cfc2 and the cycles of a command are left to the
   program, which writes the nops where they are needed (gte_nop()).

       gte_ldv0(v);                       lwc2 $0, 0(v) ; lwc2 $1, 4(v)
       gte_nop(); gte_nop(); gte_rtps();  nop ; nop ; rtps
       gte_stsxy(sxy);                    swc2 $14, 0(sxy)
       gte_mfc2(z, GTE_SZ3);              mfc2 z, $19

   Registers: data GTE_VXY0 ... GTE_LZCR (mtc2/mfc2/lwc2/swc2), control GTE_R11R12 ... GTE_FLAG
   (ctc2/cfc2), as numbers. Commands: gte_cmd(word) for any, or by name (gte_rtps(), gte_mvmva(sf, mx,
   v, cv, lm)...). */
#ifndef GTE_H_INCLUDED
#define GTE_H_INCLUDED

/* data registers */
#define GTE_VXY0 0
#define GTE_VZ0 1
#define GTE_VXY1 2
#define GTE_VZ1 3
#define GTE_VXY2 4
#define GTE_VZ2 5
#define GTE_RGBC 6
#define GTE_OTZ 7
#define GTE_IR0 8
#define GTE_IR1 9
#define GTE_IR2 10
#define GTE_IR3 11
#define GTE_SXY0 12
#define GTE_SXY1 13
#define GTE_SXY2 14
#define GTE_SXYP 15
#define GTE_SZ0 16
#define GTE_SZ1 17
#define GTE_SZ2 18
#define GTE_SZ3 19
#define GTE_RGB0 20
#define GTE_RGB1 21
#define GTE_RGB2 22
#define GTE_RES1 23
#define GTE_MAC0 24
#define GTE_MAC1 25
#define GTE_MAC2 26
#define GTE_MAC3 27
#define GTE_IRGB 28
#define GTE_ORGB 29
#define GTE_LZCS 30
#define GTE_LZCR 31
/* control registers */
#define GTE_R11R12 0
#define GTE_R13R21 1
#define GTE_R22R23 2
#define GTE_R31R32 3
#define GTE_R33 4
#define GTE_TRX 5
#define GTE_TRY 6
#define GTE_TRZ 7
#define GTE_L11L12 8
#define GTE_L13L21 9
#define GTE_L22L23 10
#define GTE_L31L32 11
#define GTE_L33 12
#define GTE_RBK 13
#define GTE_GBK 14
#define GTE_BBK 15
#define GTE_LR1LR2 16
#define GTE_LR3LG1 17
#define GTE_LG2LG3 18
#define GTE_LB1LB2 19
#define GTE_LB3 20
#define GTE_RFC 21
#define GTE_GFC 22
#define GTE_BFC 23
#define GTE_OFX 24
#define GTE_OFY 25
#define GTE_H 26
#define GTE_DQA 27
#define GTE_DQB 28
#define GTE_ZSF3 29
#define GTE_ZSF4 30
#define GTE_FLAG 31

/* command words (cop2 imm25: bits 0-5 the command, sf bit 19, lm bit 10; MVMVA: mx 17-18, v 15-16,
   cv 13-14), with the other bits as in PsyQ's libgte */
#define GTE_OP_RTPS 0x4A180001
#define GTE_OP_RTPT 0x4A280030
#define GTE_OP_NCLIP 0x4B400006
#define GTE_OP_OP(sf) (0x4B70000C | ((sf) << 19))
#define GTE_OP_DPCS 0x4A780010
#define GTE_OP_INTPL 0x4A980011
#define GTE_OP_MVMVA(sf, mx, v, cv, lm) \
    (0x4A400012 | ((sf) << 19) | ((mx) << 17) | ((v) << 15) | ((cv) << 13) | ((lm) << 10))
#define GTE_OP_NCDS 0x4AE80413
#define GTE_OP_CDP 0x4B280414
#define GTE_OP_NCDT 0x4AF80416
#define GTE_OP_NCCS 0x4B08041B
#define GTE_OP_CC 0x4B38041C
#define GTE_OP_NCS 0x4AC8041E
#define GTE_OP_NCT 0x4AD80420
#define GTE_OP_SQR(sf) (0x4AA00428 | ((sf) << 19))
#define GTE_OP_DCPL 0x4A680029
#define GTE_OP_DPCT 0x4AF8002A
#define GTE_OP_AVSZ3 0x4B58002D
#define GTE_OP_AVSZ4 0x4B68002E
#define GTE_OP_GPF(sf) (0x4B90003D | ((sf) << 19))
#define GTE_OP_GPL(sf) (0x4BA0003E | ((sf) << 19))
#define GTE_OP_NCCT 0x4B18043F

#define GTE_STR_(x) #x
#define GTE_STR(x) GTE_STR_(x)
#define gte_mtc2(v, r) __asm__ volatile("mtc2 %0, $" GTE_STR(r) : : "r"(v))
#define gte_mfc2(v, r) __asm__ volatile("mfc2 %0, $" GTE_STR(r) : "=r"(v))
#define gte_ctc2(v, r) __asm__ volatile("ctc2 %0, $" GTE_STR(r) : : "r"(v))
#define gte_cfc2(v, r) __asm__ volatile("cfc2 %0, $" GTE_STR(r) : "=r"(v))
/* "memory": gcc must have written what p points to before the lwc2. */
#define gte_lwc2(r, p, off) __asm__ volatile("lwc2 $" GTE_STR(r) ", " GTE_STR(off) "(%0)" : : "r"(p) : "memory")
#define gte_swc2(r, p, off) __asm__ volatile("swc2 $" GTE_STR(r) ", " GTE_STR(off) "(%0)" : : "r"(p) : "memory")
#define gte_nop() __asm__ volatile("nop")
#define gte_cmd(w) __asm__ volatile(".word %0" : : "i"(w))
/* Groups of moves written as one block: GNU as puts a nop between two separate mtc2 (a rule of MIPS I
   that the GTE does not need), not inside a noreorder block. The command that follows an mtc2 still needs one
   instruction. gte_mtc2_v012: V0, V1, V2 = six words already read. */
#define GTE_SEQ(s) ".set push\n\t.set noreorder\n\t" s ".set pop"
#define GTE_MT(i, r) "mtc2 %" #i ", $" GTE_STR(r) "\n\t"
#define gte_mtc2_2(a, ra, b, rb) \
    __asm__ volatile(GTE_SEQ(GTE_MT(0, ra) GTE_MT(1, rb)) : : "r"(a), "r"(b))
#define gte_mtc2_3(a, ra, b, rb, c, rc) \
    __asm__ volatile(GTE_SEQ(GTE_MT(0, ra) GTE_MT(1, rb) GTE_MT(2, rc)) : : "r"(a), "r"(b), "r"(c))
#define gte_mtc2_4(a, ra, b, rb, c, rc, d, rd) \
    __asm__ volatile(GTE_SEQ(GTE_MT(0, ra) GTE_MT(1, rb) GTE_MT(2, rc) GTE_MT(3, rd)) \
                     : : "r"(a), "r"(b), "r"(c), "r"(d))
#define gte_mtc2_v012(a, b, c, d, e, f) \
    __asm__ volatile(GTE_SEQ(GTE_MT(0, GTE_VXY0) GTE_MT(1, GTE_VZ0) GTE_MT(2, GTE_VXY1) GTE_MT(3, GTE_VZ1) \
                             GTE_MT(4, GTE_VXY2) GTE_MT(5, GTE_VZ2)) \
                     : : "r"(a), "r"(b), "r"(c), "r"(d), "r"(e), "r"(f))

/* Usual loads and stores (PsyQ's inline names, one instruction each). */
#define gte_ldv0(v) do { gte_lwc2(0, v, 0); gte_lwc2(1, v, 4); } while (0)
#define gte_ldv1(v) do { gte_lwc2(2, v, 0); gte_lwc2(3, v, 4); } while (0)
#define gte_ldv2(v) do { gte_lwc2(4, v, 0); gte_lwc2(5, v, 4); } while (0)
#define gte_stsxy(p) gte_swc2(14, p, 0)
#define gte_stsxy0(p) gte_swc2(12, p, 0)
#define gte_stsxy1(p) gte_swc2(13, p, 0)
#define gte_stsxy2(p) gte_swc2(14, p, 0)
#define gte_stsz(p) gte_swc2(19, p, 0)
#define gte_stotz(p) gte_swc2(7, p, 0)
#define gte_stopz(p) gte_swc2(24, p, 0)
#define gte_stmac0(p) gte_swc2(24, p, 0)

#define gte_rtps() gte_cmd(GTE_OP_RTPS)
#define gte_rtpt() gte_cmd(GTE_OP_RTPT)
#define gte_nclip() gte_cmd(GTE_OP_NCLIP)
#define gte_op(sf) gte_cmd(GTE_OP_OP(sf))
#define gte_dpcs() gte_cmd(GTE_OP_DPCS)
#define gte_intpl() gte_cmd(GTE_OP_INTPL)
#define gte_mvmva(sf, mx, v, cv, lm) gte_cmd(GTE_OP_MVMVA(sf, mx, v, cv, lm))
#define gte_ncds() gte_cmd(GTE_OP_NCDS)
#define gte_cdp() gte_cmd(GTE_OP_CDP)
#define gte_ncdt() gte_cmd(GTE_OP_NCDT)
#define gte_nccs() gte_cmd(GTE_OP_NCCS)
#define gte_cc() gte_cmd(GTE_OP_CC)
#define gte_ncs() gte_cmd(GTE_OP_NCS)
#define gte_nct() gte_cmd(GTE_OP_NCT)
#define gte_sqr(sf) gte_cmd(GTE_OP_SQR(sf))
#define gte_dcpl() gte_cmd(GTE_OP_DCPL)
#define gte_dpct() gte_cmd(GTE_OP_DPCT)
#define gte_avsz3() gte_cmd(GTE_OP_AVSZ3)
#define gte_avsz4() gte_cmd(GTE_OP_AVSZ4)
#define gte_gpf(sf) gte_cmd(GTE_OP_GPF(sf))
#define gte_gpl(sf) gte_cmd(GTE_OP_GPL(sf))
#define gte_ncct() gte_cmd(GTE_OP_NCCT)

#endif /* GTE_H_INCLUDED */
