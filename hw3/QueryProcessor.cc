/*
 * Copyright ©2026 Justin Hsia and Amber Hu. All rights reserved.
 * Permission is hereby granted to students registered for University of
 * Washington CSE 333 for use solely during Winter Quarter 2026 for
 * purposes of the course. No other use, copying, distribution, or
 * modification is permitted without prior written consent. Copyrights
 * for third-party components of this work must be honored. Instructors
 * interested in reusing these course materials should contact the
 * authors.
 */

#include "./QueryProcessor.h"

#include <iostream>
#include <algorithm>
#include <list>
#include <string>
#include <vector>

extern "C" {
  #include "./libhw1/CSE333.h"
}

using std::list;
using std::sort;
using std::string;
using std::vector;

namespace hw3 {

QueryProcessor::QueryProcessor(const list<string> &index_list, bool validate) {
  // Stash away a copy of the index list.
  index_list_ = index_list;
  array_len_ = index_list_.size();
  Verify333(array_len_ > 0);

  // Create the arrays of DocTableReader*'s. and IndexTableReader*'s.
  dtr_array_ = new DocTableReader*[array_len_];
  itr_array_ = new IndexTableReader*[array_len_];

  // Populate the arrays with heap-allocated DocTableReader and
  // IndexTableReader object instances.
  list<string>::const_iterator idx_iterator = index_list_.begin();
  for (int i = 0; i < array_len_; i++) {
    FileIndexReader fir(*idx_iterator, validate);
    dtr_array_[i] = fir.NewDocTableReader();
    itr_array_[i] = fir.NewIndexTableReader();
    idx_iterator++;
  }
}

QueryProcessor::~QueryProcessor() {
  // Delete the heap-allocated DocTableReader and IndexTableReader
  // object instances.
  Verify333(dtr_array_ != nullptr);
  Verify333(itr_array_ != nullptr);
  for (int i = 0; i < array_len_; i++) {
    delete dtr_array_[i];
    delete itr_array_[i];
  }

  // Delete the arrays of DocTableReader*'s and IndexTableReader*'s.
  delete[] dtr_array_;
  delete[] itr_array_;
  dtr_array_ = nullptr;
  itr_array_ = nullptr;
}

// This structure is used to store a index-file-specific query result.
typedef struct {
  DocID_t doc_id;  // The document ID within the index file.
  int rank;        // The rank of the result so far.
} IdxQueryResult;

vector<QueryProcessor::QueryResult>
QueryProcessor::ProcessQuery(const vector<string> &query) const {
  Verify333(query.size() > 0);

  // STEP 1.
  // (the only step in this file)
  vector<QueryProcessor::QueryResult> final_result;

  for (int i = 0; i < array_len_; i++) {
    DocIDTableReader* ditr = itr_array_[i]->LookupWord(query[0]);
    if (ditr == nullptr) {
      continue;
    }

    list<DocIDElementHeader> docid_list = ditr->GetDocIDList();
    delete ditr;

    vector<IdxQueryResult> matches;
    for (DocIDElementHeader &header : docid_list) {
      matches.push_back({header.doc_id, header.num_positions});
    }

    for (size_t q = 1; q < query.size(); q++) {
      DocIDTableReader* word_ditr = itr_array_[i]->LookupWord(query[q]);
      if (word_ditr == nullptr) {
        matches.clear();
        break;
      }

      vector<IdxQueryResult> remaining;
      for (IdxQueryResult &match : matches) {
        list<DocPositionOffset_t> positions;
        if (word_ditr->LookupDocID(match.doc_id, &positions)) {
          match.rank += positions.size();
          remaining.push_back(match);
        }
      }
      delete word_ditr;
      matches = remaining;
    }

    for (IdxQueryResult &match : matches) {
      string doc_name;
      if (dtr_array_[i]->LookupDocID(match.doc_id, &doc_name)) {
        final_result.push_back({doc_name, match.rank});
      }
    }
  }
    // Sort the final results.
    sort(final_result.begin(), final_result.end());
    return final_result;
}

}  // namespace hw3
