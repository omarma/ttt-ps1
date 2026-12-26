/* Arcade program, 8015CE68 to 80160000: matrices of the fighters, models of the ranking screen, animated textures
   and extra scenery. */
#include "common.h"

s32 slot_pair_code_in_use_test(s32 arg0)
{
    if (*(s16 *)D_8024356A == 7)
        return 0;
    if (arg0 == (s8)D_8001110C[((s32 *)char_select)[0] * 8 + ((s32 *)char_select)[4]])
        return 1;
    if (arg0 == (s8)D_8001110C[((s32 *)char_select)[1] * 8 + ((s32 *)char_select)[5]])
        return 1;
    if (arg0 == (s8)D_8001110C[((s32 *)char_select)[2] * 8 + ((s32 *)char_select)[6]])
        return 1;
    if (arg0 == (s8)D_8001110C[((s32 *)char_select)[3] * 8 + ((s32 *)char_select)[7]])
        return 1;
    if (arg0 == players[0].charno || arg0 == players[1].charno)
        return 1;
    return 0;
}

typedef struct { s32 pad[10]; s32 v; } Sel8015CF54;
s32 slot_pair_code_get_maybe(s32 a0)
{
    u8 *b;
    s32 v;

    if (D_80243A78[a0] == 0)
        return -1;
    if (players[a0].move != *(Move **)(D_80243A80 + (a0 << 2))) {
        D_80243A78[a0] = 0;
        return -1;
    }
    b = (u8 *)&D_80243A70;
    if (b[a0 * 3 + 2] == 0)
        return -1;
    v = ((Sel8015CF54 *)(char_select + (a0 << 2)))->v + a0 * 3;
    return b[v];
}

s32 fighter_char_in_use_test(s32 a0)
{
    if (*(s16 *)D_8024356A == 7)
        return 0;
    if (a0 == ((s32 *)char_select)[0] || a0 == ((s32 *)char_select)[1] ||
        a0 == ((s32 *)char_select)[2] || a0 == ((s32 *)char_select)[3])
        return 1;
    if (players[0].character == a0)
        return 1;
    return players[1].character == a0;
}

s32 stage_packet_skip_test(s32 arg0, s32 arg1)
{
    s16 *t;
    s16 *p;
    s32 m;

    if (*(s16 *)D_8024356A == 7)
        return 0;
    if (arg1 == 0) {
        switch (stage_id) {
        case 2:
            t = (s16 *)D_80024038;
            break;
        case 4:
            t = (s16 *)D_8002404C;
            break;
        case 6:
            t = (s16 *)D_80024054;
            break;
        case 9:
            t = (s16 *)D_8002405C;
            break;
        case 12:
            t = (s16 *)D_80024064;
            break;
        default:
            return 0;
        }
    } else {
        switch (stage_id) {
        case 0:
            t = (s16 *)D_80024070;
            break;
        case 1:
            t = (s16 *)D_800240AC;
            break;
        case 2:
            t = (s16 *)D_800240D0;
            break;
        case 3:
            t = (s16 *)D_80024110;
            break;
        case 4:
            t = (s16 *)D_80024168;
            break;
        case 5:
            t = (s16 *)D_8002419C;
            break;
        case 6:
            t = (s16 *)D_800241C8;
            break;
        case 7:
            t = (s16 *)D_800241E0;
            break;
        case 8:
            t = (s16 *)D_8002424C;
            break;
        case 9:
            t = (s16 *)D_80024280;
            break;
        case 10:
        case 13:
            t = (s16 *)D_800242CC;
            break;
        case 12:
            t = (s16 *)D_800242FC;
            break;
        default:
            return 0;
        }
    }
    if (t[0] == 1) {
        if (t[1] != -1) {
            m = -1;
            p = t + 1;
            do {
                if (arg0 == *p)
                    return 0;
                p++;
            } while (*p != m);
        }
        return 1;
    }
    if (t[1] != -1) {
        m = -1;
        p = t + 1;
        do {
            if (arg0 == *p)
                return 1;
            p++;
        } while (*p != m);
    }
    return 0;
}

