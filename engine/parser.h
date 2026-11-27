// parser.h - reads the Stack Exchange dump (Posts.xml) and writes our
// own simple document file (documents.jsonl).
//
// Owner: Member 1 - Muhammad Muthar
//
// Posts.xml has one <row .../> per post.  PostTypeId tells us what it is:
//     1 = question      2 = answer      (other types are tag wikis etc. - skipped)
//
// One DOCUMENT in our search engine = one question + all of its answers.
// Answers point to their question with ParentId, so we:
//     1. read the XML once, keeping questions and answers in two hash maps
//     2. attach every answer to its question
//     3. write one JSON line per question, in order of question Id
//
// The file is read in small pieces ("streaming"), so a 1 GB Posts.xml is
// never loaded into memory as a whole.  A .gz file (like our sample in
// data/sample/) is unzipped on the fly with the zlib library.
#pragma once
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <iostream>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#ifndef STACKMOLE_NO_ZLIB
#include <zlib.h>
#endif

#include "docstore.h"
#include "json.h"
#include "tokenizer.h"

// ---------------------------------------------------------------------------
// Reading <row .../> elements from an XML file
// ---------------------------------------------------------------------------
// One <row>: attribute name -> value, e.g. {"Id": "1", "PostTypeId": "1", "Title": "..."}
typedef std::map<std::string, std::string> Row;

class XmlRowReader {
public:
    explicit XmlRowReader(const std::string& path) {
#ifndef STACKMOLE_NO_ZLIB
        gz = gzopen(path.c_str(), "rb");     // zlib also reads normal (not zipped) files
        ok = (gz != nullptr);
#else
        plain = std::fopen(path.c_str(), "rb");
        ok = (plain != nullptr) && !ends_with(path, ".gz");
#endif
    }
    ~XmlRowReader() {
#ifndef STACKMOLE_NO_ZLIB
        if (gz) gzclose(gz);
#else
        if (plain) std::fclose(plain);
#endif
    }

    bool opened() const { return ok; }

    // Read the next <row .../>.  Returns false at the end of the file.
    // If the file was cut short (e.g. a sample), we simply stop at that point.
    bool next_row(Row& row) {
        row.clear();
        while (true) {
            int c = next_char();
            if (c == EOF) return false;
            if (c != '<') continue;
            std::string tag = read_name();
            if (tag != "row") {             // <posts>, </posts>, <?xml ...?>: skip
                skip_until('>');
                continue;
            }
            return read_attributes(row);
        }
    }

private:
    bool ok = false;
#ifndef STACKMOLE_NO_ZLIB
    gzFile gz = nullptr;
#else
    FILE* plain = nullptr;
#endif
    char buffer[1 << 16];
    int buffer_size = 0, buffer_pos = 0;
    int peeked = -2;                  // a character we looked at but did not use yet

    int read_from_file() {
        if (buffer_pos == buffer_size) {
#ifndef STACKMOLE_NO_ZLIB
            buffer_size = gz ? gzread(gz, buffer, sizeof buffer) : 0;
#else
            buffer_size = plain ? (int)std::fread(buffer, 1, sizeof buffer, plain) : 0;
#endif
            buffer_pos = 0;
            if (buffer_size <= 0) { buffer_size = 0; return EOF; }
        }
        return (unsigned char)buffer[buffer_pos++];
    }

    int next_char() {
        if (peeked != -2) { int c = peeked; peeked = -2; return c; }
        return read_from_file();
    }

    int peek_char() {
        if (peeked == -2) peeked = read_from_file();
        return peeked;
    }

    std::string read_name() {
        std::string name;
        while (true) {
            int c = peek_char();
            if (c == EOF || c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '>' || c == '/' || c == '=') break;
            name += (char)next_char();
        }
        return name;
    }

    void skip_until(char wanted) {
        int c;
        do { c = next_char(); } while (c != EOF && c != wanted);
    }

    // name="value" name="value" ... />
    bool read_attributes(Row& row) {
        while (true) {
            int c = next_char();
            if (c == EOF) return false;                       // file ended in the middle of a row
            if (c == '/' || c == '>') {
                if (c == '/') skip_until('>');
                return true;
            }
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r') continue;
            std::string name(1, (char)c);
            name += read_name();
            while (peek_char() == ' ') next_char();
            if (next_char() != '=') return false;
            while (peek_char() == ' ') next_char();
            int quote = next_char();                            // " or '
            if (quote != '"' && quote != '\'') return false;
            std::string value;
            while (true) {
                int v = next_char();
                if (v == EOF) return false;
                if (v == quote) break;
                // In XML, a real line break inside an attribute counts as a space.
                value += (v == '\n' || v == '\r' || v == '\t') ? ' ' : (char)v;
            }
            row[name] = decode_entities(value);   // &lt;p&gt; -> <p>
        }
    }
};

