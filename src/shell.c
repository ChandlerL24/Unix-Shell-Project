#include "shell.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include "signal_handlers.h"

//Default constants
const int MAX_LINE = 1024;
const int MAX_JOBS = 16;
const int MAX_HISTORY = 10;

msh_t *shell = NULL;

msh_t *alloc_shell(int max_jobs, int max_line, int max_history) {
    msh_t *new_shell = (msh_t *)malloc(sizeof(msh_t));
    
    if (new_shell == NULL) {
        return NULL;  //malloc failed
    }
    
    //Specify to use defaults if parameters are 0
    new_shell->max_jobs = (max_jobs == 0) ? MAX_JOBS : max_jobs;
    new_shell->max_line = (max_line == 0) ? MAX_LINE : max_line;
    new_shell->max_history = (max_history == 0) ? MAX_HISTORY : max_history;
    
    //Allocates the jobs array
    new_shell->jobs = (job_t *)malloc(new_shell->max_jobs * sizeof(job_t));
    if (new_shell->jobs == NULL) {
        free(new_shell);
        return NULL;  // malloc failed
    }
    
    //Initializes all jobs to empty
    for (int i = 0; i < new_shell->max_jobs; i++) {
        new_shell->jobs[i].cmd_line = NULL;
        new_shell->jobs[i].pid = 0;
        new_shell->jobs[i].state = UNDEFINED;
        new_shell->jobs[i].jid = 0;
    }
    //Initialize history
    new_shell->history = alloc_history(new_shell->max_history);
    if (new_shell->history == NULL) {
        free_jobs(new_shell->jobs, new_shell->max_jobs);
        free(new_shell);
        return NULL;
    }
    
    //Initialize signal handlers
    initialize_signal_handlers();
    return new_shell;
}

char *parse_tok(char *line, int *job_type) {
    static char *current_pos = NULL;  
    
    //If line is provided, start new
    if (line != NULL) {
        current_pos = line;
    }
    
    //If we've reached the end or no line was ever provided
    if (current_pos == NULL || *current_pos == '\0') {
        *job_type = -1;
        return NULL;
    }
    
    //Skips the leading whitespace
    while (*current_pos && isspace(*current_pos)) {
        current_pos++;
    }
    
    //Checks if we're at the end after skipping whitespace
    if (*current_pos == '\0') {
        *job_type = -1;
        return NULL;
    }
    
    //Saves the start of this job
    char *job_start = current_pos;
    
    //Finds the next separator (& or ;) or end of string
    while (*current_pos && *current_pos != '&' && *current_pos != ';') {
        current_pos++;
    }
    
    //Determines the job type based on separator found
    if (*current_pos == '&') {
        *job_type = 0;  //Background job
        *current_pos = '\0';  //Replace & with null terminator
        current_pos++;  //Move past the separator
    } else if (*current_pos == ';') {
        *job_type = 1;  //Foreground job
        *current_pos = '\0';  //Replace ; with null terminator
        current_pos++;  //Move past the separator
    } else {
        //End of string 
        *job_type = 1;
        //current_pos already points to '\0'
    }
    
    //Trim trailing whitespace from job_start
    char *end = job_start + strlen(job_start) - 1;
    while (end > job_start && isspace(*end)) {
        *end = '\0';
        end--;
    }
    
    return job_start;
}

char **separate_args(char *line, int *argc, bool *is_builtin) {
    //For now, set is_builtin to false 
    *is_builtin = false;
    
    //Checks for empty line
    if (line == NULL || strlen(line) == 0) {
        *argc = 0;
        return NULL;
    }
    
    //Counts the number of arguments first
    int count = 0;
    char *temp = line;
    int in_word = 0;
    
    while (*temp) {
        if (!isspace(*temp) && !in_word) {
            in_word = 1;
            count++;
        } else if (isspace(*temp)) {
            in_word = 0;
        }
        temp++;
    }
    
    if (count == 0) {
        *argc = 0;
        return NULL;
    }
    
    //Allocates array for arguments 
    char **argv = (char **)malloc((count + 1) * sizeof(char *));
    if (argv == NULL) {
        return NULL;
    }
    
    //Parses arguments
    int arg_index = 0;
    temp = line;
    
    while (*temp) {
        //Skips the  whitespace
        while (*temp && isspace(*temp)) {
            temp++;
        }
        
        if (*temp == '\0') break;
        
        //Marks start of argument
        char *arg_start = temp;
        
        //Find end of argument
        while (*temp && !isspace(*temp)) {
            temp++;
        }
        
        //Calculates the length and allocates space
        int arg_len = temp - arg_start;
        argv[arg_index] = (char *)malloc((arg_len + 1) * sizeof(char));
        
        //Copy the argument
        strncpy(argv[arg_index], arg_start, arg_len);
        argv[arg_index][arg_len] = '\0';
        
        arg_index++;
    }
    
    //Add the NULL terminator
    argv[count] = NULL;
    *argc = count;
    
    return argv;
}