s32 stage_cmd_recode_test(s32 arg0, s32 arg1, s32 arg2)
{
    s16 *t;
    s16 *p;
    s32 n;
    s32 end;
    s32 end2;

    if (*(s16 *)D_8024356A == 7)
        return 0;
    switch (stage_id) {
    case 0:
        switch (arg0) {
        case 0x39: t = (s16 *)D_8002436C; goto search;
        case 0x47: t = (s16 *)D_80024374; goto search;
        case 0x48: t = (s16 *)D_80024380; goto search;
        case 0x49: t = (s16 *)D_80024388; goto search;
        case 0x57: t = (s16 *)D_800243C0; goto search;
        case 0x58: t = (s16 *)D_800243F0; goto search;
        case 0x59: t = (s16 *)D_80024404; goto search;
        case 0x66: t = (s16 *)D_80024410; goto search;
        case 0x67: t = (s16 *)D_80024460; goto search;
        case 0x68: t = (s16 *)D_80024484; goto search;
        case 0x69: t = (s16 *)D_80024494; goto search;
        case 0x74: t = (s16 *)D_800244A4; goto search;
        case 0x75: t = (s16 *)D_800244AC; goto search;
        case 0x76: t = (s16 *)D_800244D4; goto search;
        case 0x7A: t = (s16 *)D_800244EC; goto search;
        case 0x85: t = (s16 *)D_80024508; goto search;
        case 0x86: t = (s16 *)D_80024520; goto search;
        case 0x8A: t = (s16 *)D_80024528; goto search;
        case 0x96: t = (s16 *)D_80024530; goto search;
        case 0x97: t = (s16 *)D_8002453C; goto search;
        case 0x9A: t = (s16 *)D_80024544; goto search;
        case 0xA7: t = (s16 *)D_8002454C; goto search;
        case 0xA8: t = (s16 *)D_8002455C; goto search;
        case 0xAA: t = (s16 *)D_80024564; goto search;
        case 0xB8: t = (s16 *)D_80024580; goto search;
        case 0xB9: t = (s16 *)D_8002458C; goto search;
        case 0xC8: t = (s16 *)D_800245A8; goto search;
        case 0xC9: t = (s16 *)D_800245B0; goto search;
        }
        break;
    case 1:
        switch (arg0) {
        case 0x67: t = (s16 *)D_800245B8; goto search;
        case 0x76: t = (s16 *)D_800245C4; goto search;
        case 0x77: t = (s16 *)D_800245D4; goto search;
        case 0x78: t = (s16 *)D_800245DC; goto search;
        case 0x86: t = (s16 *)D_800245F0; goto search;
        case 0x89: t = (s16 *)D_80024600; goto search;
        }
        break;
    case 2:
        switch (arg0) {
        case 0x6B: t = (s16 *)D_80024610; goto search;
        case 0x7B: t = (s16 *)D_8002461C; goto search;
        case 0x56: t = (s16 *)D_8002462C; goto search;
        case 0x5B: t = (s16 *)D_80024638; goto search;
        case 0x5C: t = (s16 *)D_80024648; goto search;
        case 0x64: t = (s16 *)D_80024660; goto search;
        case 0x66: t = (s16 *)D_80024668; goto search;
        case 0x74: t = (s16 *)D_80024680; goto search;
        case 0x84: t = (s16 *)D_80024688; goto search;
        case 0x94: t = (s16 *)D_80024690; goto search;
        case 0x9B: t = (s16 *)D_80024698; goto search;
        case 0xB6: t = (s16 *)D_800246A0; goto search;
        case 0xB7: t = (s16 *)D_800246A8; goto search;
        case 0xB9: t = (s16 *)D_800246B0; goto search;
        case 0xD8: t = (s16 *)D_800246B8; goto search;
        }
        break;
    case 3:
        switch (arg0) {
        case 0x2B: t = (s16 *)D_800246C0; goto search;
        case 0x35: t = (s16 *)D_800246C8; goto search;
        case 0x41: t = (s16 *)D_800246D0; goto search;
        case 0x42: t = (s16 *)D_800246D8; goto search;
        case 0x44: t = (s16 *)D_800246E0; goto search;
        case 0x45: t = (s16 *)D_800246EC; goto search;
        case 0x5B: t = (s16 *)D_800246F4; goto search;
        case 0x61: t = (s16 *)D_800246FC; goto search;
        case 0x6B: t = (s16 *)D_80024708; goto search;
        case 0x7B: t = (s16 *)D_80024710; goto search;
        case 0x82: t = (s16 *)D_80024720; goto search;
        case 0x8B: t = (s16 *)D_80024728; goto search;
        case 0x9A: t = (s16 *)D_80024730; goto search;
        case 0x9B: t = (s16 *)D_80024754; goto search;
        case 0xAB: t = (s16 *)D_8002476C; goto search;
        case 0xBA: t = (s16 *)D_80024774; goto search;
        case 0xBB: t = (s16 *)D_8002479C; goto search;
        case 0xCA: t = (s16 *)D_800247AC; goto search;
        case 0xD4: t = (s16 *)D_800247D0; goto search;
        case 0xD5: t = (s16 *)D_800247E0; goto search;
        case 0xD7: t = (s16 *)D_800247EC; goto search;
        case 0xD9: t = (s16 *)D_800247F8; goto search;
        }
        break;
    case 4:
        switch (arg0) {
        case 0x46: t = (s16 *)D_80024804; goto search;
        case 0x49: t = (s16 *)D_8002480C; goto search;
        case 0x55: t = (s16 *)D_80024814; goto search;
        case 0x5A: t = (s16 *)D_80024834; goto search;
        case 0x65: t = (s16 *)D_80024854; goto search;
        case 0x6A: t = (s16 *)D_8002486C; goto search;
        case 0x95: t = (s16 *)D_80024884; goto search;
        case 0x9A: t = (s16 *)D_8002489C; goto search;
        case 0xA5: t = (s16 *)D_800248B4; goto search;
        case 0xA6: t = (s16 *)D_800248BC; goto search;
        case 0xA7: t = (s16 *)D_800248C8; goto search;
        case 0xA8: t = (s16 *)D_800248D4; goto search;
        case 0xA9: t = (s16 *)D_800248E0; goto search;
        case 0xAA: t = (s16 *)D_800248EC; goto search;
        }
        break;
    case 5:
        switch (arg0) {
        case 0x67: t = (s16 *)D_800248F4; goto search;
        case 0x68: t = (s16 *)D_80024918; goto search;
        case 0x69: t = (s16 *)D_80024944; goto search;
        case 0x6A: t = (s16 *)D_80024954; goto search;
        case 0x75: t = (s16 *)D_80024968; goto search;
        case 0x76: t = (s16 *)D_80024970; goto search;
        case 0x77: t = (s16 *)D_8002498C; goto search;
        case 0x78: t = (s16 *)D_80024994; goto search;
        case 0x79: t = (s16 *)D_800249A0; goto search;
        case 0x7A: t = (s16 *)D_800249C0; goto search;
        case 0x86: t = (s16 *)D_800249C8; goto search;
        case 0x87: t = (s16 *)D_800249DC; goto search;
        case 0x88: t = (s16 *)D_800249F8; goto search;
        case 0x89: t = (s16 *)D_80024A1C; goto search;
        case 0x97: t = (s16 *)D_80024A2C; goto search;
        case 0x98: t = (s16 *)D_80024A4C; goto search;
        case 0xA7: t = (s16 *)D_80024A80; goto search;
        case 0xA8: t = (s16 *)D_80024A8C; goto search;
        case 0xB7: t = (s16 *)D_80024AA8; goto search;
        case 0xB8: t = (s16 *)D_80024AC0; goto search;
        }
        break;
    case 6:
        switch (arg0) {
        case 0x66: t = (s16 *)D_80024AD8; goto search;
        case 0x67: t = (s16 *)D_80024B30; goto search;
        case 0x68: t = (s16 *)D_80024BB0; goto search;
        case 0x69: t = (s16 *)D_80024C20; goto search;
        case 0x79: t = (s16 *)D_80024C88; goto search;
        case 0x7A: t = (s16 *)D_80024C9C; goto search;
        case 0x89: t = (s16 *)D_80024CAC; goto search;
        case 0x8A: t = (s16 *)D_80024CC4; goto search;
        case 0x96: t = (s16 *)D_80024CD4; goto search;
        case 0x97: t = (s16 *)D_80024D2C; goto search;
        case 0x98: t = (s16 *)D_80024DA8; goto search;
        case 0x99: t = (s16 *)D_80024E18; goto search;
        }
        break;
    case 7:
        switch (arg0) {
        case 0x44: t = (s16 *)D_80024E80; goto search;
        case 0x45: t = (s16 *)D_80024E8C; goto search;
        case 0x48: t = (s16 *)D_80024E98; goto search;
        case 0x49: t = (s16 *)D_80024ED8; goto search;
        case 0x4A: t = (s16 *)D_80024F00; goto search;
        case 0x4B: t = (s16 *)D_80024F28; goto search;
        case 0x4C: t = (s16 *)D_80024F54; goto search;
        case 0x4D: t = (s16 *)D_80024F84; goto search;
        case 0x56: t = (s16 *)D_80024FAC; goto search;
        case 0x57: t = (s16 *)D_80024FDC; goto search;
        case 0x5D: t = (s16 *)D_80025010; goto search;
        case 0x65: t = (s16 *)D_80025018; goto search;
        case 0x66: t = (s16 *)D_80025028; goto search;
        case 0x6D: t = (s16 *)D_80025034; goto search;
        case 0x74: t = (s16 *)D_8002503C; goto search;
        case 0x75: t = (s16 *)D_80025060; goto search;
        case 0x7D: t = (s16 *)D_8002506C; goto search;
        case 0x7F: t = (s16 *)D_80025074; goto search;
        case 0x84: t = (s16 *)D_80025080; goto search;
        case 0x85: t = (s16 *)D_80025088; goto search;
        case 0x8D: t = (s16 *)D_800250A4; goto search;
        case 0x8F: t = (s16 *)D_800250AC; goto search;
        case 0x94: t = (s16 *)D_800250BC; goto search;
        case 0x95: t = (s16 *)D_800250C4; goto search;
        case 0x9F: t = (s16 *)D_800250D8; goto search;
        case 0xA4: t = (s16 *)D_800250E8; goto search;
        case 0xA5: t = (s16 *)D_800250F0; goto search;
        case 0xAF: t = (s16 *)D_800250FC; goto search;
        case 0xB6: t = (s16 *)D_8002510C; goto search;
        case 0xB7: t = (s16 *)D_80025114; goto search;
        case 0xB8: t = (s16 *)D_8002511C; goto search;
        case 0xB9: t = (s16 *)D_80025124; goto search;
        case 0xBC: t = (s16 *)D_8002512C; goto search;
        case 0xCB: t = (s16 *)D_80025134; goto search;
        }
        break;
    case 8:
        switch (arg0) {
        case 0x66: t = (s16 *)D_8002513C; goto search;
        case 0x67: t = (s16 *)D_80025154; goto search;
        case 0x68: t = (s16 *)D_80025170; goto search;
        case 0x69: t = (s16 *)D_80025188; goto search;
        case 0x76: t = (s16 *)D_800251A0; goto search;
        case 0x79: t = (s16 *)D_800251B4; goto search;
        case 0x86: t = (s16 *)D_800251C8; goto search;
        case 0x89: t = (s16 *)D_800251DC; goto search;
        case 0x96: t = (s16 *)D_800251F0; goto search;
        case 0x97: t = (s16 *)D_80025208; goto search;
        case 0x98: t = (s16 *)D_80025224; goto search;
        case 0x99: t = (s16 *)D_8002523C; goto search;
        }
        break;
    case 9:
        switch (arg0) {
        case 0x2A: t = (s16 *)D_800255EC; goto search;
        case 0x2B: t = (s16 *)D_800255F4; goto search;
        case 0x36: t = (s16 *)D_800255FC; goto search;
        case 0x43: t = (s16 *)D_80025630; goto search;
        case 0x45: t = (s16 *)D_80025638; goto search;
        case 0x46: t = (s16 *)D_80025658; goto search;
        case 0x47: t = (s16 *)D_80025668; goto search;
        case 0x48: t = (s16 *)D_80025674; goto search;
        case 0x53: t = (s16 *)D_8002567C; goto search;
        case 0x54: t = (s16 *)D_80025694; goto search;
        case 0x5A: t = (s16 *)D_8002569C; goto search;
        case 0x5C: t = (s16 *)D_800256A4; goto search;
        case 0x5D: t = (s16 *)D_800256B0; goto search;
        case 0x65: t = (s16 *)D_800256B8; goto search;
        case 0x74: t = (s16 *)D_800256FC; goto search;
        case 0x73: t = (s16 *)D_800256C8; goto search;
        case 0x7B: t = (s16 *)D_8002571C; goto search;
        case 0x7C: t = (s16 *)D_8002572C; goto search;
        case 0x83: t = (s16 *)D_80025740; goto search;
        case 0x84: t = (s16 *)D_8002575C; goto search;
        case 0x8B: t = (s16 *)D_80025778; goto search;
        case 0x94: t = (s16 *)D_80025788; goto search;
        case 0xA4: t = (s16 *)D_800257C0; goto search;
        case 0xA8: t = (s16 *)D_800257D8; goto search;
        case 0xA9: t = (s16 *)D_800257E0; goto search;
        case 0xAB: t = (s16 *)D_80025804; goto search;
        case 0xB3: t = (s16 *)D_8002580C; goto search;
        case 0xB4: t = (s16 *)D_80025818; goto search;
        case 0xB5: t = (s16 *)D_80025838; goto search;
        case 0xB6: t = (s16 *)D_80025850; goto search;
        case 0xB7: t = (s16 *)D_80025888; goto search;
        case 0xB8: t = (s16 *)D_800258A4; goto search;
        case 0xB9: t = (s16 *)D_800258BC; goto search;
        case 0xBA: t = (s16 *)D_800258F0; goto search;
        case 0xC4: t = (s16 *)D_800258F8; goto search;
        case 0xC7: t = (s16 *)D_80025904; goto search;
        case 0xC8: t = (s16 *)D_80025920; goto search;
        }
        break;
    case 10:
    case 13:
        switch (arg0) {
        case 0x66: t = (s16 *)D_80025504; goto search;
        case 0x67: t = (s16 *)D_80025510; goto search;
        case 0x69: t = (s16 *)D_80025564; goto search;
        case 0x7A: t = (s16 *)D_80025588; goto search;
        case 0xA6: t = (s16 *)D_800255A8; goto search;
        case 0xA7: t = (s16 *)D_800255CC; goto search;
        }
        break;
    case 12:
        switch (arg0) {
        case 0x14: t = (s16 *)D_80025254; goto search;
        case 0x15: t = (s16 *)D_80025268; goto search;
        case 0x1A: t = (s16 *)D_80025278; goto search;
        case 0x1B: t = (s16 *)D_8002528C; goto search;
        case 0x22: t = (s16 *)D_8002529C; goto search;
        case 0x23: t = (s16 *)D_800252C0; goto search;
        case 0x24: t = (s16 *)D_800252C8; goto search;
        case 0x2B: t = (s16 *)D_800252D4; goto search;
        case 0x2C: t = (s16 *)D_800252E0; goto search;
        case 0x2D: t = (s16 *)D_800252E8; goto search;
        case 0x31: t = (s16 *)D_80025310; goto search;
        case 0x32: t = (s16 *)D_8002531C; goto search;
        case 0x3D: t = (s16 *)D_80025324; goto search;
        case 0x41: t = (s16 *)D_80025330; goto search;
        case 0x42: t = (s16 *)D_80025340; goto search;
        case 0x4D: t = (s16 *)D_80025350; goto search;
        case 0x51: t = (s16 *)D_80025368; goto search;
        case 0x52: t = (s16 *)D_80025370; goto search;
        case 0x5D: t = (s16 *)D_80025378; goto search;
        case 0x62: t = (s16 *)D_80025380; goto search;
        case 0x6D: t = (s16 *)D_80025388; goto search;
        case 0x71: t = (s16 *)D_80025390; goto search;
        case 0x92: t = (s16 *)D_800253A0; goto search;
        case 0x9D: t = (s16 *)D_800253A8; goto search;
        case 0xA1: t = (s16 *)D_800253B0; goto search;
        case 0xA2: t = (s16 *)D_800253BC; goto search;
        case 0xA6: t = (s16 *)D_800253C4; goto search;
        case 0xAD: t = (s16 *)D_800253D0; goto search;
        case 0xAE: t = (s16 *)D_800253DC; goto search;
        case 0xB1: t = (s16 *)D_800253E4; goto search;
        case 0xB2: t = (s16 *)D_800253F0; goto search;
        case 0xBD: t = (s16 *)D_80025400; goto search;
        case 0xBE: t = (s16 *)D_80025414; goto search;
        case 0xC1: t = (s16 *)D_8002541C; goto search;
        case 0xC2: t = (s16 *)D_8002542C; goto search;
        case 0xCD: t = (s16 *)D_80025434; goto search;
        case 0xCE: t = (s16 *)D_80025444; goto search;
        case 0xD2: t = (s16 *)D_8002544C; goto search;
        case 0xD3: t = (s16 *)D_80025474; goto search;
        case 0xD4: t = (s16 *)D_8002547C; goto search;
        case 0xD5: t = (s16 *)D_8002548C; goto search;
        case 0xD6: t = (s16 *)D_80025498; goto search;
        case 0xDA: t = (s16 *)D_800254A0; goto search;
        case 0xDB: t = (s16 *)D_800254A8; goto search;
        case 0xDC: t = (s16 *)D_800254B8; goto search;
        case 0xDD: t = (s16 *)D_800254C8; goto search;
        case 0xE7: t = (s16 *)D_800254EC; goto search;
        case 0xE8: t = (s16 *)D_800254F4; goto search;
        case 0xE9: t = (s16 *)D_800254FC; goto search;
        }
        break;
    }
    return 0;

search:
    n = 0;
    if (*t != -1) {
        end = -1;
        p = t;
        do {
            if (arg1 == *p)
                return 1;
            p++;
            n++;
        } while (*p != end);
    }
    n++;
    if (arg2 != 0) {
        t = t - -n;         /* n * 2 + t */
        if (*t != -1) {
            end2 = -1;
            p = t;
            do {
                if (arg1 == *p)
                    return 1;
                p++;
            } while (*p != end2);
        }
    }
    return 0;
}

