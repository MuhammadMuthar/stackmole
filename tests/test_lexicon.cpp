// test_lexicon.cpp - Member 2: lexicon and posting lists.
//
// Build and run (from the project folder):
//     g++ -std=c++17 -O2 tests/test_lexicon.cpp -o test_lexicon -lz
//     ./test_lexicon
#include <map>

#include "../engine/lexicon.h"
#include "../engine/postings.h"
#include "test_helpers.h"

void test_word_ids() {
    Lexicon lexicon;
    CHECK(lexicon.get_or_add("python") == 0);     // first new word gets ID 0
    CHECK(lexicon.get_or_add("java") == 1);
    CHECK(lexicon.get_or_add("python") == 0);     // a known word keeps its ID
    CHECK(lexicon.get_id("rust") == -1);          // never seen
    CHECK(lexicon.size() == 2 && lexicon.words[1] == "java");
}

void test_df_and_cf() {
    Lexicon lexicon;
    int python = lexicon.get_or_add("python"), java = lexicon.get_or_add("java");
    lexicon.record_document({{python, 3}, {java, 1}});   // document 1: python x3, java x1
    lexicon.record_document({{python, 2}});              // document 2: python x2
    CHECK(lexicon.df[python] == 2 && lexicon.cf[python] == 5);
    CHECK(lexicon.df[java] == 1 && lexicon.cf[java] == 1);
}

void test_save_and_load() {
    std::string path = temp_dir("lexicon") + "/lexicon.txt";
    Lexicon lexicon;
    int c = lexicon.get_or_add("c++");
    lexicon.get_or_add("node.js");
    lexicon.record_document({{c, 4}});
    lexicon.save(path);
    Lexicon back = Lexicon::load(path);
    CHECK(back.size() == 2);
    CHECK(back.get_id("c++") == 0 && back.get_id("node.js") == 1);
    CHECK(back.df[0] == 1 && back.cf[0] == 4);
}

void test_posting_list() {
    PostingList list;
    uint32_t c1[4] = {1, 0, 2, 0}, c2[4] = {0, 0, 1, 0};
    list.add(1, c1, {0, 5, 9});
    list.add(4, c2, {12});
    PostingList back = PostingList::from_bytes(list.to_bytes().data());
    CHECK(back.doc_ids == std::vector<uint32_t>({1, 4}));
    CHECK(back.positions_of(0) == std::vector<uint32_t>({0, 5, 9}));
    CHECK(back.field_count(0, FIELD_BODY) == 2 && back.field_count(1, FIELD_TITLE) == 0);
    CHECK(back.find(4) == 1 && back.find(5) == -1);      // binary search
}

int main() {
    test_word_ids();
    test_df_and_cf();
    test_save_and_load();
    test_posting_list();
    return finish_tests("lexicon");
}
