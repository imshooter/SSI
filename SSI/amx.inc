#if defined _INC_SSI_AMX
    #endinput
#endif
#define _INC_SSI_AMX

#include <SSI\version>

/**
 * Access to the memory of the script beyond its data, for the libraries that
 * read or write code at run time: the code as the server relocated it, and the
 * header with its table of publics. Nothing here is meant to be called by a
 * script.
 *
 * A data address is what Pawn uses, counted from the start of the data. A code
 * address counts from the start of the code, as `__addressof` gives it and as
 * the table of publics stores it. A base offset counts from the start of the
 * header, as the header stores its tables and the names of the publics.
 *
 * `SSI@amxOpcode` holds the cell that the server stores for each opcode, read
 * from a sample of every opcode. SA-MP turns the `sysreq.c` of a call to a
 * native into `sysreq.d` once it ran, which open.mp never does, so that one is
 * read from a call that ran. A call or a jump stores the code address of
 * its target plus `SSI@amxDelta`. Adding `SSI@amxCode` to a code address gives
 * its data address, and adding `SSI@amxBase` to a base offset does the same.
 *
 * `SSI@amxPublics` is the data address of the table of publics, which holds
 * `SSI@amxPublicCount` entries of `SSI@amxPublicSize` bytes: the code address
 * of the public, then the base offset of its name.
 *
 * `SSI_OP_*` are the opcodes as `amx.h` numbers them, the index of
 * `SSI@amxOpcode` and of `SSI@amxOperands`.
 */

/**
 * # Header
 */

#define SSI_AMX_ERR_INVSTATE (13)

