// barrels.h - loads ONLY the barrels (and only the bytes) that a query needs.
//
// Owner: Member 2 - Muhammad Saad Murtaza
//
// inverted_index.h cut the inverted index into NUM_BARRELS files by word-ID
// range.  This file is the other half: reading it back at query time.
//
// To get the posting list of one word:
//     1. barrel_of(word_id)   binary search in the barrel boundaries -> barrel b
//     2. directory(b)         barrel b's small directory file (cached)
//     3. offset, length       directory[word_id - first word of b]
//     4. seek + read          read exactly `length` bytes of barrel_b.bin
//     5. from_bytes           decode the posting list
//
// For a query with several words, get_many() first groups the words by
// barrel, so every relevant barrel is opened ONCE and every other barrel is
// never touched.  A query never loads a whole barrel, let alone the whole
// inverted index.
//
// Recently used directories and posting lists are kept in LRU caches
// (lru_cache.h), so a word that is searched again costs no disk read.
#pragma once
#include <fstream>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "../config.h"
#include "inverted_index.h"
#include "lru_cache.h"
#include "postings.h"

typedef std::shared_ptr<const std::vector<int64_t>> DirectoryPtr;

class BarrelReader {
public:
    std::string index_dir;
    Manifest manifest;
    LRUCache<int, DirectoryPtr> directory_cache;
    LRUCache<int, PostingListPtr> postings_cache;

    // Statistics, so we can SHOW that only the relevant barrels were used.
    std::set<int> barrels_opened;   // barrel numbers whose .bin file was opened
    long long lists_read = 0;       // posting lists read from disk
    long long bytes_read = 0;       // bytes read from barrel .bin files

    explicit BarrelReader(const std::string& index_dir)
        : index_dir(index_dir),
          manifest(load_manifest(index_dir)),
          directory_cache(BARREL_DIRECTORY_CACHE_SIZE),
          postings_cache(POSTINGS_CACHE_SIZE) {}

    int num_barrels() const { return (int)manifest.boundaries.size(); }
    int barrel_of(int word_id) const { return ::barrel_of(word_id, manifest.boundaries); }

    void reset_stats() {
        barrels_opened.clear();
        lists_read = bytes_read = 0;
    }

    // The directory of one barrel: (offset, length) for every word in its range.
    DirectoryPtr directory(int barrel_no) {
        DirectoryPtr dir;
        if (directory_cache.get(barrel_no, dir)) return dir;
        dir = std::make_shared<std::vector<int64_t>>(load_array<int64_t>(barrel_path(index_dir, barrel_no, "dir")));
        directory_cache.put(barrel_no, dir);
        return dir;
    }

    // Where is a word's posting list?  Fills barrel number, byte offset and
    // byte length.  Returns false if the word has no list in the barrels.
    bool location(int word_id, int& barrel_no, int64_t& offset, int64_t& length) {
        if (word_id < 0 || word_id >= manifest.vocabulary_size) return false;
        barrel_no = barrel_of(word_id);
        DirectoryPtr dir = directory(barrel_no);
        size_t slot = 2 * (size_t)(word_id - manifest.boundaries[barrel_no]);
        if (slot + 1 >= dir->size() || (*dir)[slot + 1] == 0) return false;
        offset = (*dir)[slot];
        length = (*dir)[slot + 1];
        return true;
    }

    // The posting lists of several words.  result[i] belongs to word_ids[i]
    // (nullptr if that word has no list).
    std::vector<PostingListPtr> get_many(const std::vector<int>& word_ids) {
        std::vector<PostingListPtr> result(word_ids.size());

        // Group the words that are not cached by barrel:  barrel -> positions in word_ids
        std::map<int, std::vector<size_t>> by_barrel;
        for (size_t i = 0; i < word_ids.size(); i++)
            if (!postings_cache.get(word_ids[i], result[i]) && word_ids[i] >= 0 &&
                word_ids[i] < manifest.vocabulary_size)
                by_barrel[barrel_of(word_ids[i])].push_back(i);

        // Open each relevant barrel once and read only the bytes of its words.
        for (const auto& entry : by_barrel) {
            int barrel_no = entry.first;
            std::ifstream file;
            for (size_t i : entry.second) {
                int b;
                int64_t offset, length;
                if (!location(word_ids[i], b, offset, length)) continue;
                if (!file.is_open()) {
                    file.open(barrel_path(index_dir, barrel_no, "bin"), std::ios::binary);
                    barrels_opened.insert(barrel_no);
                }
                std::string bytes((size_t)length, '\0');
                file.seekg(offset);                  // jump straight to the list
                file.read(&bytes[0], length);        // read only its bytes
                lists_read++;
                bytes_read += length;
                result[i] = std::make_shared<PostingList>(PostingList::from_bytes(bytes.data()));
                postings_cache.put(word_ids[i], result[i]);
            }
        }
        return result;
    }

    // The posting list of one word, or nullptr.
    PostingListPtr get(int word_id) { return get_many({word_id})[0]; }

    // Total size of all barrel files (to compare with what a query reads).
    long long disk_size() const {
        long long total = 0;
        for (int b = 0; b < num_barrels(); b++)
            for (const char* ext : {"bin", "dir"}) {
                std::string path = barrel_path(index_dir, b, ext);
                if (file_exists(path)) total += (long long)fs::file_size(path);
            }
        return total;
    }
};