void VectorNormal(void *, void *);
void OuterProduct12(void *, void *, void *);

void mat_orthonormalize(void *a0, MATRIX *a1)
{
    s32 *C = (s32 *)0x1F800060;

    C[0] = FIELD(a0, s16, 0x0);
    C[1] = FIELD(a0, s16, 0x6);
    C[2] = FIELD(a0, s16, 0xC);
    VectorNormal(C, (void *)0x1F800040);
    {
        s32 *n = (s32 *)0x1F800040;
        s32 dot;

        AS(u16, a1->m[0][0]) = n[0];
        AS(u16, a1->m[1][0]) = n[1];
        AS(u16, a1->m[2][0]) = n[2];

        dot = (FIELD(a0, s16, 0x2) * n[0] +
               FIELD(a0, s16, 0x8) * n[1] +
               FIELD(a0, s16, 0xE) * n[2]) >> 12;
        C[0] = FIELD(a0, s16, 0x2) - ((dot * n[0]) >> 12);
        C[1] = FIELD(a0, s16, 0x8) - ((dot * n[1]) >> 12);
        C[2] = FIELD(a0, s16, 0xE) - ((dot * n[2]) >> 12);
    }
    VectorNormal(C, (void *)0x1F800050);
    {
        s32 *m = (s32 *)0x1F800050;

        AS(u16, a1->m[0][1]) = m[0];
        AS(u16, a1->m[1][1]) = m[1];
        AS(u16, a1->m[2][1]) = m[2];
    }
    OuterProduct12((void *)0x1F800040, (void *)0x1F800050, C);
    AS(u16, a1->m[0][2]) = C[0];
    AS(u16, a1->m[1][2]) = C[1];
    AS(u16, a1->m[2][2]) = C[2];
}

void mat3_scale_add(void *, void *, s16, void *);
void mat_orthonormalize(void *, MATRIX *);

void fighter_matrix_scale_ortho(s32 unused, Player *p, void *q, void *r, s32 n)
{
    mat3_scale_add(r, q, p->unk_1A50, (void *)0x1F800000);
    mat_orthonormalize((void *)0x1F800000, (MATRIX *)n);
}

s16 anim_blend_root_y(Player *p, s32 arg1)
{
    s16 a = p->unk_1A50 * 2;
    s32 m = p->unk_1A3E * a;
    return (s16)(arg1 + m / 8192);
}

