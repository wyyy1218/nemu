#ifndef __WATCHPOINT_H__
#define __WATCHPOINT_H__

#include "common.h"

typedef struct watchpoint {
	int NO;
	struct watchpoint *next;
	uint32_t value;
	char exp[32];

	/* TODO: Add more members if necessary */


} WP;

WP* new_wp();

void free_wp(WP* wp);

bool test_change();

void info_w();

WP* search_watchpoint(int n);

#endif
