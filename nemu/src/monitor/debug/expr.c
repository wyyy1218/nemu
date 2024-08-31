#include "nemu.h"

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <sys/types.h>
#include <regex.h>
#include <stdlib.h>

int max(int a,int b){
	if(a>b){
		return a;
	}else{
		return b;
	}
}
enum {
	NOTYPE = 256, 
	EQ=1,
	LB=2,
    RB=3,
	REGISTER = 4,
	HEX = 5,
	NUM = 6,
	OR = 7,
	AND = 8,
	NEQ =9,
    MINUS,
	POINTER,
	/* TODO: Add more token types */

};

static struct rule {
	char *regex;
	int token_type;
} rules[] = {

	/* TODO: Add more rules.
	 * Pay attention to the precedence level of different rules.
	 */

	{" +",	NOTYPE},				// spaces
	{"\\+", '+'},					// plus
	{"==", EQ},						// equal
	{"!=", NEQ},
	{"\\-", '-'},                   // sub
    {"\\*", '*'},                   // mul
    {"\\/", '/'},                   // div
	{"\\(", LB},
    {"\\)", RB},
	{"\\$[a-zA-z]+", REGISTER},
    {"\\b0[xX][0-9a-fA-F]+\\b", HEX},
    {"\\b[0-9]+\\b", NUM},
	{"\\|\\|", OR},      
    {"\\&\\&", AND},
    {"\\!", '!'},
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
				//char *substr_start = e + position;
				int substr_len = pmatch.rm_eo;

				//Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s", i, rules[i].regex, position, substr_len, substr_len, substr_start);
				position += substr_len;

				/* TODO: Now a new token is recognized with rules[i]. Add codes
				 * to record the token in the array `tokens'. For certain types
				 * of tokens, some extra actions should be performed.
				 */
                Token tmp_token;
				switch(rules[i].token_type) {
					case 256:
					    break;
					case '+':
					    tmp_token.type = '+';
                        tokens[nr_token ++] = tmp_token;
					    break;
					case '-':
					    tmp_token.type = '-';
                        tokens[nr_token ++] = tmp_token;
					    break;
					case '*':
					    tmp_token.type = '*';
                        tokens[nr_token ++] = tmp_token;
					    break;
					case '/':
					    tmp_token.type = '/';
                        tokens[nr_token ++] = tmp_token;
					    break;
					case '!':
					    tmp_token.type = '!';
                        tokens[nr_token ++] = tmp_token;
					    break;
					case 1:
                        tokens[nr_token].type = 1;
                        strcpy(tokens[nr_token].str, "==");
                        nr_token++;
                        break;
					case 2:
					    tmp_token.type = '(';
                        tokens[nr_token ++] = tmp_token;
					    break;
					case 3:
					    tmp_token.type = ')';
                        tokens[nr_token ++] = tmp_token;
					    break;
					case 4:  
                        tokens[nr_token].type = 4;
                        strncpy(tokens[nr_token].str, &e[position - substr_len], substr_len);
                        nr_token ++;
                        break;
                    case 5: 
                        tokens[nr_token].type = 5;
                        strncpy(tokens[nr_token].str, &e[position - substr_len], substr_len);
                        nr_token ++;
                        break;
                    case 6: 
                        tokens[nr_token].type = 6;
                        strncpy(tokens[nr_token].str, &e[position - substr_len], substr_len);
                        nr_token ++;
                        break;
					case 7:
                        tokens[nr_token].type = 7;
                        strcpy(tokens[nr_token].str, "||");
                        nr_token++;
                        break;
                    case 8:
                        tokens[nr_token].type = 8;
                        strcpy(tokens[nr_token].str, "&&");
                        nr_token++;
                        break;
					case 9:
                        tokens[nr_token].type = 9;
                        strcpy(tokens[nr_token].str, "!=");
                        nr_token++;
                    default:
                        printf("i = %d and No rules is com.\n", i);
                        break;
				}
                substr_len = nr_token;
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
    if(tokens[p].type != '('  || tokens[q].type != ')')
        return false;
    int l = p , r = q;
    while(l < r)
    {
        if(tokens[l].type == '('){
            if(tokens[r].type == ')')
            {
                l ++ , r --;
                continue;
            }

            else
                r --;
        }
        else if(tokens[l].type == ')')
            return false;
        else l ++;
    }
    return true;
}

