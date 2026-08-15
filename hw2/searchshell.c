/*
 * Copyright ©2026 Naomi Alterman. All rights reserved.
 * Permission is hereby granted to students registered for University of
 * Washington CSE 333 for use solely during Spring Quarter 2026 for
 * purposes of the course. No other use, copying, distribution, or
 * modification is permitted without prior written consent. Copyrights
 * for third-party components of this work must be honored. Instructors
 * interested in reusing these course materials should contact the
 * authors.
 */

// Feature test macro for strtok_r (c.f., Linux Programming Interface p. 63)
#define _XOPEN_SOURCE 600

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>

#include "libhw1/CSE333.h"
#include "./CrawlFileTree.h"
#include "./DocTable.h"
#include "./MemIndex.h"

//////////////////////////////////////////////////////////////////////////////
// Helper function declarations, constants, etc
static void Usage(void);
static void ProcessQueries(DocTable* dt, MemIndex* mi);
static int GetNextLine(FILE* f, char** ret_str);


//////////////////////////////////////////////////////////////////////////////
// Main
int main(int argc, char** argv) {
  if (argc != 2) {
    Usage();
  }

  // Implement searchshell!  We're giving you very few hints
  // on how to do it, so you'll need to figure out an appropriate
  // decomposition into functions as well as implementing the
  // functions.  There are several major tasks you need to build:
  //
  //  - Crawl from a directory provided by argv[1] to produce and index
  //  - Prompt the user for a query and read the query from stdin, in a loop
  //  - Split a query into words (check out strtok_r)
  //  - Process a query against the index and print out the results
  //
  // When searchshell detects end-of-file on stdin (cntrl-D from the
  // keyboard), searchshell should free all dynamically allocated
  // memory and any other allocated resources and then exit.
  //
  // Note that you should make sure the fomatting of your
  // searchshell output exactly matches our solution binaries
  // to get full points on this part.

  DocTable* dt;
  MemIndex* mi;

  if (!CrawlFileTree(argv[1], &dt, &mi)) {
    fprintf(stderr, "Error Crawling Directory");
    return EXIT_FAILURE;
  }

  ProcessQueries(dt, mi);

  MemIndex_Free(mi);
  DocTable_Free(dt);

  return EXIT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////////
// Helper function definitions

static void Usage(void) {
  fprintf(stderr, "Usage: ./searchshell <docroot>\n");
  fprintf(stderr,
          "where <docroot> is an absolute or relative " \
          "path to a directory to build an index under.\n");
  exit(EXIT_FAILURE);
}

static void ProcessQueries(DocTable* dt, MemIndex* mi) {
  char* query_line = NULL;

  while (1) {
    printf("enter query:\n");

    int result = GetNextLine(stdin, &query_line);

    if (result <= 0) {
      break;
    }

    char* word_ptr;
    char* current_word;
    char** query = NULL;
    int query_len = 0;

    current_word = strtok_r(query_line, " ", &word_ptr);
    while (current_word != NULL) {
      for (int i = 0; current_word[i]; i++) {
        current_word[i] = tolower(current_word[i]);
      }

      query = realloc(query, sizeof(*query) * (query_len + 1));
      Verify333(query != NULL);

      query[query_len] = current_word;
      query_len++;
      current_word = strtok_r(NULL, " ", &word_ptr);
    }

    if (query_len > 0) {
      LinkedList* results = MemIndex_Search(mi, query, query_len);

      if (results != NULL) {
        LLIterator* it = LLIterator_Allocate(results);
        Verify333(it != NULL);

        while (LLIterator_IsValid(it)) {
          SearchResult* sr;
          LLIterator_Get(it, (LLPayload_t*) &sr);

          char* name = DocTable_GetDocName(dt, sr->doc_id);
          printf("  %s (%d)\n", name, sr->rank);

          LLIterator_Next(it);
        }

        LLIterator_Free(it);
        LinkedList_Free(results, &free);
      }
    }

    free(query);
    query = NULL;
    free(query_line);
    query_line = NULL;
  }
  printf("shutting down...\n");
}

static int GetNextLine(FILE* f, char** ret_str) {
  char buf[512];

  if (fgets(buf, sizeof(buf), f) == NULL) {
    return 0;
  }

  size_t len = strlen(buf);

  if (len > 0 && buf[len - 1] == '\n') {
    buf[len - 1] = '\0';
  }

  *ret_str = strdup(buf);

  if (*ret_str == NULL) {
    return -1;
  }

  return 1;
}