// ---------------------------------------------------------------------------
// Small conversions
// ---------------------------------------------------------------------------
// Tags come in two formats depending on the dump year:
//     "|java|design-patterns|"   (2024 and later)
//     "<java><design-patterns>"  (older dumps)
// Both become ["java", "design-patterns"].
inline std::vector<std::string> parse_tags(const std::string& raw) {
    std::vector<std::string> tags;
    std::string current;
    for (char c : raw) {
        if (c == '|' || c == '<' || c == '>') {
            if (!current.empty()) tags.push_back(current);
            current.clear();
        } else current += c;
    }
    if (!current.empty()) tags.push_back(current);
    return tags;
}

// Number of days from 1 Jan 1970 to year-month-day (a well-known formula).
inline long long days_since_1970(long long year, long long month, long long day) {
    year -= (month <= 2);
    long long era = (year >= 0 ? year : year - 399) / 400;
    long long year_of_era = year - era * 400;
    long long day_of_year = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
    long long day_of_era = year_of_era * 365 + year_of_era / 4 - year_of_era / 100 + day_of_year;
    return era * 146097 + day_of_era - 719468;
}

// "2010-09-01T19:34:48.000" -> seconds since 1 Jan 1970 (a Unix timestamp).  Bad text -> 0.
inline long long parse_date(const std::string& raw) {
    if (raw.size() < 19) return 0;
    const char* pattern = "dddd-dd-ddTdd:dd:dd";
    for (int i = 0; i < 19; i++) {
        bool digit = raw[i] >= '0' && raw[i] <= '9';
        if (pattern[i] == 'd' ? !digit : raw[i] != pattern[i]) return 0;
    }
    auto number = [&](int start, int length) { return std::stoll(raw.substr(start, length)); };
    long long year = number(0, 4), month = number(5, 2), day = number(8, 2);
    long long hour = number(11, 2), minute = number(14, 2), second = number(17, 2);
    if (month < 1 || month > 12 || day < 1 || day > 31 || hour > 23 || minute > 59 || second > 59) return 0;
    return days_since_1970(year, month, day) * 86400 + hour * 3600 + minute * 60 + second;
}

// "42" -> 42 ; anything that is not a whole number -> fallback
inline long long to_int(const std::string& raw, long long fallback = 0) {
    std::string text = strip(raw);
    if (text.empty()) return fallback;
    size_t start = (text[0] == '-' || text[0] == '+') ? 1 : 0;
    if (start == text.size()) return fallback;
    for (size_t i = start; i < text.size(); i++)
        if (text[i] < '0' || text[i] > '9') return fallback;
    try { return std::stoll(text); } catch (...) { return fallback; }
}

// The value of an attribute, or "" if the row does not have it.
inline std::string attribute(const Row& row, const std::string& name) {
    auto found = row.find(name);
    return found == row.end() ? "" : found->second;
}

inline Json string_list(const std::vector<std::string>& strings) {
    Json list = Json::array();
    for (const std::string& s : strings) list.push(Json(s));
    return list;
}

// Number of whitespace-separated words in the whole document.
inline size_t rough_word_count(const std::string& title, const std::vector<std::string>& tags,
                               const std::string& body, const std::vector<std::string>& answers) {
    size_t count = split_on_spaces(title).size() + split_on_spaces(join(tags, " ")).size() +
                   split_on_spaces(body).size();
    for (const std::string& answer : answers) count += split_on_spaces(answer).size();
    return count;
}

// ---------------------------------------------------------------------------
// Posts.xml -> documents.jsonl
// ---------------------------------------------------------------------------
struct Question {
    long long post_id;
    std::string title, body, accepted_answer_id, license, owner;
    std::vector<std::string> tags;
    long long score, views, created, answer_count;
};

struct Answer {
    std::string id;
    long long score;
    std::string text;
};

