#include "monitor/watchpoint.h"
#include "monitor/expr.h"
#include "nemu.h"
#include "cpu/reg.h"

#define NR_WP 32

static WP wp_pool[NR_WP];
static WP *head, *free_;

void init_wp_pool() {
	int i;
	for(i = 0; i < NR_WP; i ++) {
		wp_pool[i].NO = i;
		wp_pool[i].next = &wp_pool[i + 1];
	}
	wp_pool[NR_WP - 1].next = NULL;

	head = NULL;
	free_ = wp_pool;
}

WP* new_wp() {
    if (free_ == NULL) {
        printf("No more watch points!\n");
        return NULL;
    }
    
    WP* newnode = free_;
    free_ = free_->next;
    newnode->next = head;
    head = newnode;
    return newnode;
}

void free_wp(WP* wp) {
    if (wp == NULL) {
        printf("No such watch point!\n");
        return;
    }
    WP** current = &head;
    while (*current) {
        if (*current == wp) {
            *current = wp->next; // Bypass the node to be freed
            wp->next = free_;
            free_ = wp;
            return;
        }
        current = &((*current)->next);
    }
    printf("The watch point is not in use.\n");
}

void info_w() {
    WP* p = head;
    if (p == NULL) {
        printf("No watch points now!\n");
    } else {
        while (p != NULL) {
            printf("Watchpoint %d: %s = %d = 0x%08x\n", p->NO, p->exp, p->value, p->value);
            p = p->next;
        }
    }
}

WP* find_target(int n) {
    if (n < 0 || n >= NR_WP) {
        printf("No such watchpoint!\n");
        return NULL;
    }
    WP* p = head;
    while (p != NULL) {
        if (p->NO == n) {
            return p; 
        }
        p = p->next;
    }
    printf("No such watchpoint\n");
    return NULL;
}

bool test_change() {
    bool changed = false;
    WP* p = head;
    while (p != NULL) {
        bool success = true;
        uint32_t res = expr(p->exp, &success);
        if (res != p->value) {
            changed = true;
            printf("Watchpoint %d at address 0x%08x, expr = %s\n", p->NO, cpu.eip, p->exp);
            printf("Old value = 0x%08x\n", p->value);
            printf("New value = 0x%08x\n", res);
        }
        p = p->next;
    }
    return changed;
}

/* TODO: Implement the functionality of watchpoint */