// Need this to use the getline C function on Linux. Works without this on MacOs. Not tested on Windows.
#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <math.h>
#include "token.h"
#include "queue.h"
#include "stack.h"


/** 
 * Utilities function to print the token queues
 */
void print_token(const void* e, void* user_param);
void print_queue(FILE* f, Queue* q);

/** 
 * Function to be written by students
 */

bool isSymbol(char c) {
    switch (c) {
        case '+': 
		case '-': 
		case '*': 
        case '/': 
		case '^': 
		case '(': 
        case ')': 
            return true;
        default: 
            return false;
    }
}

Queue* stringToTokenQueue(const char* expression) {
    Queue* queue = create_queue();
    const char* curpos = expression;

    while (*curpos != '\0') {
        // Sauter les espaces, tabulations et retours à la ligne
        while (*curpos == '\t' || *curpos == ' ' || *curpos == '\n') {
            curpos++;
        }
        //sécurité pour la fin de chaine
		if(*curpos == '\0')
			break;

		// Traiter les symboles
		if(isSymbol(*curpos)){
			Token* token = create_token_from_string(curpos, 1);
			queue = queue_push(queue, token);
			curpos++;
		}
		else{
			int count = 0;
            const char* start = curpos; // copier le debut du nombre
            
            // ni un espace ni un symbole ni la fin
            while (*curpos != '\0' && *curpos != ' ' && *curpos != '\t' && *curpos != '\n' && *curpos != '\r' && !isSymbol(*curpos)) {
                count++;
                curpos++;
            }
            
            // creation du token de taille count
            if (count > 0) {
                Token* token = create_token_from_string(start, count);
                queue = queue_push(queue, token);
            }
		}
    }
    return queue;
}

Queue* shuntingYard(Queue* infix){
	Queue* output_queue = create_queue();
	Stack* operator_stack = create_stack(queue_size(infix)); //taille de la stack = taille de la queue
	while(!queue_empty(infix)){
		Token* token = (Token*)queue_top(infix);
		infix = queue_pop(infix);
		if(token_is_number(token)){
			output_queue = queue_push(output_queue,token);
		}
		if(token_is_operator(token)){
			while(!stack_empty(operator_stack)){
				Token* top_token = (Token*)stack_top(operator_stack);

				if(token_is_operator(top_token)){
					int priority_top = token_operator_priority(top_token);
					int priority_current = token_operator_priority(token);
					bool is_left_associative = token_operator_leftAssociative(token);

					if((priority_top > priority_current) || (priority_top == priority_current && is_left_associative)){
						operator_stack = stack_pop(operator_stack);
						output_queue = queue_push(output_queue, top_token);
					}else{
						break; //condition pas remplie
					}
				}else{
					break;//le sommet n'est pas un opérateur
				}
			}
			operator_stack = stack_push(operator_stack, token);
		}
		
		if(token_is_parenthesis(token) && token_parenthesis(token)=='('){
			operator_stack = stack_push(operator_stack, token);
		}
		if(token_is_parenthesis(token) && token_parenthesis(token)==')'){
			while(!stack_empty(operator_stack)){
				Token* top = (Token*)stack_top(operator_stack);

				//si on trouve '(' on s'arrête
				if (token_is_parenthesis(top) && token_parenthesis(top) == '(') {
                    break;
                }
                output_queue = queue_push(output_queue, top);
                operator_stack = stack_pop(operator_stack);
			}
			// on retire la parenthèse '(' de la pile
            Token* left = (Token*)stack_top(operator_stack);
            operator_stack = stack_pop(operator_stack);
            
            // nettoyage memoire des parenthese
            delete_token(&left);
            delete_token(&token);
		}
	}
	//file vide, plus de token
	while(!stack_empty(operator_stack)){
        Token* top_token = (Token*)stack_top(operator_stack);
        operator_stack = stack_pop(operator_stack);
        output_queue = queue_push(output_queue, top_token);
    }

	delete_stack(&operator_stack); // On libère la structure de la pile

	return output_queue;
}

void computeExpressions(FILE* input) {
	size_t len = 0;
	char* str = NULL; 
	while(getline(&str,&len,input)!=-1){ // lecture des lignes
		if(strcmp(str," ") > 0){ //cas d'une chaine vide
			printf("Input	: %s", str);
			Queue* q = stringToTokenQueue(str);
			printf("Infix	: ");
			print_queue(stdout, q);
			printf("\n");
			printf("Postfix	: ");
			print_queue(stdout, shuntingYard(q));
			printf("\n\n");
			//free token (pour la question 3)
			while (!queue_empty(q)) {
                Token* t = (Token*)queue_top(q);
                q = queue_pop(q);
                delete_token(&t);
            }
			//free queue
			delete_queue(&q);
 		}
 	}
	free(str);
}

/** Main function for testing.
 * The main function expects one parameter that is the file where expressions to translate are
 * to be read.
 *
 * This file must contain a valid expression on each line
 *
 */
int main(int argc, char** argv){
	if (argc<2) {
		fprintf(stderr,"usage : %s filename\n", argv[0]);
		return 1;
	}
	
	FILE* input = fopen(argv[1], "r");

	if ( !input ) {
		perror(argv[1]);
		return 1;
	}

	computeExpressions(input);

	fclose(input);
	return 0;
}
 
void print_token(const void* e, void* user_param) {
	FILE* f = (FILE*)user_param;
	Token* t = (Token*)e;
	token_dump(f, t);
}

void print_queue(FILE* f, Queue* q) {
	fprintf(f, "(%d) --  ", queue_size(q));
	queue_map(q, print_token, f);
}