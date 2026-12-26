/* INCLUDE_ASM(function): a routine that Namco wrote by hand in assembler, taken as it is from the arcade program:
   tools/build.py makes rom/FUNCTION.s from it (config/rom_routines.tsv). The C under #ifdef C_EQUIVALENT, next to it,
   does the same work; the PS1 build does not compile it. */
#ifndef INCLUDE_ASM_H
#define INCLUDE_ASM_H

#define INCLUDE_ASM(NAME) \
    __asm__( \
        ".text\n" \
        "\t.align\t2\n" \
        "\t.set noreorder\n" \
        "\t.set noat\n" \
        ".include \"rom/" #NAME ".s\"\n" \
        "\t.set reorder\n" \
        "\t.set at\n" \
    )

#endif
