// search.h - answers a query by loading ONLY the barrels that hold its words.
//
// Owner: Member 1 - Muhammad Muthar
//
//     stackmole search binary search tree
//
// Steps:
//     1. tokenize the query, look every word up in the lexicon -> word IDs
//     2. BarrelReader::get_many  -> posting lists, read from the relevant
//                                   barrels only (barrels.h)
//     3. intersect the lists (documents that contain ALL the words)
//     4. a simple score: how often the words occur, title and tags count more
//        (the real ranking comes in a later milestone)
//
// It also prints which barrels were opened and how many bytes were read, to
// show that the rest of the inverted index was never loaded.
#pragma once
#include <algorithm>
#include <chrono>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "../engine/barrels.h"
#include "../engine/docstore.h"
#include "../engine/lexicon.h"
#include "../engine/tokenizer.h"

// Two-pointer intersection of two sorted doc-ID lists: O(m + n).
inline std::vector<uint32_t> intersect_sorted(const std::vector<uint32_t>& a, const std::vector<uint32_t>& b) {
    std::vector<uint32_t> result;
    size_t i = 0, j = 0;
    while (i < a.size() && j < b.size()) {
        if (a[i] == b[j]) {
            result.push_back(a[i]);
            i++;
            j++;
        } else if (a[i] < b[j]) {
            i++;
        } else {
            j++;
        }
    }
    return result;
}

// How much one occurrence in each field is worth: title, tags, body, answers.
const int FIELD_WEIGHT[NUM_FIELDS] = {5, 4, 2, 1};

inline int search_command(const std::string& index_dir, const std::string& query) {
    auto start = std::chrono::steady_clock::now();
    Lexicon lexicon = Lexicon::load(join_path(index_dir, LEXICON_FILE));
    BarrelReader reader(index_dir);

    // 1. words -> word IDs (a word that is not in the lexicon matches nothing)
    std::vector<std::string> words = tokenize(query);
    std::vector<int> word_ids;
    for (const std::string& word : words) {
        int id = lexicon.get_id(word);
        std::cout << "  \"" << word << "\" -> word ID " << id;
        if (id >= 0) std::cout << ", barrel " << reader.barrel_of(id);
        std::cout << "\n";
        if (id < 0) {
            std::cout << "No results: \"" << word << "\" is not in the lexicon\n";
            return 0;
        }
        word_ids.push_back(id);
    }
    if (word_ids.empty()) {
        std::cout << "The query has no words\n";
        return 1;
    }

    // 2. load only the relevant barrels
    auto load_start = std::chrono::steady_clock::now();
    std::vector<PostingListPtr> lists = reader.get_many(word_ids);
    double load_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - load_start).count();
    std::cout << "Opened barrels:";
    for (int b : reader.barrels_opened) std::cout << " " << b;
    std::cout << "  (" << reader.barrels_opened.size() << " of " << reader.num_barrels() << ")\n"
              << "Read " << reader.bytes_read << " bytes of " << reader.disk_size() << " (all barrels) in " << load_ms
              << " ms\n";

    // 3. intersect, shortest list first so the running result stays small
    std::vector<PostingListPtr> sorted = lists;
    for (const PostingListPtr& list : sorted)
        if (!list) return 0;
    std::sort(sorted.begin(), sorted.end(), [](const PostingListPtr& a, const PostingListPtr& b) { return a->size() < b->size(); });
    std::vector<uint32_t> docs = sorted[0]->doc_ids;
    for (size_t k = 1; k < sorted.size(); k++) docs = intersect_sorted(docs, sorted[k]->doc_ids);

    // 4. simple score
    std::vector<std::pair<long long, uint32_t>> scored;   // (score, doc ID)
    for (uint32_t doc : docs) {
        long long score = 0;
        for (const PostingListPtr& list : lists) {
            long i = list->find(doc);
            for (int f = 0; f < NUM_FIELDS; f++) score += FIELD_WEIGHT[f] * list->field_count((size_t)i, f);
        }
        scored.push_back({score, doc});
    }
    std::sort(scored.begin(), scored.end(), [](const std::pair<long long, uint32_t>& a, const std::pair<long long, uint32_t>& b) {
        return a.first != b.first ? a.first > b.first : a.second < b.second;
    });

    double total_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    std::cout << docs.size() << " documents contain all the words (" << total_ms << " ms in total)\n";
    DocStore store(index_dir);
    for (size_t r = 0; r < std::min<size_t>(10, scored.size()); r++)
        std::cout << "  " << r + 1 << ". doc " << scored[r].second << "  score " << scored[r].first << "  "
                  << store.get((int)scored[r].second).get("title").as_string() << "\n";
    return 0;
}