enum {
    SSI_OP_NONE = 0,
    SSI_OP_LOAD_PRI,
    SSI_OP_LOAD_ALT,
    SSI_OP_LOAD_S_PRI,
    SSI_OP_LOAD_S_ALT,
    SSI_OP_LREF_PRI,
    SSI_OP_LREF_ALT,
    SSI_OP_LREF_S_PRI,
    SSI_OP_LREF_S_ALT,
    SSI_OP_LOAD_I,
    SSI_OP_LODB_I,
    SSI_OP_CONST_PRI,
    SSI_OP_CONST_ALT,
    SSI_OP_ADDR_PRI,
    SSI_OP_ADDR_ALT,
    SSI_OP_STOR_PRI,
    SSI_OP_STOR_ALT,
    SSI_OP_STOR_S_PRI,
    SSI_OP_STOR_S_ALT,
    SSI_OP_SREF_PRI,
    SSI_OP_SREF_ALT,
    SSI_OP_SREF_S_PRI,
    SSI_OP_SREF_S_ALT,
    SSI_OP_STOR_I,
    SSI_OP_STRB_I,
    SSI_OP_LIDX,
    SSI_OP_LIDX_B,
    SSI_OP_IDXADDR,
    SSI_OP_IDXADDR_B,
    SSI_OP_ALIGN_PRI,
    SSI_OP_ALIGN_ALT,
    SSI_OP_LCTRL,
    SSI_OP_SCTRL,
    SSI_OP_MOVE_PRI,
    SSI_OP_MOVE_ALT,
    SSI_OP_XCHG,
    SSI_OP_PUSH_PRI,
    SSI_OP_PUSH_ALT,
    SSI_OP_PUSH_R,
    SSI_OP_PUSH_C,
    SSI_OP_PUSH,
    SSI_OP_PUSH_S,
    SSI_OP_POP_PRI,
    SSI_OP_POP_ALT,
    SSI_OP_STACK,
    SSI_OP_HEAP,
    SSI_OP_PROC,
    SSI_OP_RET,
    SSI_OP_RETN,
    SSI_OP_CALL,
    SSI_OP_CALL_PRI,
    SSI_OP_JUMP,
    SSI_OP_JREL,
    SSI_OP_JZER,
    SSI_OP_JNZ,
    SSI_OP_JEQ,
    SSI_OP_JNEQ,
    SSI_OP_JLESS,
    SSI_OP_JLEQ,
    SSI_OP_JGRTR,
    SSI_OP_JGEQ,
    SSI_OP_JSLESS,
    SSI_OP_JSLEQ,
    SSI_OP_JSGRTR,
    SSI_OP_JSGEQ,
    SSI_OP_SHL,
    SSI_OP_SHR,
    SSI_OP_SSHR,
    SSI_OP_SHL_C_PRI,
    SSI_OP_SHL_C_ALT,
    SSI_OP_SHR_C_PRI,
    SSI_OP_SHR_C_ALT,
    SSI_OP_SMUL,
    SSI_OP_SDIV,
    SSI_OP_SDIV_ALT,
    SSI_OP_UMUL,
    SSI_OP_UDIV,
    SSI_OP_UDIV_ALT,
    SSI_OP_ADD,
    SSI_OP_SUB,
    SSI_OP_SUB_ALT,
    SSI_OP_AND,
    SSI_OP_OR,
    SSI_OP_XOR,
    SSI_OP_NOT,
    SSI_OP_NEG,
    SSI_OP_INVERT,
    SSI_OP_ADD_C,
    SSI_OP_SMUL_C,
    SSI_OP_ZERO_PRI,
    SSI_OP_ZERO_ALT,
    SSI_OP_ZERO,
    SSI_OP_ZERO_S,
    SSI_OP_SIGN_PRI,
    SSI_OP_SIGN_ALT,
    SSI_OP_EQ,
    SSI_OP_NEQ,
    SSI_OP_LESS,
    SSI_OP_LEQ,
    SSI_OP_GRTR,
    SSI_OP_GEQ,
    SSI_OP_SLESS,
    SSI_OP_SLEQ,
    SSI_OP_SGRTR,
    SSI_OP_SGEQ,
    SSI_OP_EQ_C_PRI,
    SSI_OP_EQ_C_ALT,
    SSI_OP_INC_PRI,
    SSI_OP_INC_ALT,
    SSI_OP_INC,
    SSI_OP_INC_S,
    SSI_OP_INC_I,
    SSI_OP_DEC_PRI,
    SSI_OP_DEC_ALT,
    SSI_OP_DEC,
    SSI_OP_DEC_S,
    SSI_OP_DEC_I,
    SSI_OP_MOVS,
    SSI_OP_CMPS,
    SSI_OP_FILL,
    SSI_OP_HALT,
    SSI_OP_BOUNDS,
    SSI_OP_SYSREQ_PRI,
    SSI_OP_SYSREQ_C,
    SSI_OP_FILE,
    SSI_OP_LINE,
    SSI_OP_SYMBOL,
    SSI_OP_SRANGE,
    SSI_OP_JUMP_PRI,
    SSI_OP_SWITCH,
    SSI_OP_CASETBL,
    SSI_OP_SWAP_PRI,
    SSI_OP_SWAP_ALT,
    SSI_OP_PUSH_ADR,
    SSI_OP_NOP,
    SSI_OP_SYSREQ_D,
    SSI_OP_SYMTAG,
    SSI_OP_BREAK
};

stock
    SSI@amxOpcode[160],
    SSI@amxCode,
    SSI@amxBase,
    SSI@amxDelta,
    SSI@amxPublics,
    SSI@amxPublicSize,
    SSI@amxPublicCount,
    bool:SSI@amxReady
;

static stock
    SSI@amxPointer,
    SSI@amxSample
;

stock const SSI@amxOperands[160] = {
    0,  1,  1,  1,  1,  1,  1,  1,  1,  0,  1,  1,  1,  1,  1,  1,
    1,  1,  1,  1,  1,  1,  1,  0,  1,  0,  1,  0,  1,  1,  1,  1,
    1,  0,  0,  0,  0,  0, -1,  1,  1,  1,  0,  0,  1,  1,  0,  0,
    0,  1,  0,  1, -1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,
    1,  0,  0,  0,  1,  1,  1,  1,  0,  0,  0,  0,  0,  0,  0,  0,
    0,  0,  0,  0,  0,  0,  0,  1,  1,  0,  0,  1,  1,  0,  0,  0,
    0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  0,  0,  1,  1,  0,
    0,  0,  1,  1,  0,  1,  1,  1,  1,  1,  0,  1, -1, -1, -1, -1,
    0, -1, -1,  0,  0,  1,  0,  1, -1,  0, -1, -1, -1, -1, -1, -1,
   -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
};

