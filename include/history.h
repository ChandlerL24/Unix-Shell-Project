#ifndef _HISTORY_H_
#define _HISTORY_H_

extern const char *HISTORY_FILE_PATH;

//Represents the state of the history of the shell
typedef struct history {
    char **lines;
    int max_history;
    int next;
}history_t;

/**
 * alloc_history: Allocates and initializes history state
 * 
 * max_history: Maximum number of history lines to store
 * 
 * Returns: Allocated history structure with loaded history from file
 */
history_t *alloc_history(int max_history);

/**
 * add_line_history: Adds a command line to history
 * 
 * history: The history state
 * cmd_line: The command line to add
 */
void add_line_history(history_t *history, const char *cmd_line);

/**
 * print_history: Prints all history lines
 * 
 * history: The history state
 */
void print_history(history_t *history);

/**
 * find_line_history: Finds a history line by index
 * 
 * history: The history state
 * index: The line number (1-indexed)
 * 
 * Returns: The command line or NULL if not found
 */
char *find_line_history(history_t *history, int index);

/**
 * free_history: Frees history and saves to file
 * 
 * history: The history state
 */
void free_history(history_t *history);

#endif