// Convert Posts.xml into documents.jsonl (+ offsets + metadata) in index_dir.
// Returns a few statistics for the report.
inline Json parse_posts(const std::string& xml_path, const std::string& index_dir) {
    auto start = std::chrono::steady_clock::now();
    std::unordered_map<std::string, Question> questions;           // question Id -> question
    std::unordered_map<std::string, std::vector<Answer>> answers;  // question Id -> its answers
    long long rows_read = 0;

    XmlRowReader reader(xml_path);
    if (!reader.opened()) throw std::runtime_error("cannot open " + xml_path);
    std::cout << "Reading " << xml_path << " ...\n";
    Row row;
    while (reader.next_row(row)) {
        rows_read++;
        std::string post_type = attribute(row, "PostTypeId");
        if (post_type == "1") {
            Question q;
            q.post_id = to_int(attribute(row, "Id"));
            q.title = strip(strip_html(attribute(row, "Title")));
            q.tags = parse_tags(attribute(row, "Tags"));
            q.body = strip(strip_html(attribute(row, "Body")));
            q.score = to_int(attribute(row, "Score"));
            q.views = to_int(attribute(row, "ViewCount"));
            q.created = parse_date(attribute(row, "CreationDate"));
            q.accepted_answer_id = attribute(row, "AcceptedAnswerId");
            q.answer_count = to_int(attribute(row, "AnswerCount"));
            q.license = row.count("ContentLicense") ? attribute(row, "ContentLicense") : "CC BY-SA";
            q.owner = attribute(row, "OwnerUserId");
            if (q.owner.empty()) q.owner = attribute(row, "OwnerDisplayName");
            questions[attribute(row, "Id")] = q;
        } else if (post_type == "2") {
            Answer a;
            a.id = attribute(row, "Id");
            a.score = to_int(attribute(row, "Score"));
            a.text = strip(strip_html(attribute(row, "Body")));
            answers[attribute(row, "ParentId")].push_back(a);
        }
        if (rows_read % 50000 == 0)
            std::cout << "  " << rows_read << " rows read (" << questions.size() << " questions)\n";
    }
    std::cout << "  " << rows_read << " rows, " << questions.size() << " questions. Writing documents ...\n";

    // Sort by the original post Id so doc IDs follow the site's order.
    std::vector<const Question*> ordered;
    for (auto& entry : questions) ordered.push_back(&entry.second);
    std::sort(ordered.begin(), ordered.end(),
              [](const Question* a, const Question* b) { return a->post_id < b->post_id; });

    DocStoreWriter writer(index_dir);
    std::vector<size_t> word_counts;
    for (const Question* q : ordered) {
        if (q->title.empty() && q->body.empty()) continue;
        std::vector<Answer> list = answers[std::to_string(q->post_id)];
        // Accepted answer first, then the others by score (highest first).
        std::stable_sort(list.begin(), list.end(), [&](const Answer& a, const Answer& b) {
            bool a_accepted = (a.id == q->accepted_answer_id), b_accepted = (b.id == q->accepted_answer_id);
            if (a_accepted != b_accepted) return a_accepted;
            return a.score > b.score;
        });
        std::vector<std::string> answer_texts;
        for (const Answer& a : list)
            if (!a.text.empty()) answer_texts.push_back(a.text);

        Json doc = Json::object();
        doc.set("post_id", q->post_id);
        doc.set("title", q->title);
        doc.set("tags", string_list(q->tags));
        doc.set("body", q->body);
        doc.set("score", q->score);
        doc.set("views", q->views);
        doc.set("created", q->created);
        doc.set("answer_count", std::max(q->answer_count, (long long)answer_texts.size()));
        doc.set("license", q->license);
        doc.set("owner", q->owner);
        doc.set("answers", string_list(answer_texts));
        doc.set("accepted", !q->accepted_answer_id.empty());
        doc.set("source", "stackexchange");
        writer.add(doc);
        word_counts.push_back(rough_word_count(q->title, q->tags, q->body, answer_texts));
    }
    writer.close();

    double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    Json stats = Json::object();
    stats.set("rows_read", rows_read);
    stats.set("documents", (long long)word_counts.size());
    double median = 0, mean = 0;
    if (!word_counts.empty()) {
        std::vector<size_t> sorted = word_counts;
        std::sort(sorted.begin(), sorted.end());
        size_t n = sorted.size();
        median = (n % 2) ? sorted[n / 2] : (sorted[n / 2 - 1] + sorted[n / 2]) / 2.0;
        for (size_t c : sorted) mean += c;
        mean /= n;
    }
    if (median == (long long)median) stats.set("median_words", (long long)median);
    else stats.set("median_words", median);
    stats.set("mean_words", std::round(mean * 10) / 10);
    stats.set("seconds", std::round(seconds * 10) / 10);
    std::cout << "  wrote " << word_counts.size() << " documents (median " << median << " words) in "
              << std::round(seconds * 10) / 10 << " s\n";
    return stats;
}
