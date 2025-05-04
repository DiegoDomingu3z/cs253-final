/*
 * File: mytests.c
 * Author: Diego Dominguez
 * Date: May 2 2025
 * Description: Unit tests for ProcEntry
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ProcEntry.h"

/*
 *  write content to a file. Returns 0 on success, -1 when fails.
 */
static int WriteFile(const char *path, const char *content)
{
   FILE *fp = fopen(path, "w");
   if (fp == NULL)
   {
      return -1;
   }
   fputs(content, fp);
   fclose(fp);
   return 0;
}

int main(void)
{
   int failures = 0;
   ProcEntry *entry = NULL;

   /* Test CreateProcEntry and DestroyProcEntry */
   entry = CreateProcEntry();
   if (entry == NULL)
   {
      printf("CreateProcEntry Test failed\n");
      failures++;
   }
   else if (entry->process_id != 0 || entry->comm != NULL)
   {
      printf("CreateProcEntry Test failed: fields not initialized\n");
      failures++;
   }
   else
   {
      printf("CreateProcEntry Test passed\n");
   }
   DestroyProcEntry(entry);
   DestroyProcEntry(NULL);

   /* valid stat file */
   const char *goodPath = "good.stat";
   const char *goodContent =
       "123 (mycmd) S 1 0 0 0 0 0 0 0 0 0 30 40 0 0 0 0 3\n";
   if (WriteFile(goodPath, goodContent) != 0)
   {
      printf("Failed to create %s\n", goodPath);
      return EXIT_FAILURE;
   }

   /* Test CreateProcEntryFromFile with valid file */
   entry = CreateProcEntryFromFile(goodPath);
   if (entry == NULL)
   {
      printf("CreateFromFile/Destroy Test failed\n");
      failures++;
   }
   else if (entry->process_id != 123 || entry->parent_process_id != 1 ||
            entry->state != 'S' || entry->utime != 30 ||
            entry->stime != 40 || entry->number_of_threads != 3 ||
            strcmp(entry->comm, "mycmd") != 0 ||
            strcmp(entry->path, goodPath) != 0)
   {
      printf("CreateFromFile Test failed: incorrect field values\n");
      failures++;
   }
   else
   {
      printf("CreateFromFile/Destroy Test passed\n");
   }
   DestroyProcEntry(entry);

   /* test CreateProcEntryFromFile with NULL path */
   entry = CreateProcEntryFromFile(NULL);
   if (entry != NULL)
   {
      printf("CreateFromFile NULL Test failed\n");
      failures++;
   }
   else
   {
      printf("CreateFromFile NULL Test passed\n");
   }

   /* test CreateProcEntryFromFile with non existent file */
   const char *noPath = "does_not_exist.stat";
   entry = CreateProcEntryFromFile(noPath);
   if (entry != NULL)
   {
      printf("CreateFromFile DoesNotExist Test failed\n");
      failures++;
   }
   else
   {
      printf("CreateFromFile DoesNotExist Test passed\n");
   }

   /* prep an invalid format stat file */
   const char *badPath = "bad.stat";
   const char *badContent = "invalid content without required fields\n";
   if (WriteFile(badPath, badContent) != 0)
   {
      printf("Failed to create %s\n", badPath);
      return EXIT_FAILURE;
   }

   /* Test CreateProcEntryFromFile with invalid format */
   entry = CreateProcEntryFromFile(badPath);
   if (entry != NULL)
   {
      printf("CreateFromFile InvalidFormat Test failed\n");
      failures++;
      DestroyProcEntry(entry);
   }
   else
   {
      printf("CreateFromFile InvalidFormat Test passed\n");
   }

   /* clean files */
   remove(goodPath);
   remove(badPath);

   if (failures == 0)
   {
      printf("All tests passed!\n");
      return EXIT_SUCCESS;
   }
   else
   {
      printf("%d test(s) failed.\n", failures);
      return EXIT_FAILURE;
   }
}
