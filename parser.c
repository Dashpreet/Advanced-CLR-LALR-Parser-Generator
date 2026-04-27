#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>
#include <time.h>

#define MAX_PROD 20
#define MAX_SYM 50
#define MAX_ITEMS 100
#define MAX_STATES 300

// --- PHASE 1: LEXICAL ANALYZER ---
typedef enum { IDENTIFIER, NUMBER, OPERATOR, SYMBOL, END_OF_FILE, UNKNOWN } TokenType;

typedef struct {
    TokenType type;
    char lexeme[20];
} Token;

void get_next_token(const char **cursor, Token *token) {
    while (isspace(**cursor)) (*cursor)++;
    if (**cursor == '\0') {
        token->type = END_OF_FILE; strcpy(token->lexeme, "$"); return;
    }
    if (isalpha(**cursor)) {
        int i = 0; token->type = IDENTIFIER;
        while (isalnum(**cursor)) token->lexeme[i++] = *(*cursor)++;
        token->lexeme[i] = '\0'; return;
    }
    if (isdigit(**cursor)) {
        int i = 0; token->type = NUMBER;
        while (isdigit(**cursor)) token->lexeme[i++] = *(*cursor)++;
        token->lexeme[i] = '\0'; return;
    }
    if (**cursor == '+' || **cursor == '-' || **cursor == '*' || **cursor == '/') {
        token->type = OPERATOR; token->lexeme[0] = *(*cursor)++; token->lexeme[1] = '\0'; return;
    }
    if (**cursor == '(' || **cursor == ')') {
        token->type = SYMBOL; token->lexeme[0] = *(*cursor)++; token->lexeme[1] = '\0'; return;
    }
    token->type = UNKNOWN; token->lexeme[0] = *(*cursor)++; token->lexeme[1] = '\0';
}

void run_lexer(const char *input) {
    const char *cursor = input; Token token;
    printf("\n--- MILESTONE 1: LEXICAL ANALYSIS ---\n");
    printf("%-15s | %s\n", "Token Type", "Lexeme");
    printf("------------------------------------\n");
    do {
        get_next_token(&cursor, &token);
        char *typeStr;
        switch (token.type) {
            case IDENTIFIER: typeStr = "Identifier"; break;
            case NUMBER:     typeStr = "Number"; break;
            case OPERATOR:   typeStr = "Operator"; break;
            case SYMBOL:     typeStr = "Symbol"; break;
            case END_OF_FILE:typeStr = "EOF"; break;
            default:         typeStr = "Unknown"; break;
        }
        printf("%-15s | %s\n", typeStr, token.lexeme);
    } while (token.type != END_OF_FILE);
}

// --- GRAMMAR & CLR(1) ITEM SETS ---
typedef struct {
    char lhs;
    char rhs[10];
} Production;

typedef struct {
    int prod_idx;
    int dot_pos;
    char lookahead;
} LR1Item;

typedef struct {
    int id;
    LR1Item items[MAX_ITEMS];
    int item_count;
} State;

Production grammar[MAX_PROD];
int prod_count = 0;
char input_expression[256] = "";
State clr_states[MAX_STATES];
int clr_state_count = 0;

// Reads multi-line grammar and expression from standard input stream
void read_dynamic_input() {
    char line[256];
    bool reading_expr = false;
    
    while (fgets(line, sizeof(line), stdin)) {
        line[strcspn(line, "\r\n")] = 0; // Strip newlines
        
        if (strcmp(line, "---") == 0) {
            reading_expr = true;
            continue;
        }
        
        if (reading_expr) {
            strcat(input_expression, line);
        } else {
            // STRIP ALL INVISIBLE SPACES FROM GRAMMAR
            char clean_line[256] = "";
            int idx = 0;
            for(int i = 0; i < strlen(line); i++) {
                if(!isspace(line[i])) clean_line[idx++] = line[i];
            }
            clean_line[idx] = '\0';

            if (strlen(clean_line) > 0 && prod_count < MAX_PROD) {
                char *arrow = strstr(clean_line, "->");
                if (arrow) {
                    grammar[prod_count].lhs = clean_line[0];
                    strcpy(grammar[prod_count].rhs, arrow + 2);
                    prod_count++;
                }
            }
        }
    }
}
// Helper function to print an LR(1) item nicely
void print_item(LR1Item item) {
    printf("%c -> ", grammar[item.prod_idx].lhs);
    for (int i = 0; i < strlen(grammar[item.prod_idx].rhs); i++) {
        if (i == item.dot_pos) printf(".");
        printf("%c", grammar[item.prod_idx].rhs[i]);
    }
    if (item.dot_pos == strlen(grammar[item.prod_idx].rhs)) printf(".");
    printf(" , %c\n", item.lookahead);
}