uint32_t eval(int p, int q) {
    if (p > q) {
        assert(0);
        return -1;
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
                    if(strcmp(tokens[p].str, regsl[i]) == 0) {num = reg_l(i);  break;}
                }
                if( i > R_EDI && strcmp(tokens[p].str, "eip") == 0) num = cpu.eip;
                    else Assert(1, "No such register, you may check for your spellings");
            }
            else if(strlen(tokens[p].str) == 2){
                int i;
                if(tokens[p].str[1] == 'x' || tokens[p].str[1] == 'i' || tokens[p].str[1] == 'p'){
                    for(i = R_AX; i <= R_DI; i ++){
                        if(strcmp(tokens[p].str, regsw[i]) == 0) {num = reg_w(i);  break;}
                        else Assert(1, "No such register, you may check for your spellings");
                    }
                }
                else if(tokens[p].str[1] == 'h' || tokens[p].str[1] == 'l'){
                    for(i = R_AL; i <= R_BH; i ++){
                        if(strcmp(tokens[p].str, regsb[i]) == 0) {num = reg_b(i);  break;}
                        else Assert(1, "No such register, you may check for your spellings");
                    }
                }
            }
            else assert(1);
        }
        
        return num;
    }else if (check_parentheses(p, q) == true) {
        return eval(p + 1, q - 1);
    }else {
        int op = -1;
        bool flag = false;
        for(int i = p ; i <= q ; i ++)
        {
            if(tokens[i].type == '(')
            {
                while(tokens[i].type != ')')
                    i ++;
            }
			if(!flag && tokens[i].type == 7){
                flag = true;
                op = max(op,i);
            }

            if(!flag && tokens[i].type == 8){
				flag = true;
                op = max(op,i);
            }

            if(!flag && tokens[i].type == 9){
                flag = true;
                op = max(op,i);
            }
            if(!flag && tokens[i].type == 1){
                flag = true;
                op = max(op,i);
            }
            if(!flag && (tokens[i].type == '+' || tokens[i].type == '-')){
                flag = true;
                op = max(op, i);
            }
            if(!flag && (tokens[i].type == '*' || tokens[i].type == '/') ){
                op = max(op, i);
            }
        }

        int  op_type = tokens[op].type;

        uint32_t  val1 = eval(p, op - 1);
        uint32_t  val2 = eval(op + 1, q);

        switch (op_type) {
            case '+':
                return val1 + val2;
            case '-':
                return val1 - val2;
            case '*':
                return val1 * val2;
            case '/':
                if(val2 == 0){//printf("division can't zero;\n");
                    return 0;
                }
                return val1 / val2;
			case 1:
                return val1 == val2;
            case 9:
                return val1 != val2;
            case 7:
                return val1 || val2;
            case 8:
                return val1 && val2;
            default:
                printf("No Op type.");
                assert(0);
        }
    }
}

uint32_t expr(char *e, bool *success) {
	if(!make_token(e)) {
		*success = false;
		return 0;
	}
	int i, brack = 0;
	for (i = 0; i < nr_token ; i++) {
		if (tokens[i].type == '(') brack ++;
		if (tokens[i].type == ')') brack --;
		if (brack < 0) {
			*success = false;
			return 0;
		}
		if (tokens[i].type == '-' && (i == 0 || (tokens[i - 1].type != ')' && tokens[i - 1].type != NUM && tokens[i - 1].type != HEX&& tokens[i - 1].type != REGISTER))) {
			tokens[i].type = MINUS;
		}
		if (tokens[i].type == '*' && (i == 0 || (tokens[i - 1].type != ')' && tokens[i - 1].type != NUM && tokens[i - 1].type != HEX && tokens[i - 1].type != REGISTER))) {
			tokens[i].type = POINTER;
		}
	}
	if (brack != 0) {
		*success = false;
		return 0;
	}
	/* TODO: Insert codes to evaluate the expression. */
	//panic("please implement me");
	*success = true;
	 return eval(0, nr_token - 1);
}