static stock const SSI@amxSampled[] = {
     11,   1,   2,   3,   4,   5,   6,   7,   8,   9,  10,  11,  12,  13,  14,  15,  16,  17,  18, 19, 20, 21, 22, 23, 24, 25,
     26,  27,  28,  29,  30,  31,  32,  33,  34,  35,  36,  37,  39,  40,  41,  42,  43,  44,  45, 46, 47, 48, 49, 50,
     51,  53,  54,  55,  56,  57,  58,  59,  60,  61,  62,  63,  64,  65,  66,  67,  68,  69,  70, 71, 72, 73, 74, 75,
     76,  77,  78,  79,  80,  81,  82,  83,  84,  85,  86,  87,  88,  89,  90,  91,  92,  93,  94, 95, 96, 97, 98, 99,
    100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118,
    119, 120, 121, 122, 123, 128, 131, 132, 133, 134, 137
};

/**
 * # Internal
 */

stock SSI@Amx_Sample() {
    __emit(
        const.pri 0x5AFE5AFE,
        load.pri SSI@amxSample,
        load.alt SSI@amxSample,
        load.s.pri 4,
        load.s.alt 4,
        lref.pri SSI@amxSample,
        lref.alt SSI@amxSample,
        lref.s.pri 4,
        lref.s.alt 4,
        load.i,
        lodb.i 4,
        const.pri 4,
        const.alt 4,
        addr.pri 4,
        addr.alt 4,
        stor.pri SSI@amxSample,
        stor.alt SSI@amxSample,
        stor.s.pri 4,
        stor.s.alt 4,
        sref.pri SSI@amxSample,
        sref.alt SSI@amxSample,
        sref.s.pri 4,
        sref.s.alt 4,
        stor.i,
        strb.i 4,
        lidx,
        lidx.b 1,
        idxaddr,
        idxaddr.b 1,
        align.pri 1,
        align.alt 1,
        lctrl 4,
        sctrl 4,
        move.pri,
        move.alt,
        xchg,
        push.pri,
        push.alt,
        push.c 4,
        push SSI@amxSample,
        push.s 4,
        pop.pri,
        pop.alt,
        stack 4,
        heap 4,
        proc,
        ret,
        retn,
        call SSI@Amx_Sample,
        call.pri,
        jump amx_sample,
        jzer amx_sample,
        jnz amx_sample,
        jeq amx_sample,
        jneq amx_sample,
        jless amx_sample,
        jleq amx_sample,
        jgrtr amx_sample,
        jgeq amx_sample,
        jsless amx_sample,
        jsleq amx_sample,
        jsgrtr amx_sample,
        jsgeq amx_sample,
        shl,
        shr,
        sshr,
        shl.c.pri 1,
        shl.c.alt 1,
        shr.c.pri 1,
        shr.c.alt 1,
        smul,
        sdiv,
        sdiv.alt,
        umul,
        udiv,
        udiv.alt,
        add,
        sub,
        sub.alt,
        and,
        or,
        xor,
        not,
        neg,
        invert,
        add.c 4,
        smul.c 4,
        zero.pri,
        zero.alt,
        zero SSI@amxSample,
        zero.s 4,
        sign.pri,
        sign.alt,
        eq,
        neq,
        less,
        leq,
        grtr,
        geq,
        sless,
        sleq,
        sgrtr,
        sgeq,
        eq.c.pri 4,
        eq.c.alt 4,
        inc.pri,
        inc.alt,
        inc SSI@amxSample,
        inc.s 4,
        inc.i,
        dec.pri,
        dec.alt,
        dec SSI@amxSample,
        dec.s 4,
        dec.i,
        movs 4,
        cmps 4,
        fill 4,
        halt 4,
        bounds 4,
        sysreq.pri,
        sysreq.c printf,
        jump.pri,
        swap.pri,
        swap.alt,
        push.adr 4,
        nop,
        break
    );

amx_sample:
    return 0;
}

static stock SSI_AmxNativeInternal() {
    return numargs();
}

stock SSI@Amx_Read(address) {
    SSI@amxPointer = address;

    __emit(
        lref.pri SSI@amxPointer,
        retn
    );

    return 0;
}

stock SSI@Amx_Write(address, value) {
    SSI@amxPointer = address;

    __emit(
        load.s.pri value,
        sref.pri SSI@amxPointer
    );
}

stock SSI@Amx_ReadByte(address) {
    return (SSI@Amx_Read(address & ~3) >>> ((address & 3) * 8)) & 0xFF;
}

