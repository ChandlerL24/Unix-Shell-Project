
  #ifndef _JOB_H_
  #define _JOB_H_ 

  #include <sys/types.h>
  #include <sys/types.h>
  #include <stdbool.h>

  typedef enum job_state{FOREGROUND, BACKGROUND, SUSPENDED, UNDEFINED} job_state_t; 

  // Represents a job in a shell. 
  typedef struct job {
      char *cmd_line;     // The command line for this specific job. 
      job_state_t state;  // The current state for this job 
      pid_t pid;          // The process id for this job 
      int jid;            // The job number for this job 
  }job_t;

  /**
 * add_job: Adds a new job to the jobs array
 * 
 * jobs: The array of jobs
 * max_jobs: The maximum number of jobs allowed
 * pid: The process ID of the new job
 * state: The state of the job (FOREGROUND, BACKGROUND, etc.)
 * cmd_line: The command line string for this job
 * 
 * Returns: true if the job was successfully added; false if the array is full
 */
bool add_job(job_t *jobs, int max_jobs, pid_t pid, job_state_t state, const char *cmd_line);

/**
 * delete_job: Removes a job from the jobs array based on its PID
 * 
 * jobs: The array of jobs
 * max_jobs: The maximum number of jobs in the array
 * pid: The process ID of the job to delete
 * 
 * Returns: true if the job was found and deleted; false otherwise
 */
bool delete_job(job_t *jobs, int max_jobs, pid_t pid);

/**
 * free_jobs: Deallocates all memory associated with the jobs array
 * 
 * jobs: The array of jobs to free
 * max_jobs: The maximum number of jobs in the array
 */
void free_jobs(job_t *jobs, int max_jobs);

#endif 
  