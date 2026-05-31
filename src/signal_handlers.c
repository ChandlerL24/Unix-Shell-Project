#include "signal_handlers.h"
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <signal.h>
#include <stdlib.h>
#include <errno.h>
#include <stdio.h>
#include "shell.h"
#include <sys/wait.h>

/*
* sigchld_handler - The kernel sends a SIGCHLD to the shell whenever
*     a child job terminates (becomes a zombie), or stops because it
*     received a SIGSTOP or SIGTSTP signal. The handler reaps all
*     available zombie children, but doesn't wait for any other
*     currently running children to terminate.
* Citation: Bryant and O'Hallaron, Computer Systems: A Programmer's Perspective, Third Edition
*/

void sigchld_handler(int sig)
{
    int status;
    pid_t pid;
    
    // Reap all available zombie children
    while ((pid = waitpid(-1, &status, WNOHANG | WUNTRACED | WCONTINUED)) > 0) {
        if (WIFEXITED(status) || WIFSIGNALED(status)) {
            // Process terminated - delete it
            delete_job(shell->jobs, shell->max_jobs, pid);
        } else if (WIFSTOPPED(status)) {
            // Process stopped (Ctrl+Z) - update state
            for (int i = 0; i < shell->max_jobs; i++) {
                if (shell->jobs[i].pid == pid) {
                    shell->jobs[i].state = SUSPENDED;
                    break;
                }
            }
        } else if (WIFCONTINUED(status)) {
            // Process continued - update state
            for (int i = 0; i < shell->max_jobs; i++) {
                if (shell->jobs[i].pid == pid) {
                    shell->jobs[i].state = BACKGROUND;
                    break;
                }
            }
        }
    }
}

/*
* sigint_handler - The kernel sends a SIGINT to the shell whenver the
*    user types ctrl-c at the keyboard.  Catch it and send it along
*    to the foreground job.
* Citation: Bryant and O'Hallaron, Computer Systems: A Programmer's Perspective, Third Edition
*/
void sigint_handler(int sig)
{
    // Find the foreground job
    for (int i = 0; i < shell->max_jobs; i++) {
        if (shell->jobs[i].cmd_line != NULL && shell->jobs[i].state == FOREGROUND) {
            // Send SIGINT to the process group
            kill(-shell->jobs[i].pid, SIGINT);
            return;
        }
    }
}

/*
* sigtstp_handler - The kernel sends a SIGTSTP to the shell whenever
*     the user types ctrl-z at the keyboard. Catch it and suspend the
*     foreground job by sending it a SIGTSTP.
* Citation: Bryant and O'Hallaron, Computer Systems: A Programmer's Perspective, Third Edition
*/
void sigtstp_handler(int sig)
{
    // Find the foreground job
    for (int i = 0; i < shell->max_jobs; i++) {
        if (shell->jobs[i].cmd_line != NULL && shell->jobs[i].state == FOREGROUND) {
            // Send SIGTSTP to the process group
            kill(-shell->jobs[i].pid, SIGTSTP);
            return;
        }
    }
}

/*
* setup_handler - wrapper for the sigaction function
*
* Citation: Bryant and O'Hallaron, Computer Systems: A Programmer's Perspective, Third Edition
*/
typedef void handler_t(int);
handler_t *setup_handler(int signum, handler_t *handler)
{
    struct sigaction action, old_action;

    action.sa_handler = handler;
    sigemptyset(&action.sa_mask); /* block sigs of type being handled */
    action.sa_flags = SA_RESTART; /* restart syscalls if possible */

    if (sigaction(signum, &action, &old_action) < 0) {
        perror("Signal error");
        exit(1);
    }
    return (old_action.sa_handler);
}


void initialize_signal_handlers() {

    // sigint handler: Catches SIGINT (ctrl-c) signals.
    setup_handler(SIGINT,  sigint_handler);   /* ctrl-c */
    // sigtstp handler: Catches SIGTSTP (ctrl-z) signals.
    setup_handler(SIGTSTP, sigtstp_handler);  /* ctrl-z */
    // sigchld handler: Catches SIGCHILD signals.
    setup_handler(SIGCHLD, sigchld_handler);  /* Terminated or stopped child */
}