#include "nemu.h"

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <sys/types.h>
#include <regex.h>
#include <stdlib.h>
#include "monitor/elf.h"
enum {
	NOTYPE = 256,EQ,REGISTER,HEX,NUM,OR,AND,NEQ,MINUS,POINTER,VAR
	/* TODO: Add more token types */

};

static struct rule {
	char *regex;
	int token_type;
    int priority;
} rules[] = {

	/* TODO: Add more rules.
	 * Pay attention to the precedence level of different rules.
	 */
    {"[a-zA-Z][A-Za-z0-9_]*", VAR, 0},
    {"\\$[a-zA-z]+", REGISTER,0},
    {"\\b0[xX][0-9a-fA-F]+\\b", HEX,0},
    {"\\b[0-9]+\\b", NUM,0},
	{" +",	NOTYPE,0},				// spaces
    {"\\|\\|", OR,1},      
    {"\\&\\&", AND,2},
    {"==", EQ,3},						// equal
	{"!=", NEQ,3},
	{"\\+", '+',4},					// plus
	{"\\-", '-',4},                   // sub
    {"\\*", '*',5},                   // mul
    {"\\/", '/',5},                   // div
    {"\\!", '!',6},
	{"\\(", '(',7},
    {"\\)", ')',7},
};

#define NR_REGEX (sizeof(rules) / sizeof(rules[0]) )

static regex_t re[NR_REGEX];

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
	int i;
	char error_msg[128];
	int ret;

	for(i = 0; i < NR_REGEX; i ++) {
		ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
		if(ret != 0) {
			regerror(ret, &re[i], error_msg, 128);
			Assert(ret == 0, "regex compilation failed: %s\n%s", error_msg, rules[i].regex);
		}
	}
}

typedef struct token {
	int type;
	char str[32];
    int priority;
} Token;

Token tokens[32];
int nr_token;

static bool make_token(char *e) {
	int position = 0;
	int i;
	regmatch_t pmatch;
	
	nr_token = 0;

	while(e[position] != '\0') {
		/* Try all rules one by one. */
		for(i = 0; i < NR_REGEX; i ++) {
			if(regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
				char *substr_start = e + position;
				int substr_len = pmatch.rm_eo;

				//Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s", i, rules[i].regex, position, substr_len, substr_len, substr_start);
				//position += substr_len;

				/* TODO: Now a new token is recognized with rules[i]. Add codes
				 * to record the token in the array `tokens'. For certain types
				 * of tokens, some extra actions should be performed.
				 */
				switch(rules[i].token_type) {
					case 256:
					    break;
					case REGISTER: {
                        tokens[nr_token].type = rules[i].token_type;
                        tokens[nr_token].priority = rules[i].priority;
                        strncpy(tokens[nr_token].str, substr_start + 1, substr_len - 1);
                        tokens[nr_token].str[substr_len-1] = '\0';
                        nr_token ++;
                        break;
                    } 
                    default:{
                        tokens[nr_token].type = rules[i].token_type;
                        tokens[nr_token].priority = rules[i].priority;
                        strncpy(tokens[nr_token].str, substr_start, substr_len);
                        tokens[nr_token].str[substr_len] = '\0';
                        nr_token ++;
                        break;
                    } 
                }
                position += substr_len;
                break;
            }
		}

		if(i == NR_REGEX) {
			printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
			return false;
		}
	}

	return true; 

}

bool check_parentheses(int p, int q)
{
     if(tokens[p].type == '(' && tokens[q].type == ')'){
        int l = 0, r = 0;
        int i;
        for(i=p+1; i < q; i ++){
            if(tokens[i].type == '(') l ++;
            if(tokens[i].type == ')') r ++;
            if(r > l) return false;
        }
        
        return true;
    }
    
    else return false;
}

uint32_t dom_op(int p, int q){
    int domop = p;
    int min_priority = 10;
    int i;
    for(i = p; i <= q; i ++){
        if (tokens[i].type == NUM || tokens[i].type == HEX || tokens[i].type == REGISTER|| tokens[i].type == VAR)
                    continue;
        int count = 0;
        bool key = true;
        int j;
        for (j = i - 1; j >= p ;j --){
            if (tokens[j].type == '(' && !count){
                key = false;
                break;
            }if (tokens[j].type == '('){
                count --;
            }if (tokens[j].type == ')'){
                count ++;
            }
        }
            if (!key)continue;
            if (tokens[i].priority <= min_priority){
                min_priority = tokens[i].priority;
                domop = i;}
    }
    
    return domop;
}