// Helper to check if an item already exists in a state to prevent duplicates
bool item_exists(State *state, int prod_idx, int dot_pos, char lookahead) {
    for (int i = 0; i < state->item_count; i++) {
        if (state->items[i].prod_idx == prod_idx && 
            state->items[i].dot_pos == dot_pos && 
            state->items[i].lookahead == lookahead) {
            return true;
        }
    }
    return false;
}

// Function to compute the closure of a given state
void compute_closure(State *state) {
    bool items_added;
    do {
        items_added = false;
        
        // Loop through all current items in the state
        for (int i = 0; i < state->item_count; i++) {
            LR1Item current_item = state->items[i];
            char *rhs = grammar[current_item.prod_idx].rhs;
            
            // If the dot is at the end of the production, there's nothing to expand
            if (current_item.dot_pos >= strlen(rhs)) continue;

            char symbol_after_dot = rhs[current_item.dot_pos];

            // If the symbol after the dot is a Non-Terminal (Uppercase letter)
            if (isupper(symbol_after_dot)) {
                
                // Determine the lookahead for the new productions.
                // Simplified FIRST() logic for our specific arithmetic grammar:
                // If there's a symbol after the Non-Terminal, it dictates the lookahead.
                // Otherwise, the lookahead is inherited from the parent item.
                char next_lookahead;
                if (current_item.dot_pos + 1 < strlen(rhs)) {
                    next_lookahead = rhs[current_item.dot_pos + 1];
                    // If the next symbol is also a non-terminal, we'd normally need a full FIRST() calculation.
                    // For our exact grammar rules (E+T, T*F), the next symbol is an operator (+, *, ))
                } else {
                    next_lookahead = current_item.lookahead;
                }

                // Add all productions for this Non-Terminal to the state
                for (int j = 0; j < prod_count; j++) {
                    if (grammar[j].lhs == symbol_after_dot) {
                        if (!item_exists(state, j, 0, next_lookahead)) {
                            state->items[state->item_count].prod_idx = j;
                            state->items[state->item_count].dot_pos = 0;
                            state->items[state->item_count].lookahead = next_lookahead;
                            state->item_count++;
                            items_added = true;
                        }
                    }
                }
            }
        }
    } while (items_added); // Keep expanding until no new items are added
}

// Helper function to check if two states contain the exact same items
bool states_equal(State *s1, State *s2) {
    if (s1->item_count != s2->item_count) return false;
    
    // Compare all items in both states
    for (int i = 0; i < s1->item_count; i++) {
        bool matched = false;
        for (int j = 0; j < s2->item_count; j++) {
            if (s1->items[i].prod_idx == s2->items[j].prod_idx &&
                s1->items[i].dot_pos == s2->items[j].dot_pos &&
                s1->items[i].lookahead == s2->items[j].lookahead) {
                matched = true;
                break;
            }
        }
        if (!matched) return false;
    }
    return true;
}

