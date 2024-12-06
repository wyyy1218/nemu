#include "cpu/exec/template-start.h"

#define instr jbe

static void do_execute() {
	DATA_TYPE_S imm = op_src->val;
    if (cpu.eflags.CF == 1 || cpu.eflags.ZF == 1) { //if below or (CF=1 or ZF=1)
        cpu.eip += imm;
		print_asm("jbe\t%x", cpu.eip + 1 + DATA_BYTE + imm);
	}
}


make_instr_helper(i)

#include "cpu/exec/template-end.h"