void waitfg(pid_t pid) {
    while (1) {
        int found = 0;
        for (int i = 0; i < shell->max_jobs; i++) {
            if (shell->jobs[i].pid == pid && shell->jobs[i].state == FOREGROUND) {
                found = 1;
                break;
            }
        }
        if (!found) break;
        sleep(1);
    }
}

char *builtin_cmd(char **argv) {
    if (argv == NULL || argv[0] == NULL) {
        return NULL;
    }
    //history command
    if (strcmp(argv[0], "history") == 0) {
        print_history(shell->history);
        return NULL;
    }
    
    // !N command
    if (argv[0][0] == '!') {
        int n = atoi(&argv[0][1]);
        char *cmd = find_line_history(shell->history, n);
        if (cmd != NULL) {
        printf("%s\n", cmd);
        // Return a copy, not the original pointer
        char *copy = (char *)malloc((strlen(cmd) + 1) * sizeof(char));
        strcpy(copy, cmd);
        return copy;
    } else {
        printf("error: history entry not found\n");
        return NULL;
    }
}
    
    // jobs command
    if (strcmp(argv[0], "jobs") == 0) {
        for (int i = 0; i < shell->max_jobs; i++) {
            if (shell->jobs[i].cmd_line != NULL) {
                char *state_str = (shell->jobs[i].state == SUSPENDED) ? "stopped" : "running";
                printf("[%d] %d %s %s\n", 
                       shell->jobs[i].jid, 
                       shell->jobs[i].pid, 
                       state_str, 
                       shell->jobs[i].cmd_line);
            }
        }
        return NULL;
    }
    
    // bg command
    if (strcmp(argv[0], "bg") == 0) {
        if (argv[1] == NULL) {
            printf("bg: missing argument\n");
            return NULL;
        }
        
        pid_t pid;
        if (argv[1][0] == '%') {
            int jid = atoi(&argv[1][1]);
            pid = -1;
            for (int i = 0; i < shell->max_jobs; i++) {
                if (shell->jobs[i].jid == jid) {
                    pid = shell->jobs[i].pid;
                    shell->jobs[i].state = BACKGROUND;
                    break;
                }
            }
        } else {
            pid = atoi(argv[1]);
            for (int i = 0; i < shell->max_jobs; i++) {
                if (shell->jobs[i].pid == pid) {
                    shell->jobs[i].state = BACKGROUND;
                    break;
                }
            }
        }
        
        if (pid > 0) {
            kill(-pid, SIGCONT);
        }
        return NULL;
    }
    
    // fg command
    if (strcmp(argv[0], "fg") == 0) {
        if (argv[1] == NULL) {
            printf("fg: missing argument\n");
            return NULL;
        }
        
        pid_t pid;
        if (argv[1][0] == '%') {
            int jid = atoi(&argv[1][1]);
            pid = -1;
            for (int i = 0; i < shell->max_jobs; i++) {
                if (shell->jobs[i].jid == jid) {
                    pid = shell->jobs[i].pid;
                    shell->jobs[i].state = FOREGROUND;
                    break;
                }
            }
        } else {
            pid = atoi(argv[1]);
            for (int i = 0; i < shell->max_jobs; i++) {
                if (shell->jobs[i].pid == pid) {
                    shell->jobs[i].state = FOREGROUND;
                    break;
                }
            }
        }
        
        if (pid > 0) {
            kill(-pid, SIGCONT);
            waitfg(pid);
        }
        return NULL;
    }
    
    // kill command
    if (strcmp(argv[0], "kill") == 0) {
        if (argv[1] == NULL || argv[2] == NULL) {
        printf("kill: missing arguments\n");
        return NULL;
    }
    
        char *sig_str = argv[1];
        if (sig_str[0] == '-') {
            sig_str++; 
        }
        
        int sig_num = atoi(sig_str);
        if (sig_num != 2 && sig_num != 9 && sig_num != 18 && sig_num != 19) {
            printf("error: invalid signal number\n");
            return NULL;
        }
        
        pid_t pid = atoi(argv[2]);
        kill(pid, sig_num);
        return NULL;
    }
    
    return NULL;
}