#ifdef C_EQUIVALENT
/* out[i] = b[i] + (k * a[i] >> 12) for the 9 s16 of two 3x3 matrices, with one GPF command per row of a (IR0 = k). C
   equivalent of a routine written by hand in assembler. All the reads of a and b come before the first write: out
   may overlap a or b. gcc places the loads in the cycles where the GTE works. */
void mat3_scale_add(void *pa, void *pb, s16 k, void *pout)
{
    s16 *a = pa;
    s16 *b = pb;
    s16 *out = pout;
    u32 w0, w4, w6;
    s32 a1, a2, a3, a5, a7, a8;
    u32 bw0, bw4, bw6;
    s32 b1, b2, b3, b5, b8;
    s32 r0, r1, r2, r3, r4, r5, r6, r7, r8;

    w0 = *(u32 *)a;
    a2 = a[2];
    a1 = w0 >> 16;
    gte_mtc2(k, GTE_IR0);
    gte_mtc2(w0, GTE_IR1);
    gte_mtc2(a1, GTE_IR2);
    gte_mtc2(a2, GTE_IR3);
    a3 = a[3];
    gte_gpf(1);
    w4 = *(u32 *)(a + 4);
    bw0 = *(u32 *)b;
    b2 = b[2];
    b1 = bw0 >> 16;
    a5 = w4 >> 16;
    gte_mfc2(r0, GTE_IR1);
    gte_mfc2(r1, GTE_IR2);
    gte_mfc2(r2, GTE_IR3);
    r0 += bw0;
    r1 += b1;
    r2 += b2;
    gte_mtc2(a3, GTE_IR1);
    gte_mtc2(w4, GTE_IR2);
    gte_mtc2(a5, GTE_IR3);
    w6 = *(u32 *)(a + 6);
    gte_gpf(1);
    a8 = a[8];
    b3 = b[3];
    bw4 = *(u32 *)(b + 4);
    a7 = w6 >> 16;
    b5 = bw4 >> 16;
    gte_mfc2(r3, GTE_IR1);
    gte_mfc2(r4, GTE_IR2);
    gte_mfc2(r5, GTE_IR3);
    gte_mtc2(w6, GTE_IR1);
    gte_mtc2(a7, GTE_IR2);
    gte_mtc2(a8, GTE_IR3);
    r3 += b3;
    gte_gpf(1);
    r4 += bw4;
    r5 += b5;
    bw6 = *(u32 *)(b + 6);
    b8 = b[8];
    gte_mfc2(r6, GTE_IR1);
    gte_mfc2(r7, GTE_IR2);
    gte_mfc2(r8, GTE_IR3);
    r6 += bw6;
    r7 += bw6 >> 16;
    r8 += b8;
    out[0] = r0;
    out[1] = r1;
    out[2] = r2;
    out[3] = r3;
    out[4] = r4;
    out[5] = r5;
    out[6] = r6;
    out[7] = r7;
    out[8] = r8;
}
#else
INCLUDE_ASM(mat3_scale_add);
#endif

/* Packs a0 (low half) and a2 (high half) into R11R12, loads R13R21 from the 5th argument, IR1..IR3 from a1, a3 and
   the 6th argument, then MVMVA (rotation x IR) and returns MAC1 */
s32 gte_rot_mvmva_ir(s32 a0, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5)
{
    s32 r4;
    s32 r5;
    s32 m1;

    /* R11R12 = a0 | a2 << 16 */
    gte_ctc2((a0 & 0xFFFF) | (a2 << 16), GTE_R11R12);
    /* IR1 = a1, IR2 = a3 */
    gte_mtc2(a1, GTE_IR1);
    gte_mtc2(a3, GTE_IR2);
    r4 = a4; r5 = a5;
    /* R13R21 = 5th argument, IR3 = 6th argument */
    gte_ctc2(r4, GTE_R13R21);
    gte_mtc2(r5, GTE_IR3);
    /* MVMVA sf=0, mx=rotation, v=IR, cv=none, lm=0 */
    gte_nop();
    gte_nop();
    gte_mvmva(0, 0, 3, 3, 0);
    gte_mfc2(m1, GTE_MAC1);
    return m1;
}

#ifdef C_EQUIVALENT
/* Rendering of a 3D model of the ranking screen: C equivalent of a routine written by hand in assembler. The
   vertices are already projected by vec_project_list (SXY words of the scratchpad at 1F800000). Walks the list of
   the primitives, rejects those that turn their back to the screen (nclip), writes the vertices into the GPU packet
   and links it into the ordering table at the average depth of its vertices (avsz3 / avsz4).
   args: {primitive list, output buffer of the packets, ordering table, number of primitives, table of the vertex Z
   (s16, one per vertex)}.
   win: visibility window {x min << 16, x max << 16, y min << 16}. Nothing is drawn if the vertex 0, the origin of
   the model, is outside.
   scene: not used. The callers ignore the returned value.
   The first word of a primitive gives its type, hence its size in the list and in the output (also for a back face).
   In the column of the indices, 5h = bits 16-23 of the word 5, 6l = bits 0-7 of the word 6.
     code      packet  list  output  indices of the vertices
     2C000709  FT4     0x20  0x28    5h 6l 6h 7l
     24000507  FT3     0x18  0x20    4h 5l 5h
     3C00080C  GT4     0x24  0x34    5h 6h 7h 8h
     28000405  F4      0x14  0x18    2h 3l 3h 4l
     30000406  G3      0x14  0x1C    2h 3h 4h
     38000508  G4      0x18  0x24    2h 3h 4h 5h
   Any other code: neither the list nor the output advances. nclip runs on the 1st, 2nd and last vertices. */

#define TAG_IS(x) (tag == (x))
/* the vertex Z: z = table[offset / 2] (halfwords), stored in SZ0-SZ3 (four vertices) or SZ1-SZ3 (three);
   then the average depth (avsz4 / avsz3) and the insertion at the head of the ordering table entry */
#define Z_GATHER4() do { \
        z0 >>= 1; z1 >>= 1; z2 >>= 1; z3 >>= 1; \
        z0 += zv; z1 += zv; z2 += zv; z3 += zv; \
        z0 = *(s16 *)z0; z1 = *(s16 *)z1; z2 = *(s16 *)z2; z3 = *(s16 *)z3; \
        gte_mtc2(z0, GTE_SZ0); gte_mtc2(z1, GTE_SZ1); gte_mtc2(z2, GTE_SZ2); gte_mtc2(z3, GTE_SZ3); \
        gte_avsz4(); \
    } while (0)
#define Z_GATHER3() do { \
        z0 >>= 1; z1 >>= 1; z2 >>= 1; \
        z0 += zv; z1 += zv; z2 += zv; \
        z0 = *(s16 *)z0; z1 = *(s16 *)z1; z2 = *(s16 *)z2; \
        gte_mtc2(z0, GTE_SZ1); gte_mtc2(z1, GTE_SZ2); gte_mtc2(z2, GTE_SZ3); \
        gte_avsz3(); \
    } while (0)
#define OT_LINK() do { \
        gte_mfc2(z0, GTE_OTZ); \
        gte_nop(); \
        slot = ot + z0; \
        w1 = (u32)pkt & link_mask; \
        w0 = *slot & link_mask; \
        w0 |= hdr; \
        pkt[0] = w0; \
        *slot = w1; \
    } while (0)

