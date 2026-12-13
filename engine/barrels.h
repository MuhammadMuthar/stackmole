// barrels.h - reads posting lists from the barrel files, loading only what
// a query needs, and merges newly added documents into the barrels.
//
// Owner: Member 2 - Muhammad Saad Murtaza
//
// To get the posting list of one word:
//     1. barrel_of(word_id)     binary search in the barrel boundaries -> barrel b
//     2. directory(b)           the barrel's small directory (cached)
//     3. offset, length         directory[word_id - first word of b]
//     4. seek + read            read exactly `length` bytes of barrel_b.bin
//     5. from_bytes             decode
//
// get_many() groups the words of a query by barrel, so every relevant barrel
// is opened once.  A query never loads a whole barrel, let alone the whole
// index.  Decoded lists and directories are kept in LRU caches, so a repeated
// word costs nothing.
#pragma once
#include <fstream>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <unordered_map>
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
    std::unique_ptr<LRUCache<int, DirectoryPtr>> directory_cache;
    std::unique_ptr<LRUCache<int, PostingListPtr>> postings_cache;
    long long barrel_reads = 0;     // how many times we went to disk (for the stats page)

    // Statistics, so we can SHOW that only the relevant barrels were used.
    std::set<int> barrels_opened;   // barrel numbers whose .bin file was opened
    long long lists_read = 0;       // posting lists read from disk
    long long bytes_read = 0;       // bytes read from barrel .bin files

    explicit BarrelReader(const std::string& index_dir) : index_dir(index_dir) { reload(); }

    // (Re)read the manifest and empty the caches - called after a merge.
    void reload() {
        manifest = load_manifest(index_dir);
        directory_cache.reset(new LRUCache<int, DirectoryPtr>(BARREL_DIRECTORY_CACHE_SIZE));
        postings_cache.reset(new LRUCache<int, PostingListPtr>(POSTINGS_CACHE_SIZE));
        barrel_reads = 0;
    }

    long long indexed_docs() const { return manifest.indexed_docs; }
    int num_barrels() const { return (int)manifest.boundaries.size(); }
    int barrel_of(int word_id) const { return ::barrel_of(word_id, manifest.boundaries); }

    // The directory of one barrel: (offset, length) for every word in its range.
    DirectoryPtr directory(int barrel_no) {
        DirectoryPtr directory;
        if (directory_cache->get(barrel_no, directory)) return directory;
        directory = std::make_shared<std::vector<int64_t>>(load_array<int64_t>(barrel_path(index_dir, barrel_no, "dir")));
        directory_cache->put(barrel_no, directory);
        return directory;
    }

    // Where is a word's posting list?  Fills barrel number, byte offset and
    // byte length.  Returns false if the word has no list in the barrels.
    bool location(int word_id, int& barrel_no, int64_t& offset, int64_t& length) {
        barrel_no = barrel_of(word_id);
        DirectoryPtr dir = directory(barrel_no);
        size_t slot = 2 * (size_t)(word_id - manifest.boundaries[barrel_no]);
        if (slot + 1 >= dir->size() || (*dir)[slot + 1] == 0) return false;
        offset = (*dir)[slot];
        length = (*dir)[slot + 1];
        return true;
    }

    void reset_stats() {
        barrels_opened.clear();
        lists_read = bytes_read = 0;
    }

    // The posting list of word_id from the barrels, or nullptr if it has none.
    PostingListPtr get(int word_id) {
        PostingListPtr cached;
        if (postings_cache->get(word_id, cached)) return cached;
        int barrel_no;
        int64_t offset, length;
        if (!location(word_id, barrel_no, offset, length)) return nullptr;
        std::ifstream file(barrel_path(index_dir, barrel_no, "bin"), std::ios::binary);
        file.seekg(offset);                                   // jump straight to the list
        std::string data((size_t)length, '\0');
        file.read(&data[0], length);                          // read only its bytes
        barrel_reads++;
        barrels_opened.insert(barrel_no);
        lists_read++;
        bytes_read += length;
        PostingListPtr list = std::make_shared<PostingList>(PostingList::from_bytes(data.data()));
        postings_cache->put(word_id, list);
        return list;
    }

    // The posting lists of several words.  result[i] belongs to word_ids[i]
    // (nullptr if that word has no list).  The words are grouped by barrel,
    // so every relevant barrel is opened ONCE and no other barrel is touched.
    std::vector<PostingListPtr> get_many(const std::vector<int>& word_ids) {
        std::vector<PostingListPtr> result(word_ids.size());

        // Group the words that are not cached by barrel:  barrel -> positions in word_ids
        std::map<int, std::vector<size_t>> by_barrel;
        for (size_t i = 0; i < word_ids.size(); i++)
            if (!postings_cache->get(word_ids[i], result[i]) && word_ids[i] >= 0 &&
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
                barrel_reads++;
                lists_read++;
                bytes_read += length;
                result[i] = std::make_shared<PostingList>(PostingList::from_bytes(bytes.data()));
                postings_cache->put(word_ids[i], result[i]);
            }
        }
        return result;
    }

    // All posting lists of one barrel: word ID -> PostingList (used by merging).
    std::map<int, PostingList> load_whole_barrel(int barrel_no) {
        int first = manifest.boundaries[barrel_no];
        DirectoryPtr dir = directory(barrel_no);
        std::string data = read_whole_file(barrel_path(index_dir, barrel_no, "bin"));
        std::map<int, PostingList> lists;
        for (size_t slot = 0; slot + 1 < dir->size(); slot += 2) {
            int64_t offset = (*dir)[slot], length = (*dir)[slot + 1];
            if (length) lists[first + (int)(slot / 2)] = PostingList::from_bytes(data.data() + offset);
        }
        return lists;
    }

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

