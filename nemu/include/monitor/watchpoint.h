#ifndef __WATCHPOINT_H__
#define __WATCHPOINT_H__

#include "common.h"

typedef struct watchpoint {
	int NO;
	struct watchpoint *next;
	bool flag; 
    char expr[100];
    int new_value;
    int old_value;

	/* TODO: Add more members if necessary */


} WP;

#endif