s32 func_8015E4E0(s32 *args, s32 *win, s32 scene)
{
    u8 *scr;        /* scratchpad: SXY words of the vertices at 1F800000 */
    u32 ix_mask;   /* 0x3FC: mask of a vertex offset (byte * 4) */
    u32 *prim;      /* current primitive of the list */
    u32 *pkt;       /* current output packet */
    u32 *ot;        /* ordering table */
    s32 n;          /* primitives left */
    u32 zv;        /* table of the vertex Z (s16) */
    u32 link_mask;  /* 0xFFFFFF: address mask of an ordering table entry */
    s32 xmin;
    s32 xmax;
    s32 ymin;
    s32 origin;    /* SXY word of vertex 0 */
    s32 diff;
    u32 v0_;
    u32 v1_;
    u32 v2_;
    u32 v3_;
    u32 z0;        /* vertex offsets, then Z */
    u32 z1;
    u32 z2;
    u32 z3;
    s32 mac;        /* MAC0 of the nclip */
    u32 *slot;     /* ordering table entry */
    u32 tag;        /* first word of the primitive */
    u32 hdr;       /* packet length << 24 */
    u32 w0;
    u32 w1;

    xmin = win[0];
    xmax = win[1];
    ymin = win[2];
    scr = (u8 *)0x1F800000;
    origin = *(s32 *)scr;
    diff = ymin - origin;
    if (diff > 0) goto done;
    origin <<= 16;
    diff = xmin - origin;
    if (diff > 0) goto done;
    diff = xmax - origin;
    if (diff < 0) goto done;
    pkt = (u32 *)args[1];
    ot = (u32 *)args[2];
    n = args[3];
    zv = args[4];
    prim = (u32 *)args[0];
    link_mask = 0xFFFFFF;
    ix_mask = 0x3FC;
    do {
        tag = prim[0];
        if (tag == 0x2C000709) {
            /* textured quad (FT4): vertices 5 high, 6 low, 6 high, 7 low; nclip on 1st, 2nd, 4th */
            v0_ = prim[5];
            v1_ = prim[6];
            v3_ = prim[7];
            v0_ >>= 14;
            v1_ <<= 2;
            v2_ = v1_ >> 16;
            v3_ <<= 2;
            v0_ &= ix_mask;
            v1_ &= ix_mask;
            v2_ &= ix_mask;
            v3_ &= ix_mask;
            z0 = v0_;
            z1 = v1_;
            z2 = v2_;
            z3 = v3_;
            v0_ += (u32)scr;
            v1_ += (u32)scr;
            v3_ += (u32)scr;
            gte_lwc2(GTE_SXY0, v0_, 0);
            gte_lwc2(GTE_SXY1, v1_, 0);
            gte_lwc2(GTE_SXY2, v3_, 0);
            prim += 8;
            v2_ += (u32)scr;
            gte_nclip();
            v2_ = *(u32 *)v2_; /* 3rd vertex, read during the nclip */
            gte_mfc2(mac, GTE_MAC0);
            gte_swc2(GTE_SXY0, pkt, 8);
            (void)*(volatile s32 *)ot; /* read without effect, as in the arcade program */
            if (mac > 0) {
                gte_swc2(GTE_SXY1, pkt, 0x10);
                pkt[6] = v2_;
                gte_swc2(GTE_SXY2, pkt, 0x20);
                Z_GATHER4();
                hdr = 0x09000000;
                OT_LINK();
            }
            pkt += 10;
        } else if (TAG_IS(0x24000507)) {
            /* textured triangle (FT3): vertices 4 high, 5 low, 5 high */
            v0_ = prim[4];
            v1_ = prim[5];
            v0_ >>= 14;
            v1_ <<= 2;
            v2_ = v1_ >> 16;
            v0_ &= ix_mask;
            v1_ &= ix_mask;
            v2_ &= ix_mask;
            z0 = v0_;
            z1 = v1_;
            z2 = v2_;
            v0_ += (u32)scr;
            v1_ += (u32)scr;
            v2_ += (u32)scr;
            gte_lwc2(GTE_SXY0, v0_, 0);
            gte_lwc2(GTE_SXY1, v1_, 0);
            gte_lwc2(GTE_SXY2, v2_, 0);
            hdr = 0x07000000;
            gte_nop();
            gte_nclip();
            prim += 6;
            gte_mfc2(mac, GTE_MAC0);
            gte_swc2(GTE_SXY0, pkt, 8);
            if (mac > 0) {
                gte_swc2(GTE_SXY1, pkt, 0x10);
                gte_swc2(GTE_SXY2, pkt, 0x18);
                Z_GATHER3();
                OT_LINK();
            }
            pkt += 8;
        } else if (TAG_IS(0x3C00080C)) {
            /* shaded quad (GT4): vertices 5 to 8 (high); nclip on 1st, 2nd, 4th */
            v0_ = prim[5];
            v1_ = prim[6];
            v2_ = prim[7];
            v3_ = prim[8];
            v0_ >>= 14; v1_ >>= 14; v2_ >>= 14; v3_ >>= 14;
            v0_ &= ix_mask; v1_ &= ix_mask; v2_ &= ix_mask; v3_ &= ix_mask;
            z0 = v0_;
            z1 = v1_;
            z2 = v2_;
            z3 = v3_;
            v0_ += (u32)scr;
            v1_ += (u32)scr;
            v3_ += (u32)scr;
            gte_lwc2(GTE_SXY0, v0_, 0);
            gte_lwc2(GTE_SXY1, v1_, 0);
            gte_lwc2(GTE_SXY2, v3_, 0);
            hdr = 0x0C000000;
            gte_nop();
            gte_nclip();
            prim += 9;
            v2_ += (u32)scr;
            v2_ = *(u32 *)v2_;
            gte_mfc2(mac, GTE_MAC0);
            gte_swc2(GTE_SXY0, pkt, 8);
            if (mac > 0) {
                gte_swc2(GTE_SXY1, pkt, 0x14);
                pkt[8] = v2_;
                gte_swc2(GTE_SXY2, pkt, 0x2C);
                Z_GATHER4();
                OT_LINK();
            }
            pkt += 13;
        } else if (TAG_IS(0x28000405)) {
            /* flat quad (F4): vertices 2 high, 3 low, 3 high, 4 low */
            v0_ = prim[2];
            v1_ = prim[3];
            v3_ = prim[4];
            v0_ >>= 14;
            v2_ = v1_ >> 14;
            v1_ <<= 2;
            v3_ <<= 2;
            v0_ &= ix_mask;
            v1_ &= ix_mask;
            v2_ &= ix_mask;
            v3_ &= ix_mask;
            z0 = v0_;
            z1 = v1_;
            z2 = v2_;
            z3 = v3_;
            v0_ += (u32)scr;
            v1_ += (u32)scr;
            v3_ += (u32)scr;
            gte_lwc2(GTE_SXY0, v0_, 0);
            gte_lwc2(GTE_SXY1, v1_, 0);
            gte_lwc2(GTE_SXY2, v3_, 0);
            gte_nop();
            gte_nop();
            gte_nclip();
            v2_ += (u32)scr;
            prim += 5;
            v2_ = *(u32 *)v2_;
            gte_mfc2(mac, GTE_MAC0);
            gte_swc2(GTE_SXY0, pkt, 8);
            hdr = 0x05000000;
            if (mac > 0) {
                gte_swc2(GTE_SXY1, pkt, 0xC);
                pkt[4] = v2_;
                gte_swc2(GTE_SXY2, pkt, 0x14);
                Z_GATHER4();
                OT_LINK();
            }
            pkt += 6;
        } else if (TAG_IS(0x30000406)) {
            /* shaded triangle (G3): vertices 2, 3, 4 (high) */
            v0_ = prim[2];
            v1_ = prim[3];
            v2_ = prim[4];
            v0_ >>= 14; v1_ >>= 14; v2_ >>= 14;
            v0_ &= ix_mask; v1_ &= ix_mask; v2_ &= ix_mask;
            z0 = v0_;
            z1 = v1_;
            z2 = v2_;
            v0_ += (u32)scr;
            v1_ += (u32)scr;
            v2_ += (u32)scr;
            gte_lwc2(GTE_SXY0, v0_, 0);
            gte_lwc2(GTE_SXY1, v1_, 0);
            gte_lwc2(GTE_SXY2, v2_, 0);
            gte_nop();
            gte_nop();
            gte_nclip();
            prim += 5;
            hdr = 0x06000000;
            gte_mfc2(mac, GTE_MAC0);
            gte_swc2(GTE_SXY0, pkt, 8);
            if (mac > 0) {
                gte_swc2(GTE_SXY1, pkt, 0x10);
                gte_swc2(GTE_SXY2, pkt, 0x18);
                Z_GATHER3();
                OT_LINK();
            }
            pkt += 7;
        } else if (TAG_IS(0x38000508)) {
            /* shaded quad (G4): vertices 2 to 5 (high) */
            v0_ = prim[2];
            v1_ = prim[3];
            v2_ = prim[4];
            v3_ = prim[5];
            v0_ >>= 14; v1_ >>= 14; v2_ >>= 14; v3_ >>= 14;
            v0_ &= ix_mask; v1_ &= ix_mask; v2_ &= ix_mask; v3_ &= ix_mask;
            z0 = v0_;
            z1 = v1_;
            z2 = v2_;
            z3 = v3_;
            v0_ += (u32)scr;
            v1_ += (u32)scr;
            v3_ += (u32)scr;
            gte_lwc2(GTE_SXY0, v0_, 0);
            gte_lwc2(GTE_SXY1, v1_, 0);
            gte_lwc2(GTE_SXY2, v3_, 0);
            hdr = 0x08000000;
            gte_nop();
            gte_nclip();
            v2_ += (u32)scr;
            prim += 6;
            v2_ = *(u32 *)v2_;
            gte_mfc2(mac, GTE_MAC0);
            gte_swc2(GTE_SXY0, pkt, 8);
            if (mac > 0) {
                gte_swc2(GTE_SXY1, pkt, 0x10);
                pkt[6] = v2_;
                gte_swc2(GTE_SXY2, pkt, 0x20);
                Z_GATHER4();
                OT_LINK();
            }
            pkt += 9;
        }
    } while (--n > 0);
done:
    return link_mask;
}

