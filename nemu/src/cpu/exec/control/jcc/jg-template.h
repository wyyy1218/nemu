#include "cpu/exec/template-start.h"

#define instr jg
static void do_execute(){
    int32_t dis = op_src->val;
    if((cpu.eflags.OF == cpu.eflags.SF) && cpu.eflags.ZF == 0)
        cpu.eip += dis;
    print_asm("jg $0x%x",cpu.eip + 1 + DATA_BYTE);
}
make_instr_helper(si)

#include "cpu/exec/template-end.h"