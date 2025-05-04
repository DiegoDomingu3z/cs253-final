/*
 * File: myps.c
 * Author: Diego Dominguez
 * Date: May 2 2025
 * Description: Reads each numerec dir under proc, parse its stat file,
 * builds a list of ProcEntry structs, then sorts and prints.
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/types.h>
#include <limits.h>
#include <errno.h>
#include "ProcEntry.h"

static const char *DEFAULT_PROC_DIR = "/proc";

static void print_usage(const char *progname)
{
    fprintf(stderr, "Usage: %s [-d <path>] [-p] [-c] [-z] [-h]\n", progname);
    fprintf(stderr, "    -d <path> Directory containing proc entries (default: /proc)\n");
    fprintf(stderr, "    -p        Display proc entries sorted by pid (default)\n");
    fprintf(stderr, "    -c        Display proc entries sorted by command lexicographically\n");
    fprintf(stderr, "    -z        Display ONLY proc entries in the zombie state\n");
    fprintf(stderr, "    -h        Display this help message\n");
}

static int pidSort(const void *a, const void *b)
{
    ProcEntry *f = *(ProcEntry **)a;
    ProcEntry *s = *(ProcEntry **)b;
    return f->process_id - s->process_id;
}

static int commSort(const void *a, const void *b)
{
    ProcEntry *f = *(ProcEntry **)a;
    ProcEntry *s = *(ProcEntry **)b;
    return strcmp(f->comm, s->comm);
}

int main(int argc, char *argv[])
{
    char *proc_dir = NULL;
    int sort_pid = 1;
    int sort_comm = 0;
    int filter_zombies = 0;
    int opt;

    /* Parse options */
    while ((opt = getopt(argc, argv, "d:pczh")) != -1)
    {
        switch (opt)
        {
        case 'd':
            free(proc_dir);
            proc_dir = strdup(optarg);
            if (!proc_dir)
            {
                perror("strdup");
                exit(EXIT_FAILURE);
            }
            break;
        case 'p':
            sort_pid = 1;
            sort_comm = 0;
            break;
        case 'c':
            sort_pid = 0;
            sort_comm = 1;
            break;
        case 'z':
            filter_zombies = 1;
            break;
        case 'h':
            print_usage(argv[0]);
            exit(EXIT_SUCCESS);
        default:
            print_usage(argv[0]);
            exit(EXIT_FAILURE);
        }
    }

    if (!proc_dir)
    {
        proc_dir = strdup(DEFAULT_PROC_DIR);
        if (!proc_dir)
        {
            perror("strdup");
            exit(EXIT_FAILURE);
        }
    }

    /* open directory */
    DIR *dir = opendir(proc_dir);
    if (!dir)
    {
        fprintf(stderr, "Error: cannot open directory '%s': %s\n", proc_dir, strerror(errno));
        free(proc_dir);
        exit(EXIT_FAILURE);
    }

    /* numeric subdirectories */
    struct dirent *dent;
    char **pid_dirs = NULL;
    size_t count = 0;
    while ((dent = readdir(dir)) != NULL)
    {
        if (!isdigit((unsigned char)dent->d_name[0]))
            continue;
        char pathbuf[PATH_MAX];
        snprintf(pathbuf, sizeof(pathbuf), "%s/%s", proc_dir, dent->d_name);
        DIR *sub = opendir(pathbuf);
        if (!sub)
            continue;
        closedir(sub);
        pid_dirs = realloc(pid_dirs, (count + 1) * sizeof(char *));
        pid_dirs[count] = strdup(pathbuf);
        if (!pid_dirs[count])
        {
            perror("strdup");
            closedir(dir);
            exit(EXIT_FAILURE);
        }
        count++;
    }
    closedir(dir);

    /* procentry pointers */
    ProcEntry **procs = malloc(count * sizeof(ProcEntry *));
    size_t n = 0;
    for (size_t i = 0; i < count; i++)
    {
        char statpath[PATH_MAX];
        snprintf(statpath, sizeof(statpath), "%s/stat", pid_dirs[i]);
        ProcEntry *e = CreateProcEntryFromFile(statpath);
        if (e)
            procs[n++] = e;
        free(pid_dirs[i]);
    }
    free(pid_dirs);

    /* Sorter */
    if (sort_comm)
        qsort(procs, n, sizeof(ProcEntry *), commSort);
    else
        qsort(procs, n, sizeof(ProcEntry *), pidSort);

    /* Print header */
    fprintf(stdout,
            "%7s %7s %5s %5s %5s %7s %-25s %-20s\n",
            "PID", "PPID", "STATE", "UTIME", "STIME", "THREADS", "CMD", "STAT_FILE");

    /* Print entries */
    for (size_t i = 0; i < n; i++)
    {
        if (filter_zombies && procs[i]->state != 'Z')
            continue;
        PrintProcEntry(procs[i]);
        DestroyProcEntry(procs[i]);
    }

    free(procs);
    free(proc_dir);
    return EXIT_SUCCESS;
}