#undef TAG_IS
#undef Z_GATHER4
#undef Z_GATHER3
#undef OT_LINK
#else
INCLUDE_ASM(func_8015E4E0);
#endif

s32 vram_task_add(u16 *src, s16 a1, s16 a2);
void stage7_anim_state0_init(void);
void stage7_anim_state1_step(void);
void stage7_anim_state2_step(void);
void stage7_anim_state3_step(void);
void stage7_anim_state4_step(void);
void stage7_anim_state5_step(void);
void stage7_anim_state6_step(void);
void stage7_anim_state7_step(void);
void stage7_anim_state8_step(void);
void stage7_anim_state9_step(void);

typedef struct {
    u16 x;
    u16 y;
} Pt_8015EB70;

void stage_vram_anim_update(void)
{
    u32 a;
    s32 b;
    s32 s4;

    a = D_80243A98 + 1;
    b = D_80243A9A + 1;
    D_80243A98 = a;
    D_80243A9A = b;

    switch (stage_id) {
#ifndef PORT_PS1
    case 3:
        if ((a & 3) == 0) {
            u16 *rect;
            s4 = (a >> 2) & 0x3F;
            if (s4 >= 0x3F) {
                s4 = 0;
                D_80243A98 = 0;
            }
            rect = (u16 *)&D_80243A88;
            D_80243A8C = 0x10;
            D_80243A8E = 0x40;
            D_80243A88 = ((Pt_8015EB70 *)D_80028378)[s4].x;
            D_80243A8A = ((Pt_8015EB70 *)D_80028378)[s4].y;
            vram_task_add(rect, 0x10, 0x280);

            s4 = (((s16)D_80243A98 >> 2) + 0x15) & 0x3F;
            D_80243A8C = 0x10;
            D_80243A8E = 0x40;
            D_80243A88 = ((Pt_8015EB70 *)D_80028378)[s4].x;
            D_80243A8A = ((Pt_8015EB70 *)D_80028378)[s4].y;
            vram_task_add(rect, 0x10, 0x2C0);

            s4 = (((s16)D_80243A98 >> 2) + 0x2A) & 0x3F;
            D_80243A8C = 0x10;
            D_80243A8E = 0x40;
            D_80243A88 = ((Pt_8015EB70 *)D_80028378)[s4].x;
            D_80243A8A = ((Pt_8015EB70 *)D_80028378)[s4].y;
            vram_task_add(rect, 0x50, 0x300);
        }
        break;
    case 6:
        if (((s16)a >> 1) >= 0x60) {
            D_80243A98 = 0;
        }
        if (D_80243A98 & 1) {
            u16 *rect;
            s4 = (s16)D_80243A98 >> 1;
            rect = (u16 *)&D_80243A88;
            D_80243A8C = 0x10;
            D_80243A8E = 0x20;
            D_80243A88 = ((Pt_8015EB70 *)D_80028478)[s4].x;
            D_80243A8A = ((Pt_8015EB70 *)D_80028478)[s4].y;
            vram_task_add(rect, 0x90, 0x230);
            if (D_800286B8[s4] != 0) {
                s4 = D_800286B8[s4] - 1;
                D_80243A8C = 0x10;
                D_80243A8E = 0x40;
                D_80243A88 = ((Pt_8015EB70 *)D_80028678)[s4 * 2].x;
                D_80243A8A = ((Pt_8015EB70 *)D_80028678)[s4 * 2].y;
                vram_task_add(rect, 0, 0x240);
                D_80243A8C = 0x10;
                D_80243A8E = 0x40;
                D_80243A88 = ((Pt_8015EB70 *)D_80028678)[(s4 * 2) | 1].x;
                D_80243A8A = ((Pt_8015EB70 *)D_80028678)[(s4 * 2) | 1].y;
                vram_task_add(rect, 0, 0x200);
                D_80243A94 = 0x10;
                D_80243A96 = 1;
                D_80243A90 = ((Pt_8015EB70 *)D_80028718)[s4 * 2].x;
                D_80243A92 = ((Pt_8015EB70 *)D_80028718)[s4 * 2].y;
                vram_task_add((u16 *)&D_80243A90, 0x290, 0x60);
            }
        } else {
            s4 = (b >> 1) & 0x1F;
            D_80243A8C = 8;
            D_80243A8E = 0x40;
            D_80243A88 = ((Pt_8015EB70 *)D_800285F8)[s4].x;
            D_80243A8A = ((Pt_8015EB70 *)D_800285F8)[s4].y;
            vram_task_add((u16 *)&D_80243A88, 0x58, 0x2C0);
        }
        break;
#endif
    case 7:
        if (D_80243A9C[0] != 0) {
            switch (D_80243A9E) {
            case 0:
                stage7_anim_state0_init();
                /* fallthrough */
            case 1:
                stage7_anim_state1_step();
                break;
            case 2:
                stage7_anim_state2_step();
                break;
            case 3:
                stage7_anim_state3_step();
                break;
            case 4:
                stage7_anim_state4_step();
                break;
            case 5:
                stage7_anim_state5_step();
                break;
            case 6:
                stage7_anim_state6_step();
                break;
            case 7:
                stage7_anim_state7_step();
                break;
            case 8:
                stage7_anim_state8_step();
                break;
            case 9:
                stage7_anim_state9_step();
                break;
            }
            if (D_80243AA6 != -1) {
#ifndef PORT_PS1
                D_80243A8C = 0x10;
                D_80243A8E = 0x40;
                D_80243A88 = ((Pt_8015EB70 *)D_80028834)[D_80243AA6 * 2].x;
                D_80243A8A = ((Pt_8015EB70 *)D_80028834)[D_80243AA6 * 2].y;
                vram_task_add((u16 *)&D_80243A88, 0x20, 0x3C0);
                D_80243A94 = 0x10;
                D_80243A96 = 1;
                D_80243A90 = ((Pt_8015EB70 *)D_80028834)[(D_80243AA6 * 2) | 1].x;
                D_80243A92 = ((Pt_8015EB70 *)D_80028834)[(D_80243AA6 * 2) | 1].y;
                vram_task_add((u16 *)&D_80243A90, 0x2C0, 0x62);
#endif
                D_80243AA6 = -1;
            }
        }
        break;
#ifndef PORT_PS1
    case 14:
        s4 = (a >> 2) & 0x3F;
        s4 = D_800289DC[s4];
        D_80243A94 = 0x10;
        D_80243A96 = 1;
        D_80243A90 = ((s4 & 0xF) * 0x10) + 0x200;
        D_80243A92 = ((s32)(s4 & 0x10) >> 4) + 0xE0;
        vram_task_add((u16 *)&D_80243A90, 0x200, 0x60);
        break;
#endif
    }
}

s32 rand(void);

void stage7_anim_state7_step(void)
{
    u16 n;
    u16 t;
    s16 s;

    n = D_80243AA4 + 1;
    D_80243AA4 = n;
    if ((n & 7) == 0) {
        s = D_800287A4[(s16)n >> 3];
        D_80243AA6 = s;
        if (s == -1) {
            t = D_80243AA0[0] - 1;
            D_80243AA0[0] = t;
            if ((s16)t > 0) {
                D_80243AA4 = 0;
                D_80243AA6 = D_800287A4[0];
                return;
            }
            if (rand() & 3) {
                D_80243AA4 = 0;
                D_80243A9E = 9;
                D_80243AA6 = (s16)D_80028820[0];
            } else {
                D_80243AA0[0] = (rand() & 3) + 1;
                D_80243AA4 = 0;
                D_80243A9E = 8;
                D_80243AA6 = (s16)D_800287D8[0];
            }
        }
    }
}