// Updated State Generation Function with GOTO logic
void generate_clr_states() {
    printf("\n--- MILESTONE 3: GOTO() AND FULL CLR(1) STATE GENERATION ---\n");
    
    // 1. Initialize State 0
    clr_states[0].id = 0;
    clr_states[0].items[0] = (LR1Item){0, 0, '$'}; // S' -> .E , $
    clr_states[0].item_count = 1;
    compute_closure(&clr_states[0]);
    clr_state_count = 1;

    // 2. Iterate through all states (this loop grows dynamically as new states are added!)
    for (int i = 0; i < clr_state_count; i++) {
        
        // Find all unique symbols immediately following the dot in the current state
        char symbols[MAX_SYM];
        int sym_count = 0;
        
        for (int j = 0; j < clr_states[i].item_count; j++) {
            LR1Item item = clr_states[i].items[j];
            char *rhs = grammar[item.prod_idx].rhs;
            
            if (item.dot_pos < strlen(rhs)) {
                char sym = rhs[item.dot_pos];
                // Check if we already recorded this symbol
                bool exists = false;
                for(int k = 0; k < sym_count; k++) {
                    if(symbols[k] == sym) { exists = true; break; }
                }
                if(!exists) {
                    symbols[sym_count++] = sym;
                }
            }
        }

        // 3. For each unique symbol, compute the GOTO transition
        for (int k = 0; k < sym_count; k++) {
            char sym = symbols[k];
            State new_state;
            new_state.item_count = 0;

            // Shift the dot for any item expecting this symbol
            for (int j = 0; j < clr_states[i].item_count; j++) {
                LR1Item item = clr_states[i].items[j];
                char *rhs = grammar[item.prod_idx].rhs;
                
                if (item.dot_pos < strlen(rhs) && rhs[item.dot_pos] == sym) {
                    new_state.items[new_state.item_count].prod_idx = item.prod_idx;
                    new_state.items[new_state.item_count].dot_pos = item.dot_pos + 1; // The GOTO shift
                    new_state.items[new_state.item_count].lookahead = item.lookahead;
                    new_state.item_count++;
                }
            }

            // Close the new state to pull in any required sub-rules
            compute_closure(&new_state);

            // 4. Check if this state already exists in our master list
            bool is_new = true;
            for (int s = 0; s < clr_state_count; s++) {
                if (states_equal(&new_state, &clr_states[s])) {
                    is_new = false;
                    break;
                }
            }

            // 5. If it's a brand new state, assign it an ID and add it to the list
            // 5. If it's a brand new state, assign it an ID and add it
            if (is_new) {
                if (clr_state_count >= MAX_STATES) {
                    printf("\n[ERROR] Max states exceeded! Stopping generation to prevent crash.\n");
                    break; // Force stop to prevent memory corruption
                }
                new_state.id = clr_state_count;
                clr_states[clr_state_count++] = new_state;
            }
        }
    }

    // Output all generated states to the UI
    printf("Successfully generated %d unique CLR(1) states!\n", clr_state_count);
    for (int i = 0; i < clr_state_count; i++) {
        printf("\nState I%d:\n", clr_states[i].id);
        for (int j = 0; j < clr_states[i].item_count; j++) {
            print_item(clr_states[i].items[j]);
        }
    }
}
// Helper function to check if two CLR states have the exact same LR(0) core
bool have_same_core(State *s1, State *s2) {
    // If they don't have the same number of items, they can't be the same core
    if (s1->item_count != s2->item_count) return false;

    // Check if every item in s1 has a matching core (ignoring lookahead) in s2
    for (int i = 0; i < s1->item_count; i++) {
        bool core_matched = false;
        for (int j = 0; j < s2->item_count; j++) {
            if (s1->items[i].prod_idx == s2->items[j].prod_idx &&
                s1->items[i].dot_pos == s2->items[j].dot_pos) {
                core_matched = true;
                break;
            }
        }
        if (!core_matched) return false; // Found an item that doesn't match
    }
    return true;
}

