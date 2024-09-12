#include "cpu/exec/helper.h"


#define DATA_BYTE 2
#include "return-template.h"
#undef DATA_BYTE

#define DATA_BYTE 4
#include "return-template.h"
#undef DATA_BYTE



make_helper_v(ret_near)
make_helper_v(ret_i)