s32 rand(void);

void stage7_anim_state8_step(void)
{
    u16 t;
    u16 n;

    t = D_80243AA4 + 1;
    D_80243AA4 = t;
    if ((t & 7) == 0) {
        D_80243AA6 = D_800287D8[((s32)(s16)t) >> 3];
        if (D_80243AA6 == -1) {
            n = D_80243AA0[0] - 1;
            D_80243AA0[0] = n;
            if ((s16)n > 0) {
                D_80243AA4 = 0;
                D_80243AA6 = D_800287D8[0];
                return;
            }
            if (rand() & 3) {
                D_80243AA4 = 0;
                D_80243A9E = 9;
                D_80243AA6 = D_80028820[0];
            } else {
                D_80243AA0[0] = (rand() & 3) + 1;
                D_80243AA4 = 0;
                D_80243A9E = 7;
                D_80243AA6 = D_800287A4[0];
            }
        }
    }
}

s32 rand(void);

void stage7_anim_state0_init(void)
{
    D_80243AA0[0] = rand() & 0x1F;
    D_80243A9E = 1;
    D_80243AA6 = D_80028758[0];
}

s32 rand(void);

void stage7_anim_state1_step(void)
{
    u16 n;
    s32 r;

    n = D_80243AA0[0] - 1;
    D_80243AA0[0] = n;
    if ((s16)n <= 0) {
        r = rand();
        switch (r % 3) {
        case 0:
            D_80243AA0[0] = (rand() & 3) + 5;
            D_80243AA4 = 0;
            D_80243A9E = 2;
            D_80243AA6 = (s16)D_80028758[0];
            break;
        case 1:
            D_80243AA4 = 0;
            D_80243A9E = 3;
            D_80243AA6 = (s16)D_8002876C[0];
            break;
        case 2:
            D_80243AA4 = 0;
            D_80243A9E = 6;
            D_80243AA6 = (s16)D_8002880C[0];
            break;
        }
    }
}

s32 rand(void);

void stage7_anim_state2_step(void)
{
    s32 n;
    u16 v;
    u16 c;

    n = D_80243AA4 + 1;
    D_80243AA4 = n;
    if ((n & 3) == 0) {
        v = D_80028758[(s16)n >> 2];
        D_80243AA6 = v;
        if ((s16)v == -1) {
            c = D_80243AA0[0] - 1;
            D_80243AA0[0] = c;
            if ((s16)c <= 0) {
                D_80243AA0[0] = rand() & 0x1F;
                D_80243A9E = 1;
                D_80243AA6 = D_80028758[0];
            } else {
                D_80243AA4 = 0;
                D_80243AA6 = D_80028758[0];
            }
        }
    }
}

s32 rand(void);

void stage7_anim_state3_step(void)
{
    s32 t;
    s16 v;

    t = D_80243AA4 + 1;
    D_80243AA4 = t;
    if ((t & 7) == 0) {
        v = D_8002876C[((s16)t) >> 3];
        D_80243AA6 = v;
        if (v == -1) {
            D_80243AA0[0] = (rand() & 0x7F) + 0x78;
            D_80243A9E = 4;
            D_80243AA6 = D_80028788[0];
        }
    }
}

void stage7_anim_state4_step(void)
{
    u16 v;

    v = D_80243AA0[0] - 1;
    D_80243AA0[0] = v;
    if ((s16)v <= 0) {
        D_80243AA4 = 0;
        D_80243A9E = 5;
        D_80243AA6 = D_80028788[0];
    }
}

s32 rand(void);

void stage7_anim_state5_step(void)
{
    u16 t;

    t = D_80243AA4 + 1;
    D_80243AA4 = t;
    if (!(t & 7)) {
        D_80243AA6 = D_80028788[(s16)t >> 3];
        if (D_80243AA6 == -1) {
            D_80243AA0[0] = (rand() & 3) + 5;
            D_80243AA4 = 0;
            D_80243A9E = 2;
            D_80243AA6 = D_80028758[0];
        }
    }
}

s32 rand(void);

void stage7_anim_state6_step(void)
{
    u16 n;

    n = D_80243AA4 + 1;
    D_80243AA4 = n;
    if ((n & 7) == 0) {
        D_80243AA6 = D_8002880C[(s16)n >> 3];
        if (D_80243AA6 == -1) {
            D_80243AA0[0] = (rand() & 3) + 1;
            D_80243AA4 = 0;
            D_80243A9E = 7;
            D_80243AA6 = D_800287A4[0];
        }
    }
}

s32 rand(void);

void stage7_anim_state9_step(void)
{
    s32 n;
    s16 v;

    n = D_80243AA4 + 1;
    D_80243AA4 = n;
    if ((n & 7) == 0) {
        v = D_80028820[(n << 16) >> 19];
        D_80243AA6 = v;
        if (v == -1) {
            D_80243AA0[0] = (rand() & 3) + 5;
            D_80243AA4 = 0;
            D_80243A9E = 2;
            D_80243AA6 = D_80028758[0];
        }
    }
}

s32 stage7_anim_disable_test(void);

void stage7_anim_init(void)
{
    s32 k = stage_id;
    s32 m = -1;

    D_80243A98 = m;
    D_80243A9A = m;
    if (k == 6)
        return;
    if (k < 7)
        return;
    if (k != 7)
        return;
    if (stage7_anim_disable_test() != 0) {
        D_80243A9C[0] = 0;
    } else {
        D_80243A9C[0] = 1;
        D_80243A9E = 0;
    }
}

s32 fighter_char_in_use_test(s32);
s32 slot_pair_code_in_use_test(s32);

s32 stage7_anim_disable_test(void)
{
    if (*(s16 *)D_8024356A == 7)
        return 0;
    if (fighter_char_in_use_test(0x14) != 0)
        return 1;
    if (slot_pair_code_in_use_test(0x17) != 0)
        return 1;
    return slot_pair_code_in_use_test(0x5D) != 0;
}

void SetPolyFT3_maybe(void *);
void SetPolyG3_maybe(void *);
void SetPolyGT3_maybe(void *);
void SetPolyF4_maybe(void *);
void SetPolyFT4_maybe(void *);
void SetPolyG4_maybe(void *);
void SetPolyGT4_maybe(void *);