int evaluate(msh_t *shell, char *line) {
    if (shell == NULL || line == NULL) {
        return 0;
    }
    
    if (strlen(line) > (size_t)shell->max_line) {
        printf("error: reached the maximum line limit\n");
        return 0;
    }
    
    //Add to history
    add_line_history(shell->history, line);
    
    char *line_copy = (char *)malloc((strlen(line) + 1) * sizeof(char));
    if (line_copy == NULL) {
        return 0;
    }
    strcpy(line_copy, line);
    
    int job_type;
    char *job_cmd = parse_tok(line_copy, &job_type);
    
    while (job_cmd != NULL) {
        int argc;
        bool is_builtin;
        char **argv = separate_args(job_cmd, &argc, &is_builtin);
        
        if (argv != NULL && argc > 0) {
            //Check for the built-in commands first
            char *result = builtin_cmd(argv);
            
                if (result != NULL) {
                    //!N command returned a command to execute
                    for (int i = 0; i < argc; i++) {
                        free(argv[i]);
                    }
                    free(argv);
                    
                    //Execute the returned command
                    evaluate(shell, result);
                    
                    //Free the copy returned by builtin_cmd
                    free(result);
                    
                    job_cmd = parse_tok(NULL, &job_type);
                    continue;
                }
                
            if (strcmp(argv[0], "jobs") == 0 || 
                strcmp(argv[0], "bg") == 0 || strcmp(argv[0], "fg") == 0 || 
                strcmp(argv[0], "kill") == 0 || strcmp(argv[0], "history") == 0) {
                //Built-in was handled, free and continue
                for (int i = 0; i < argc; i++) {
                    free(argv[i]);
                }
                free(argv);
                job_cmd = parse_tok(NULL, &job_type);
                continue;
            }
            
            sigset_t mask, prev_mask;
            sigemptyset(&mask);
            sigaddset(&mask, SIGCHLD);
            
            //Block SIGCHLD before fork
            sigprocmask(SIG_BLOCK, &mask, &prev_mask);
            
            pid_t pid = fork();
            
            if (pid < 0) {
                perror("fork");
                sigprocmask(SIG_SETMASK, &prev_mask, NULL);
            } else if (pid == 0) {
                //Child process
                sigprocmask(SIG_SETMASK, &prev_mask, NULL);
                setpgid(0, 0);
                
                execve(argv[0], argv, NULL);
                perror(argv[0]);
                exit(1);
            } else {
                //Parent process
                add_job(shell->jobs, shell->max_jobs, pid, 
                       (job_type == 1) ? FOREGROUND : BACKGROUND, job_cmd);
                
                //Unblock SIGCHLD
                sigprocmask(SIG_SETMASK, &prev_mask, NULL);
                
                //Wait for foreground jobs only
                if (job_type == 1) {
                    waitfg(pid);
                }
            }
            
            for (int i = 0; i < argc; i++) {
                free(argv[i]);
            }
            free(argv);
        }
        
        job_cmd = parse_tok(NULL, &job_type);
    }
    
    free(line_copy);
    return 0;
}

void exit_shell(msh_t *shell) {
    if (shell == NULL) {
        return;
    }
    
    //Frees history (saves to file)
    if (shell->history != NULL) {
        free_history(shell->history);
    }
    
    //Frees the jobs array 
    free_jobs(shell->jobs, shell->max_jobs);
    
    //Frees the shell structure itself
    free(shell);
}