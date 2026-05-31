#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../include/shell.h"

void print_usage() {
    printf("usage: msh [-s NUMBER] [-j NUMBER] [-l NUMBER]\n");
}

int main(int argc, char *argv[]) {
    int max_history = 0;  
    int max_jobs = 0;
    int max_line = 0;
    int opt;
    
    //Parses command line arguments
    while ((opt = getopt(argc, argv, "s:j:l:")) != -1) {
        int value;
        switch (opt) {
            case 's':
                if (sscanf(optarg, "%d", &value) != 1 || value <= 0) {
                    print_usage();
                    return 1;
                }
                max_history = value;
                break;
            case 'j':
                if (sscanf(optarg, "%d", &value) != 1 || value <= 0) {
                    print_usage();
                    return 1;
                }
                max_jobs = value;
                break;
            case 'l':
                if (sscanf(optarg, "%d", &value) != 1 || value <= 0) {
                    print_usage();
                    return 1;
                }
                max_line = value;
                break;
            default:
                print_usage();
                return 1;
        }
    }
    
    //Checks for extra arguments
    if (optind < argc) {
        print_usage();
        return 1;
    }
    
    //Allocates and initialize the shell
    shell = alloc_shell(max_jobs, max_line, max_history);
    if (shell == NULL) {
        fprintf(stderr, "error: failed to allocate shell\n");
        return 1;
    }
    
    char *line = NULL;
    size_t len = 0;
    ssize_t nRead;
    
    printf("msh> ");
    fflush(stdout);  //Prompt is displayed
    
    while ((nRead = getline(&line, &len, stdin)) != -1) {
        //Removes newline character if present
        if (nRead > 0 && line[nRead - 1] == '\n') {
            line[nRead - 1] = '\0';
        }
        
        if (strcmp(line, "exit") == 0) {
            free(line);
            line = NULL;
            break;
        }
        
        //Evaluates the command line
        int should_exit = evaluate(shell, line);
        
        //This frees the line after use
        free(line);
        line = NULL;
        
        //Checks if we need to exit
        if (should_exit != 0) {
            break;
        }
        
        //Prints the prompt for next command
        printf("msh> ");
        fflush(stdout);
    }
    
        // Cleans up if line is still allocated 
    if (line != NULL) {
        free(line);
    }

    // Wait for all background jobs to complete before exiting
    while (1) {
        int has_jobs = 0;
        for (int i = 0; i < shell->max_jobs; i++) {
            if (shell->jobs[i].cmd_line != NULL) {
                has_jobs = 1;
                break;
            }
        }
        if (!has_jobs) break;
        sleep(1);
    }

    // Cleans up shell state
    exit_shell(shell);

    return 0;
}