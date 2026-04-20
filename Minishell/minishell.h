#ifndef MINISHELL_H
#define MINISHELL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>

#define MAX_INPUT 1024
#define MAX_ARGS 100
#define MAX_CMDS 200
#define CMD_LEN 50

/* GLOBAL VARIABLES */

extern char prompt[50];
extern pid_t pid;
extern int last_status;

extern char external_cmds[MAX_CMDS][CMD_LEN];
extern int cmd_count;

/* JOB STRUCTURE */

typedef struct job
{
    pid_t pid;
    char cmd[100];
    struct job *next;
} job_t;

extern job_t *job_list;

/* FUNCTIONS */

void load_external_commands();

void print_prompt();
void read_input(char *input);
void string_to_args(char *input, char *argv[]);

int check_cmd_type(char *cmd);
int validate_ps1(char *input);

void execute_internal_cmd(char *argv[]);
void execute_external_cmd(char *argv[]);

void signal_handler(int signum);

/* JOB CONTROL */

void add_job(pid_t pid, char *cmd);
void print_jobs();
void remove_first_job();
void bring_fg();
void bring_bg();

#endif