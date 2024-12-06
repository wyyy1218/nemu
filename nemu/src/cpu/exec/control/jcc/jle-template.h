#include "cpu/exec/template-start.h"

#define instr jle

static void do_execute() {
  DATA_TYPE_S imm = op_src->val;
  print_asm("jle: %x", cpu.eip + 1 + DATA_BYTE + imm);
  if (cpu.eflags.ZF == 1 || cpu.eflags.SF != cpu.eflags.OF){ //Jump if less or equal (ZF=1 (correction)or SF≠OF)
    cpu.eip += imm;
  }
}

make_instr_helper(i)

#include "cpu/exec/template-end.h"