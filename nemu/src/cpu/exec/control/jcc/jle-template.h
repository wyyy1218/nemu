#include "cpu/exec/template-start.h"

#define instr jle

static void do_execute(){
    int32_t dis = op_src->val;
    if(cpu.eflags.ZF == 1 || (cpu.eflags.SF != cpu.eflags.OF))
        cpu.eip += dis;
    print_asm("jle $0x%x",cpu.eip + 1 + DATA_BYTE);
}
make_instr_helper(si)

#include "cpu/exec/template-end.h"