uint32_t eval(int p, int q) {
    if (p > q) {
        Assert (p > q, "Wrong expression!\n"); 
        return 0;
    }else if (p == q) {
        uint32_t num = 0;
        if(tokens[p].type == NUM)
            sscanf(tokens[p].str, "%d", &num);
        else if (tokens[p].type == HEX)
            sscanf(tokens[p].str, "%x", &num);
        else if (tokens[p].type == REGISTER){
            if(strlen(tokens[p].str) == 3){
                int i;
                for(i = R_EAX; i <= R_EDI; i++){
                    if(strcmp(tokens[p].str, regsl[i]) == 0) {
                        num = reg_l(i);  
                        break;}
                }
                if( i > R_EDI && strcmp(tokens[p].str, "eip") == 0) num = cpu.eip;
                    else Assert(1,"Wrong expression!");
            }
            else if(strlen(tokens[p].str) == 2){
                int i;
                if(tokens[p].str[1] == 'x' || tokens[p].str[1] == 'i' || tokens[p].str[1] == 'p'){
                    for(i = R_AX; i <= R_DI; i ++){
                        if(strcmp(tokens[p].str, regsw[i]) == 0) {
                            num = reg_w(i);  
                            break;}
                        else Assert(1,"Wrong expression!");
                    }
                }
                else if(tokens[p].str[1] == 'h' || tokens[p].str[1] == 'l'){
                    for(i = R_AL; i <= R_BH; i ++){
                        if(strcmp(tokens[p].str, regsb[i]) == 0) {
                            num = reg_b(i);  
                            break;}
                        else Assert(1,"Wrong expression!");
                    }
                }
            }
        }
        else if (tokens[p].type == VAR) {
            bool success = false;
            num = getVariable(tokens[p].str, &success);
            if(!success) Assert(1, "wrong varibale");
        }

        else assert(1);
        
        return num;
    }else if (check_parentheses(p, q) == 1) {
        return eval(p + 1, q - 1);
    }else {
       uint32_t domop;
        domop = dom_op(p, q);
        if(domop == p || tokens[domop].type == MINUS || tokens[domop].type == POINTER
                || tokens[domop].type == '!'){
            int val;
            val = eval(p + 1, q);
            switch (tokens[domop].type) {
                case MINUS: return -val;
                case POINTER: return swaddr_read(val, 4);
                case '!': return !val;
                default: Assert(1, "Wrong expression!");
            }
        }
        uint32_t  val1 = eval(p, domop - 1);
        uint32_t  val2 = eval(domop + 1, q);

        switch (tokens[domop].type) {
            case '+':
                return val1 + val2;
            case '-':
                return val1 - val2;
            case '*':
                return val1 * val2;
            case '/':
                return val1 / val2;
            case OR:
                return val1 || val2;
            case AND:
                return val1 && val2;
			case EQ:
                return val1 == val2;
            case NEQ:
                return val1 != val2;
            default:
                 Assert(1, "Wrong expression!");
        }
    }
    return 0;
}

uint32_t expr(char *e, bool *success) {
	if(!make_token(e)) {
		*success = false;
		return 0;
	}
	 int i = 0;
    for (i = 0;i < nr_token; i ++) {
         if (tokens[i].type == '*' && 
                (i == 0 || 
                    (tokens[i - 1].type != NUM&& tokens[i - 1].type != HEX&& tokens[i - 1].type != REGISTER && tokens[i - 1].type != VAR  && tokens[i - 1].type !=')'))) {
               tokens[i].type = POINTER;
                tokens[i].priority = 6;
            }
        if (tokens[i].type == '-' && 
                (i == 0 || 
                    (tokens[i - 1].type != NUM&& tokens[i - 1].type != HEX&& tokens[i - 1].type != REGISTER && tokens[i - 1].type != VAR  && tokens[i - 1].type !=')'))) {
                tokens[i].type = MINUS;
                tokens[i].priority = 6;
            }
    }
    *success = true;
	//panic("please implement me")
	 return eval(0, nr_token - 1);
}





