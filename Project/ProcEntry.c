/*
 * Author: Diego Dominguez
 * Date: May 2 2025
 * Description: ProcEntry support functions
 */

#include "ProcEntry.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/*
 * CreateProcEntry:
 *   init ProcEntry struct
 *   returns NULL on allocation failure.
 */
ProcEntry *CreateProcEntry(void)
{
    ProcEntry *entry = malloc(sizeof(ProcEntry));
    if (entry == NULL)
    {
        return NULL;
    }
    entry->process_id = 0;
    entry->parent_process_id = 0;
    entry->comm = NULL;
    entry->state = '\0';
    entry->utime = 0;
    entry->stime = 0;
    entry->number_of_threads = 0;
    entry->path = NULL;
    return entry;
}

/*
 * DestroyProcEntry:
 *   Free memory allocated
 */
void DestroyProcEntry(ProcEntry *entry)
{
    if (entry == NULL)
    {
        return;
    }
    free(entry->comm);
    free(entry->path);
    free(entry);
}

/*
 * CreateProcEntryFromFile:
 *   read a stat file and init a new ProcEntry struct.
 *   returns NULL when error happens
 */
ProcEntry *CreateProcEntryFromFile(const char statFile[])
{
    if (statFile == NULL)
    {
        return NULL;
    }

    FILE *fp = fopen(statFile, "r");
    if (fp == NULL)
    {
        return NULL;
    }

    char buffer[4096];
    if (fgets(buffer, sizeof(buffer), fp) == NULL)
    {
        fclose(fp);
        return NULL;
    }
    fclose(fp);

    int pid = 0, ppid = 0;
    char commRaw[256] = {0};
    char state = '\0';
    unsigned long utime = 0, stime = 0;
    long numThreads = 0;

    /* Parse  pid, commRaw, state, ppid, skip others, utime, stime, skip, numThreads */
    int scanned = sscanf(buffer,
                         "%d (%255[^)]) %c %d"
                         " %*d %*d %*d %*d"
                         " %*lu %*lu %*lu %*lu %*lu"
                         " %lu %lu"
                         " %*ld %*ld %*ld %*ld %ld",
                         &pid,
                         commRaw,
                         &state,
                         &ppid,
                         &utime,
                         &stime,
                         &numThreads);
    if (scanned != 7)
    {
        return NULL;
    }

    ProcEntry *entry = CreateProcEntry();
    if (entry == NULL)
    {
        return NULL;
    }

    entry->process_id = pid;
    entry->parent_process_id = ppid;
    entry->state = state;
    entry->utime = utime;
    entry->stime = stime;
    entry->number_of_threads = numThreads;

    /* wrap comm in parentheses */
    size_t commLen = strlen(commRaw) + 3; /* '(' + commRaw + ')' + '\0' */
    entry->comm = malloc(commLen);
    if (entry->comm == NULL)
    {
        DestroyProcEntry(entry);
        return NULL;
    }
    snprintf(entry->comm, commLen, "(%s)", commRaw);

    /* copy the path */
    size_t pathLen = strlen(statFile) + 1;
    entry->path = malloc(pathLen);
    if (entry->path == NULL)
    {
        DestroyProcEntry(entry);
        return NULL;
    }
    memcpy(entry->path, statFile, pathLen);

    return entry;
}

/*
 * PrintProcEntry:
 *   prints entry fields of procEntry
 */
void PrintProcEntry(ProcEntry *entry)
{
    unsigned long int ut = entry->utime / sysconf(_SC_CLK_TCK);
    unsigned long int st = entry->stime / sysconf(_SC_CLK_TCK);
    fprintf(stdout,
            "%7d %7d %5c %5lu %5lu %7ld %-25s %-20s\n",
            entry->process_id,
            entry->parent_process_id,
            entry->state,
            ut,
            st,
            entry->number_of_threads,
            entry->comm,
            entry->path);
}