void stage_cmd_prim_build(s32 *arg0)
{
    StageCmd *s;
    s32 n;
    u8 *r; /* p = typed view of r */

    s = D_80243AAC;
    switch ((u32)s->code) {
    case 0x24000507: {
        POLY_FT3 *p;
        u8 *base;
        s32 off;
        s32 c;
        n = 0;
        base = (u8 *)D_8034FBC0;
        c = 0x80;
        off = n;
        do {
            r = (u8 *)(off + (*arg0 * 4 + (s32)base));
            p = (POLY_FT3 *)r;
            SetPolyFT3_maybe(p);
            p->clut = STAGE_WORD(s->g[0]);
            p->tpage = STAGE_WORD(s->g[1]);
            p->u0 = D_80243AAC->g[0].a;
            p->v0 = D_80243AAC->g[0].b;
            p->u1 = D_80243AAC->g[1].a;
            p->v1 = D_80243AAC->g[1].b;
            p->u2 = D_80243AAC->g[2].a;
            p->v2 = D_80243AAC->g[2].b;
            p->r0 = c;
            p->g0 = c;
            p->b0 = c;
            n++;
            off += 0x1A90;
        } while (n < 2);
        *arg0 += 8;
        D_80243AAC = (StageCmd *)((u8 *)D_80243AAC + 0x18);
        break;
    }
    case 0x34000609: {
        POLY_GT3 *p;
        u8 *base;
        s32 off;
        s32 c;
        n = 0;
        base = (u8 *)D_8034FBC0;
        c = 0x80;
        off = n;
        do {
            r = (u8 *)(off + (*arg0 * 4 + (s32)base));
            p = (POLY_GT3 *)r;
            SetPolyGT3_maybe(p);
            p->clut = STAGE_WORD(s->g[0]);
            p->tpage = STAGE_WORD(s->g[1]);
            p->u0 = D_80243AAC->g[0].a;
            p->v0 = D_80243AAC->g[0].b;
            p->u1 = D_80243AAC->g[1].a;
            p->v1 = D_80243AAC->g[1].b;
            p->u2 = D_80243AAC->g[2].a;
            p->v2 = D_80243AAC->g[2].b;
            p->r0 = c;
            p->g0 = c;
            p->b0 = c;
            p->r1 = c;
            p->g1 = c;
            p->b1 = c;
            p->r2 = c;
            p->g2 = c;
            p->b2 = c;
            n++;
            off += 0x1A90;
        } while (n < 2);
        *arg0 += 0xA;
        D_80243AAC = (StageCmd *)((u8 *)D_80243AAC + 0x1C);
        break;
    }
    case 0x30000406: {
        POLY_G3 *p;
        u8 *base;
        s32 off;
        n = 0;
        base = (u8 *)D_8034FBC0;
        off = n;
        do {
            r = (u8 *)(off + (*arg0 * 4 + (s32)base));
            p = (POLY_G3 *)r;
            SetPolyG3_maybe(p);
            p->r0 = D_80243AAC->g[0].a;
            p->g0 = D_80243AAC->g[0].b;
            p->b0 = D_80243AAC->g[0].c;
            p->r1 = D_80243AAC->g[0].a;
            p->g1 = D_80243AAC->g[0].b;
            p->b1 = D_80243AAC->g[0].c;
            p->r2 = D_80243AAC->g[0].a;
            p->g2 = D_80243AAC->g[0].b;
            p->b2 = D_80243AAC->g[0].c;
            n++;
            off += 0x1A90;
        } while (n < 2);
        *arg0 += 7;
        D_80243AAC = (StageCmd *)((u8 *)D_80243AAC + 0x14);
        break;
    }
    case 0x28000405: {
        POLY_F4 *p;
        u8 *base;
        s32 off;
        n = 0;
        base = (u8 *)D_8034FBC0;
        off = n;
        do {
            r = (u8 *)(off + (*arg0 * 4 + (s32)base));
            p = (POLY_F4 *)r;
            SetPolyF4_maybe(p);
            p->r0 = D_80243AAC->g[0].a;
            p->g0 = D_80243AAC->g[0].b;
            p->b0 = D_80243AAC->g[0].c;
            n++;
            off += 0x1A90;
        } while (n < 2);
        *arg0 += 6;
        D_80243AAC = (StageCmd *)((u8 *)D_80243AAC + 0x14);
        break;
    }
    case 0x2C000709: {
        POLY_FT4 *p;
        u8 *base;
        s32 off;
        s32 c;
        n = 0;
        base = (u8 *)D_8034FBC0;
        c = 0x80;
        off = n;
        do {
            r = (u8 *)(off + (*arg0 * 4 + (s32)base));
            p = (POLY_FT4 *)r;
            SetPolyFT4_maybe(p);
            p->clut = STAGE_WORD(s->g[0]);
            p->tpage = STAGE_WORD(s->g[1]);
            p->u0 = D_80243AAC->g[0].a;
            p->v0 = D_80243AAC->g[0].b;
            p->u1 = D_80243AAC->g[1].a;
            p->v1 = D_80243AAC->g[1].b;
            p->u2 = D_80243AAC->g[2].a;
            p->v2 = D_80243AAC->g[2].b;
            p->u3 = D_80243AAC->g[3].a;
            p->v3 = D_80243AAC->g[3].b;
            p->r0 = c;
            p->g0 = c;
            p->b0 = c;
            n++;
            off += 0x1A90;
        } while (n < 2);
        *arg0 += 0xA;
        D_80243AAC = (StageCmd *)((u8 *)D_80243AAC + 0x20);
        break;
    }
    case 0x38000508: {
        POLY_G4 *p;
        u8 *base;
        s32 off;
        n = 0;
        base = (u8 *)D_8034FBC0;
        off = n;
        do {
            r = (u8 *)(off + (*arg0 * 4 + (s32)base));
            p = (POLY_G4 *)r;
            SetPolyG4_maybe(p);
            p->r0 = D_80243AAC->g[0].a;
            p->g0 = D_80243AAC->g[0].b;
            p->b0 = D_80243AAC->g[0].c;
            p->r1 = D_80243AAC->g[0].a;
            p->g1 = D_80243AAC->g[0].b;
            p->b1 = D_80243AAC->g[0].c;
            p->r2 = D_80243AAC->g[0].a;
            p->g2 = D_80243AAC->g[0].b;
            p->b2 = D_80243AAC->g[0].c;
            p->r3 = D_80243AAC->g[0].a;
            p->g3 = D_80243AAC->g[0].b;
            p->b3 = D_80243AAC->g[0].c;
            n++;
            off += 0x1A90;
        } while (n < 2);
        *arg0 += 9;
        D_80243AAC = (StageCmd *)((u8 *)D_80243AAC + 0x18);
        break;
    }
    case 0x3C00080C: {
        POLY_GT4 *p;
        u8 *base;
        s32 off;
        s32 c;
        n = 0;
        base = (u8 *)D_8034FBC0;
        c = 0x80;
        off = n;
        do {
            r = (u8 *)(off + (*arg0 * 4 + (s32)base));
            p = (POLY_GT4 *)r;
            SetPolyGT4_maybe(p);
            p->clut = STAGE_WORD(s->g[0]);
            p->tpage = STAGE_WORD(s->g[1]);
            p->u0 = D_80243AAC->g[0].a;
            p->v0 = D_80243AAC->g[0].b;
            p->u1 = D_80243AAC->g[1].a;
            p->v1 = D_80243AAC->g[1].b;
            p->u2 = D_80243AAC->g[2].a;
            p->v2 = D_80243AAC->g[2].b;
            p->u3 = D_80243AAC->g[3].a;
            p->v3 = D_80243AAC->g[3].b;
            p->r0 = c;
            p->g0 = c;
            p->b0 = c;
            p->r1 = c;
            p->g1 = c;
            p->b1 = c;
            p->r2 = c;
            p->g2 = c;
            p->b2 = c;
            p->r3 = c;
            p->g3 = c;
            p->b3 = c;
            n++;
            off += 0x1A90;
        } while (n < 2);
        *arg0 += 0xD;
        D_80243AAC = (StageCmd *)((u8 *)D_80243AAC + 0x24);
        break;
    }
    }
}

void stage_extra_tim_load(s32);
void stage_extra_models_build(s32, s32);

void stage_extra_scenery_load(void)
{
    s32 a;
    s32 b;

    if (stage_id != 3) {
        if (stage_id != 0xB)
            return;
        a = 0x15;
        b = 3;
    } else {
        a = 0x16;
        b = 1;
    }
    stage_extra_tim_load(a);
    stage_extra_models_build(a, b);
}

s32 archive_file_load(u32 dest, u32 archive, s32 idx);
void vram_tim_list_load(void *);

void stage_extra_tim_load(s32 arg0)
{
    archive_file_load(stage_file_b, arg0, 0);
    vram_tim_list_load(stage_file_b);
}

s32 archive_file_load(u32 dest, u32 archive, s32 idx);
void stage_model_prim_offset_set(s32 a, s32 b);
void stage_cmd_prim_build(s32 *p);

void stage_extra_models_build(s32 archive, s32 n)
{
    s32 off;
    s32 i;
    u8 *buf;
    u8 *v;
    s32 k;
    StageModelRec *r;

    off = 0;
    off = 0;
    D_80243AA8 = 0;
    for (i = 0; i < n; i++) {
        s32 tmp;
        s32 tmp2;
        r = &((StageModelRec *)D_803530E0)[i];
        buf = stage_file_b + off;
        archive_file_load((u32)buf, archive, i + 1);
        v = buf + 0xC;
        D_80243AAC = (StageCmd *)v;
        tmp = FIELD(buf, s32, 0xC);
        tmp2 = (s32)v + tmp;
        r->unk_008 = tmp2;
        tmp = FIELD(v, s32, 0x4);
        r->unk_00C = tmp;
        tmp2 = FIELD(buf, s32, 0x1C);
        v = v + tmp2;
        D_80243AAC = (StageCmd *)v;
        r->cmds = (s32)v;
        r->cmd_count = FIELD(buf, s32, 0x20);
        stage_model_prim_offset_set(i, D_80243AA8);
        for (k = 0; k < r->cmd_count; k++)
            stage_cmd_prim_build(&D_80243AA8);
        if (i == 0)
            off += 0x1F40;
        else
            off += 0x4B0;
    }
}
