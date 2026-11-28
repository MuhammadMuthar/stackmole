// test_parser.cpp - Member 1: tokenizer, Posts.xml parser and document store.
//
// Build and run (from the project folder):
//     g++ -std=c++17 -O2 tests/test_parser.cpp -o test_parser -lz
//     ./test_parser
#include "../engine/parser.h"
#include "test_helpers.h"

void test_tokenizer() {
    CHECK(tokenize("How do I use C++ templates with Node.js?") ==
          std::vector<std::string>({"how", "do", "i", "use", "c++", "templates", "with", "node.js"}));
    CHECK(tokenize("C# and .NET") == std::vector<std::string>({"c#", "and", ".net"}));
    CHECK(tokenize("don't stop.") == std::vector<std::string>({"dont", "stop"}));
    CHECK(tokenize_tags({"design-patterns"}) == std::vector<std::string>({"design", "patterns"}));
    CHECK(strip_html("<p>a &amp;   <b>b</b></p>") == "a & b");
}

void test_small_helpers() {
    CHECK(parse_tags("|java|design-patterns|") == std::vector<std::string>({"java", "design-patterns"}));
    CHECK(parse_tags("<java><design-patterns>") == std::vector<std::string>({"java", "design-patterns"}));
    CHECK(parse_date("2010-09-01T19:34:48.000") == 1283369688);
    CHECK(parse_date("not a date") == 0);
    CHECK(to_int("42") == 42 && to_int("-7") == -7 && to_int("abc", 5) == 5);
}

void test_json_round_trip() {
    Json doc = Json::object();
    doc.set("title", "Binary \"trees\"");
    doc.set("score", 12);
    Json back = Json::parse(doc.dump());
    CHECK(back.get("title").as_string() == "Binary \"trees\"");
    CHECK(back.get("score").as_int() == 12);
}

void test_parse_posts() {
    std::string dir = temp_dir("parser");
    Json stats = parse_posts(FIXTURE, dir);
    CHECK(stats.get("documents").as_int() == 8);                // 8 questions; the tag wiki row is skipped

    DocStore store(dir);
    CHECK(store.size() == 8);
    Json first = store.get(0);
    CHECK(first.get("post_id").as_int() == 1);
    CHECK(first.get("doc_id").as_int() == 0);
    CHECK(first.get("answers").size() == 3);                    // answers attached to their question
    CHECK(starts_with(first.get("answers").items[0].as_string(), "Use a tree"));   // accepted answer first
    CHECK(first.get("body").as_string().find("<p>") == std::string::npos);       // HTML removed
    CHECK(store.meta.accepted[0] == 1);
    CHECK(store.meta.score[0] == 120);
    CHECK(store.get(7).get("doc_id").as_int() == 7);            // offsets jump straight to the last line
}

int main() {
    std::streambuf* old = std::cout.rdbuf(nullptr);   // hide parse_posts' progress messages
    test_parse_posts();
    std::cout.rdbuf(old);
    test_tokenizer();
    test_small_helpers();
    test_json_round_trip();
    return finish_tests("parser");
}