// What prepare_merge produces and commit_merge uses.
struct MergePlan {
    FileSwaps files_to_swap;
    Manifest new_manifest;
    std::vector<int> rewritten_barrels;
};

// Step 1 of merging new documents into the barrels: write the NEW barrel
// files under temporary names.  Searches keep running on the old files
// meanwhile.  Step 2 (commit_merge) swaps the files in.
//
// delta_lists: word ID -> PostingList for the new documents only.  Their doc
// IDs are all bigger than any doc ID in the barrels, so the merged list is
// simply  old list + new list  (still sorted).
//
// Only barrels that contain at least one new word are rewritten.  The last
// barrel is also rewritten when the vocabulary grew, because brand-new word
// IDs always fall into the last barrel's range.
inline MergePlan prepare_merge(BarrelReader& reader, const std::unordered_map<int, PostingList>& delta_lists,
                               long long vocabulary_size, long long indexed_docs) {
    std::map<int, std::vector<int>> by_barrel;           // barrel -> its new words
    for (const auto& entry : delta_lists) by_barrel[reader.barrel_of(entry.first)].push_back(entry.first);
    int last = reader.num_barrels() - 1;
    if (vocabulary_size > reader.manifest.vocabulary_size) by_barrel[last];   // make sure it is there

    MergePlan plan;
    for (const auto& entry : by_barrel) {
        int barrel_no = entry.first;
        std::map<int, PostingList> lists = reader.load_whole_barrel(barrel_no);
        for (int word_id : entry.second)
            lists[word_id] = lists[word_id].concat(delta_lists.at(word_id));   // old + new
        int first = reader.manifest.boundaries[barrel_no];
        int range_end = (barrel_no == last) ? (int)std::max(vocabulary_size, (long long)first)
                                            : reader.manifest.boundaries[barrel_no + 1];
        FileSwaps swaps = write_barrel(reader.index_dir, barrel_no, first, range_end, lists);
        plan.files_to_swap.insert(plan.files_to_swap.end(), swaps.begin(), swaps.end());
        plan.rewritten_barrels.push_back(barrel_no);
    }
    plan.new_manifest = reader.manifest;
    plan.new_manifest.indexed_docs = indexed_docs;
    plan.new_manifest.vocabulary_size = std::max(vocabulary_size, reader.manifest.vocabulary_size);
    return plan;
}

// Step 2: swap the new barrel files in, save the manifest, empty the caches.
inline void commit_merge(BarrelReader& reader, const FileSwaps& files_to_swap, const Manifest& manifest) {
    commit_files(files_to_swap);
    save_manifest(reader.index_dir, manifest);
    reader.reload();
}