stock SSI@Amx_WriteByte(address, value) {
    new const
        shift = (address & 3) * 8,
        cell  = SSI@Amx_Read(address & ~3)
    ;

    SSI@Amx_Write(address & ~3, (cell & ~(0xFF << shift)) | ((value & 0xFF) << shift));
}

stock SSI@Amx_Address(const array[]) {
    __emit(
        load.s.pri array,
        retn
    );

    return 0;
}

stock SSI@Amx_Entry(address) {
    new
        cell
    ;

    while ((cell = SSI@Amx_Read(address + SSI@amxCode)) == SSI@amxOpcode[SSI_OP_PROC] || cell == SSI@amxOpcode[SSI_OP_BREAK]) {
        address += 4;
    }

    return address;
}

stock SSI@Amx_Opcode(cell) {
    if (0 <= cell < sizeof SSI@amxOpcode && SSI@amxOpcode[cell] == cell) {
        return cell;
    }

    for (new opcode; opcode != sizeof SSI@amxOpcode; ++opcode) {
        if (SSI@amxOpcode[opcode] == cell) {
            return opcode;
        }
    }

    return -1;
}

stock SSI@Amx_Operand(address, opcode) {
    new
        found
    ;

    while ((found = SSI@Amx_Opcode(SSI@Amx_Read(address + SSI@amxCode))) != opcode) {
        if (found == -1) {
            return 0;
        }

        address += 4 + SSI@amxOperands[found] * 4;
    }

    return address + 4 + SSI@amxCode;
}

stock SSI@Amx_Header(offset) {
    return SSI@Amx_Read(SSI@amxBase + offset);
}

stock SSI@Amx_Public(index) {
    return SSI@amxPublics + index * SSI@amxPublicSize;
}

stock SSI@Amx_PublicName(index) {
    return SSI@amxBase + SSI@Amx_Read(SSI@Amx_Public(index) + 4);
}

stock bool:SSI@Amx_StartsWith(name, const prefix[]) {
    for (new i; prefix[i] != EOS; ++i) {
        if (SSI@Amx_ReadByte(name + i) != prefix[i]) {
            return false;
        }
    }

    return true;
}

stock bool:SSI@Amx_Ready() {
    if (SSI@amxReady) {
        return true;
    }

    __emit(
        lctrl 0,
        move.alt,
        lctrl 1,
        xchg,
        sub,
        stor.pri SSI@amxCode,
        lctrl 1,
        neg,
        stor.pri SSI@amxBase
    );

    new const
        publics = SSI@Amx_Header(32)
    ;

    SSI@amxPublics     = SSI@amxBase + publics;
    SSI@amxPublicSize  = (SSI@Amx_Header(8) >>> 16) & 0xFFFF;
    SSI@amxPublicCount = (SSI@Amx_Header(36) - publics) / SSI@amxPublicSize;

    for (new i; i != sizeof SSI@amxOpcode; ++i) {
        SSI@amxOpcode[i] = -1;
    }

    new const
        start = __addressof(SSI@Amx_Sample)
    ;

    new
        address = start + SSI@amxCode
    ;

    while (SSI@Amx_Read(address + 4) != 0x5AFE5AFE) {
        address += 4;

        if (address == start + SSI@amxCode + 64) {
            return false;
        }
    }

    for (new i; i != sizeof SSI@amxSampled; ++i) {
        new const
            opcode = SSI@amxSampled[i]
        ;

        if (opcode == SSI_OP_CALL) {
            SSI@amxDelta = SSI@Amx_Read(address + 4) - start;
        }

        SSI@amxOpcode[opcode] = SSI@Amx_Read(address);
        address += 4 + SSI@amxOperands[opcode] * 4;
    }

    if (SSI@amxOpcode[SSI_OP_PROC] != SSI@Amx_Read(start + SSI@amxCode)) {
        return false;
    }

    SSI_AmxNativeInternal();

    new const
        called = SSI@Amx_Read(SSI@Amx_Operand(__addressof(SSI_AmxNativeInternal), SSI_OP_PUSH_C) + 4)
    ;

    if (called != SSI@amxOpcode[SSI_OP_SYSREQ_C]) {
        SSI@amxOpcode[SSI_OP_SYSREQ_D] = called;
    }

    SSI@amxReady = true;

    return true;
}