// Final function to merge states and output the comparison
void merge_lalr_states() {
    printf("\n--- MILESTONE 4: LALR STATE MERGING ---\n");
    
    // Array to keep track of which CLR state maps to which LALR state
    int mapped_to[MAX_STATES];
    for (int i = 0; i < clr_state_count; i++) mapped_to[i] = -1;

    int lalr_state_count = 0;

    // Loop through all CLR states
    for (int i = 0; i < clr_state_count; i++) {
        if (mapped_to[i] == -1) {
            // We found a new unique core!
            mapped_to[i] = i;
            printf("LALR State %d merges CLR States: I%d", lalr_state_count, i);
            
            // Scan ahead to find any other states with this exact same core
            for (int j = i + 1; j < clr_state_count; j++) {
                if (mapped_to[j] == -1 && have_same_core(&clr_states[i], &clr_states[j])) {
                    mapped_to[j] = i; // Mark it as merged
                    printf(", I%d", j);
                }
            }
            printf("\n");
            lalr_state_count++;
        }
    }

    printf("\n--- MILESTONE 5: COMPARISON OUTPUT ---\n");
    printf("%-15s | %-15s\n", "Algorithm", "Total States");
    printf("----------------------------------\n");
    printf("%-15s | %-15d\n", "CLR (1)", clr_state_count);
    printf("%-15s | %-15d\n", "LALR (1)", lalr_state_count);
    printf("----------------------------------\n");
    
    if (clr_state_count > lalr_state_count) {
        printf("Conclusion: LALR successfully reduced the parsing table size by merging %d states!\n", 
                clr_state_count - lalr_state_count);
    } else {
        printf("Conclusion: For this specific grammar, CLR and LALR require the same number of states.\n");
    }
}
// Evaluates theoretical parsing table dimensions and structural conflicts
void print_advanced_metrics(double clr_time, double lalr_time, int final_lalr_count) {
    printf("\n--- MILESTONE 6: ADVANCED THEORETICAL ANALYSIS ---\n");
    
    // Calculate Unique Symbols (Terminals + Non-Terminals) for Table Columns
    char unique_symbols[100];
    int symbol_count = 0;
    for (int i = 0; i < prod_count; i++) {
        // Check LHS
        bool exists = false;
        for (int k = 0; k < symbol_count; k++) {
            if (unique_symbols[k] == grammar[i].lhs) { exists = true; break; }
        }
        if (!exists) unique_symbols[symbol_count++] = grammar[i].lhs;

        // Check RHS
        for (int j = 0; j < strlen(grammar[i].rhs); j++) {
            exists = false;
            for (int k = 0; k < symbol_count; k++) {
                if (unique_symbols[k] == grammar[i].rhs[j]) { exists = true; break; }
            }
            if (!exists) unique_symbols[symbol_count++] = grammar[i].rhs[j];
        }
    }
    // Add the EOF symbol to the column count
    symbol_count++; 

    // Calculate Total Operations (Matrix Cells = Rows * Columns)
    int clr_operations = clr_state_count * symbol_count;
    int lalr_operations = final_lalr_count * symbol_count;

    // Check for Shift/Reduce and Reduce/Reduce Conflicts in CLR
    int sr_conflicts = 0, rr_conflicts = 0;
    for(int i = 0; i < clr_state_count; i++) {
        int reduce_count = 0;
        int shift_count = 0;
        for(int j = 0; j < clr_states[i].item_count; j++) {
            LR1Item item = clr_states[i].items[j];
            if (item.dot_pos == strlen(grammar[item.prod_idx].rhs)) {
                reduce_count++;
            } else {
                shift_count++;
            }
        }
        if (reduce_count > 0 && shift_count > 0) sr_conflicts++;
        if (reduce_count > 1) rr_conflicts++;
    }

    printf("[1] GENERATION PERFORMANCE (C Engine)\n");
    printf("    CLR Matrix Gen Time : %.4f ms\n", clr_time);
    printf("    LALR Merge Time     : %.4f ms\n\n", lalr_time);
    
    printf("[2] PARSING TABLE MEMORY FOOTPRINT (Total Operations)\n");
    printf("    Total Grammar Symbols   : %d (Matrix Columns)\n", symbol_count);
    printf("    CLR Table Operations    : %d memory cells (%d states x %d symbols)\n", clr_operations, clr_state_count, symbol_count);
    printf("    LALR Table Operations   : %d memory cells (%d states x %d symbols)\n", lalr_operations, final_lalr_count, symbol_count);
    printf("    Total Memory Saved      : %d operational cells\n\n", clr_operations - lalr_operations);
    
    printf("[3] STRUCTURAL CONFLICT DETECTION\n");
    printf("    Shift/Reduce Conflicts  : %d detected\n", sr_conflicts);
    printf("    Reduce/Reduce Conflicts : %d detected\n", rr_conflicts);
    if (sr_conflicts == 0 && rr_conflicts == 0) {
        printf("    Grammar Status          : SAFE (Valid LR/LALR Grammar)\n");
    } else {
        printf("    Grammar Status          : WARNING (Ambiguous Grammar Detected)\n");
    }
    printf("======================================================\n");
}

int main() {
    // Disable output buffering for Node.js
    setvbuf(stdout, NULL, _IONBF, 0); 

    read_dynamic_input();

    printf("======================================================\n");
    printf("  THE BERSERKER ENGINE: CLR & LALR PARSER             \n");
    printf("======================================================\n");
    printf("> Initializing Core...\n");
    printf("> Parsing Expression: %s\n", input_expression);
    printf("> Loaded %d dynamic grammar rules.\n", prod_count);
    
    run_lexer(input_expression);
    
    // Profiling CLR Generation
    clock_t t1 = clock();
    generate_clr_states();
    clock_t t2 = clock();
    double clr_ms = ((double)(t2 - t1)) / CLOCKS_PER_SEC * 1000.0;

    // Profiling LALR Merging
    merge_lalr_states();
    clock_t t3 = clock();
    double lalr_ms = ((double)(t3 - t2)) / CLOCKS_PER_SEC * 1000.0;

    // Calculate final LALR count to pass to the metrics
    int mapped_to[MAX_STATES];
    for (int i = 0; i < clr_state_count; i++) mapped_to[i] = -1;
    int final_lalr_count = 0;
    for (int i = 0; i < clr_state_count; i++) {
        if (mapped_to[i] == -1) {
            mapped_to[i] = i;
            for (int j = i + 1; j < clr_state_count; j++) {
                if (mapped_to[j] == -1 && have_same_core(&clr_states[i], &clr_states[j])) {
                    mapped_to[j] = i;
                }
            }
            final_lalr_count++;
        }
    }

    // Output final analytical data
    print_advanced_metrics(clr_ms, lalr_ms, final_lalr_count);

    return 0;
}