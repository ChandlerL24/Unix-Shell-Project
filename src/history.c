#include "history.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *HISTORY_FILE_PATH = "./data/.msh_history";

history_t *alloc_history(int max_history) {
    history_t *hist = (history_t *)malloc(sizeof(history_t));
    if (hist == NULL) return NULL;
    
    hist->max_history = max_history;
    hist->next = 0;
    
    //Allocates array of strings
    hist->lines = (char **)malloc(max_history * sizeof(char *));
    if (hist->lines == NULL) {
        free(hist);
        return NULL;
    }
    
    //Initializes to NULL
    for (int i = 0; i < max_history; i++) {
        hist->lines[i] = NULL;
    }
    
    //Loads from file
    FILE *f = fopen(HISTORY_FILE_PATH, "r");
    if (f != NULL) {
        char buffer[1024];
        while (fgets(buffer, sizeof(buffer), f) && hist->next < max_history) {
            //Removes newline
            size_t len = strlen(buffer);
            if (len > 0 && buffer[len-1] == '\n') {
                buffer[len-1] = '\0';
            }
            
            hist->lines[hist->next] = (char *)malloc((strlen(buffer) + 1) * sizeof(char));
            strcpy(hist->lines[hist->next], buffer);
            hist->next++;
        }
        fclose(f);
    }
    
    return hist;
}

void add_line_history(history_t *history, const char *cmd_line) {
    if (history == NULL || cmd_line == NULL) return;
    if (strlen(cmd_line) == 0) return;
    if (strcmp(cmd_line, "exit") == 0) return;
    if (cmd_line[0] == '!') return; 
    
    //If full, shift everything left
    if (history->next == history->max_history) {
        free(history->lines[0]);
        for (int i = 0; i < history->max_history - 1; i++) {
            history->lines[i] = history->lines[i + 1];
        }
        history->next--;
    }
    
    //Adds new line
    history->lines[history->next] = (char *)malloc((strlen(cmd_line) + 1) * sizeof(char));
    strcpy(history->lines[history->next], cmd_line);
    history->next++;
}

void print_history(history_t *history) {
    for(int i = 1; i <= history->next; i++) {
        printf("%5d\t%s\n",i,history->lines[i-1]);
    }
}

char *find_line_history(history_t *history, int index) {
    if (history == NULL) return NULL;
    if (index < 1 || index > history->max_history) return NULL;
    if (index > history->next) return NULL;
    
    return history->lines[index - 1];
}

void free_history(history_t *history) {
    if (history == NULL) return;
    
    //Save to a file
    FILE *f = fopen(HISTORY_FILE_PATH, "w");
    if (f != NULL) {
        for (int i = 0; i < history->next; i++) {
            fprintf(f, "%s\n", history->lines[i]);
        }
        fclose(f);
    }
    
    //Frees the memory
    for (int i = 0; i < history->max_history; i++) {
        if (history->lines[i] != NULL) {
            free(history->lines[i]);
        }
    }
    free(history->lines);
    free(history);
}