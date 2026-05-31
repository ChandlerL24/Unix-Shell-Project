#include <stdlib.h>
#include <string.h>
#include "../include/job.h"

bool add_job(job_t *jobs, int max_jobs, pid_t pid, job_state_t state, const char *cmd_line) {
    if (jobs == NULL || cmd_line == NULL) {
        return false;
    }
    
    //Here this finds an empty slot in the jobs array
    for (int i = 0; i < max_jobs; i++) {
        if (jobs[i].cmd_line == NULL) { 
            //Allocate and copy the command line
            jobs[i].cmd_line = (char *)malloc((strlen(cmd_line) + 1) * sizeof(char));
            if (jobs[i].cmd_line == NULL) {
                return false;  // malloc failed
            }
            strcpy(jobs[i].cmd_line, cmd_line);
            
            //Sets the job fields
            jobs[i].pid = pid;
            jobs[i].state = state;
            jobs[i].jid = i + 1;  
            
            return true;
        }
    }
    
    //No empty slots available
    return false;
}

bool delete_job(job_t *jobs, int max_jobs, pid_t pid) {
    if (jobs == NULL) {
        return false;
    }
    
    //Finds the job with the matching PID
    for (int i = 0; i < max_jobs; i++) {
        if (jobs[i].cmd_line != NULL && jobs[i].pid == pid) {
            // Free the command line string
            free(jobs[i].cmd_line);
            
            //Resets the job slot to empty
            jobs[i].cmd_line = NULL;
            jobs[i].pid = 0;
            jobs[i].state = UNDEFINED;
            jobs[i].jid = 0;
            
            return true;
        }
    }
    
    return false;
}

void free_jobs(job_t *jobs, int max_jobs) {
    if (jobs == NULL) {
        return;
    }
    
    //Free each job's command line
    for (int i = 0; i < max_jobs; i++) {
        if (jobs[i].cmd_line != NULL) {
            free(jobs[i].cmd_line);
            jobs[i].cmd_line = NULL;
        }
    }
    
    //Lastly, free the jobs array itself
    free(jobs);
}