#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>

/* ================= CONSTANTS ================= */

#define MAX_INPUT 1024
#define MAX_ARGS 100
#define MAX_CMDS 200
#define CMD_LEN 100

/* ================= JOB STRUCT ================= */

typedef struct job
{
    pid_t pid;
    char cmd[CMD_LEN];
    struct job *next;
} job_t;

/* ================= GLOBALS ================= */

char prompt[50] = "minishell$ ";
pid_t pid = 0;
int last_status = 0;

char external_cmds[MAX_CMDS][CMD_LEN];
int cmd_count = 0;

job_t *job_list = NULL;

char last_cmd[MAX_INPUT];

/* ================= LOAD EXTERNAL COMMANDS ================= */

void load_external_commands()
{
    FILE *fp = fopen("external_cmd.txt", "r");

    if (!fp)
    {
        perror("external_cmd.txt");
        exit(1);
    }

    while (fgets(external_cmds[cmd_count], CMD_LEN, fp))
    {
        external_cmds[cmd_count]
        [strcspn(external_cmds[cmd_count], "\n")] = 0;

        cmd_count++;
    }

    fclose(fp);
}

/* ================= PROMPT ================= */

void print_prompt()
{
    printf("%s", prompt);
    fflush(stdout);
}

void read_input(char *input)
{
    fgets(input, MAX_INPUT, stdin);

    input[strcspn(input, "\n")] = 0;
}

/* ================= STRING TO ARGS ================= */

void string_to_args(char *input, char *argv[])
{
    int i = 0;

    argv[i] = strtok(input, " ");

    while (argv[i])
    {
        i++;
        argv[i] = strtok(NULL, " ");
    }
}

/* ================= PS1 VALIDATION ================= */

int validate_ps1(char *input)
{
    if (strncmp(input, "PS1=", 4) != 0)
        return 0;

    char *p = input + 4;

    if (*p == '\0')
        return -1;

    if (strchr(p, ' '))
        return -1;

    if (strchr(p, '='))
        return -1;

    return 1;
}

/* ================= CHECK COMMAND ================= */

int check_cmd_type(char *cmd)
{
    if (!cmd)
        return 0;

    if (!strcmp(cmd, "cd") ||
        !strcmp(cmd, "pwd") ||
        !strcmp(cmd, "exit") ||
        !strcmp(cmd, "jobs") ||
        !strcmp(cmd, "fg") ||
        !strcmp(cmd, "bg") ||
        !strcmp(cmd, "echo"))
        return 1;

    for (int i = 0; i < cmd_count; i++)
    {
        if (!strcmp(cmd, external_cmds[i]))
            return 2;
    }

    return 0;
}

/* ================= JOB CONTROL ================= */

void add_job(pid_t p, char *cmd)
{
    job_t *new = malloc(sizeof(job_t));

    new->pid = p;
    strcpy(new->cmd, cmd);

    new->next = job_list;
    job_list = new;
}

void print_jobs()
{
    if (!job_list)
    {
        printf("No jobs\n");
        return;
    }

    job_t *temp = job_list;

    while (temp)
    {
        printf("[%d] %s\n", temp->pid, temp->cmd);
        temp = temp->next;
    }
}

void remove_first_job()
{
    if (!job_list)
        return;

    job_t *temp = job_list;

    job_list = job_list->next;

    free(temp);
}

void bring_fg()
{
    if (!job_list)
    {
        printf("No jobs\n");
        return;
    }

    pid_t p = job_list->pid;

    kill(p, SIGCONT);

    waitpid(p, &last_status, 0);

    remove_first_job();
}

void bring_bg()
{
    if (!job_list)
    {
        printf("No jobs\n");
        return;
    }

    pid_t p = job_list->pid;

    kill(p, SIGCONT);

    remove_first_job();
}

/* ================= INTERNAL COMMANDS ================= */

void execute_internal_cmd(char *argv[])
{
    if (!strcmp(argv[0], "cd"))
    {
        if (!argv[1])
            return;

        if (chdir(argv[1]) != 0)
            perror("cd");
    }

    else if (!strcmp(argv[0], "pwd"))
    {
        char cwd[256];

        getcwd(cwd, sizeof(cwd));

        printf("%s\n", cwd);
    }

    else if (!strcmp(argv[0], "exit"))
    {
        exit(0);
    }

    else if (!strcmp(argv[0], "jobs"))
    {
        print_jobs();
    }

    else if (!strcmp(argv[0], "fg"))
    {
        bring_fg();
    }

    else if (!strcmp(argv[0], "bg"))
    {
        bring_bg();
    }

    else if (!strcmp(argv[0], "echo"))
    {
        if (!argv[1])
            return;

        if (!strcmp(argv[1], "$$"))
            printf("%d\n", getpid());

        else if (!strcmp(argv[1], "$?"))
            printf("%d\n", WEXITSTATUS(last_status));

        else if (!strcmp(argv[1], "$SHELL"))
            printf("%s\n", getenv("SHELL"));
    }
}

/* ================= EXTERNAL COMMAND ================= */

void execute_external_cmd(char *argv[])
{
    int background = 0;

    int i = 0;

    while (argv[i])
        i++;

    if (i > 0 && strcmp(argv[i - 1], "&") == 0)
    {
        background = 1;
        argv[i - 1] = NULL;
    }

    pid = fork();

    if (pid > 0)
    {
        if (!background)
        {
            waitpid(pid, &last_status, 0);
            pid = 0;
        }
        else
        {
            add_job(pid, last_cmd);
            printf("[%d]\n", pid);
        }
    }
    else if (pid == 0)
    {
        execvp(argv[0], argv);

        printf("Command not found\n");

        exit(1);
    }
}

/* ================= SIGNAL HANDLER ================= */

void signal_handler(int signum)
{
    if (signum == SIGINT)
    {
        if (pid == 0)
        {
            printf("\n%s", prompt);
            fflush(stdout);
        }
    }

    else if (signum == SIGTSTP)
    {
        if (pid > 0)
        {
            int status;

            /* wait for stopped child */
            waitpid(pid, &status, WUNTRACED);

            /* add to job list */
            add_job(pid, last_cmd);

            pid = 0;

            printf("\n");
            print_prompt();
        }
        else
        {
            printf("\n%s", prompt);
        }
    }

    else if (signum == SIGCHLD)
    {
        int status;

        while (waitpid(-1, &status, WNOHANG) > 0)
            ;
    }
}

/* ================= MAIN ================= */

int main()
{
    char input[MAX_INPUT];
    char input_copy[MAX_INPUT];

    char *argv[MAX_ARGS];

    signal(SIGINT, signal_handler);
    signal(SIGTSTP, signal_handler);
    signal(SIGCHLD, signal_handler);

    load_external_commands();

    while (1)
    {
        print_prompt();

        read_input(input);

        if (strlen(input) == 0)
            continue;

        strcpy(last_cmd, input);

        int ps = validate_ps1(input);

        if (ps == 1)
        {
            strcpy(prompt, input + 4);

            strcat(prompt, " ");

            continue;
        }

        if (ps == -1)
        {
            printf("Invalid PS1 format\n");
            continue;
        }

        strcpy(input_copy, input);

        string_to_args(input_copy, argv);

        if (!argv[0])
            continue;

        int type = check_cmd_type(argv[0]);

        if (type == 1)
            execute_internal_cmd(argv);
        else
            execute_external_cmd(argv);
    }

    return 0;
}