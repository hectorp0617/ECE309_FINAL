// src/skills/skill_index.cpp — YOU IMPLEMENT. Spec §6.3.

#include "skills/skill_index.h"
#include "util/min_heap.h"
#include "util/text.h"

void SkillIndex::add(std::size_t doc_id, std::string_view text) {
    // For each unique token in the text, add the doc_id to its posting list if not already present.
    for (auto token : unique_tokens(text)) {
        auto& posting_list = postings_[std::string(token)];
        if (posting_list.empty() || posting_list.back() != doc_id) {
            posting_list.push_back(doc_id);
        }
    }

}

const std::vector<std::size_t>* SkillIndex::postings(std::string_view word) const {
    // Look up the word in the postings map and return a pointer to its posting list if found
    auto it = postings_.find(std::string(word));
    if (it != postings_.end()) {
        return &it->second;
    }
    return nullptr;
}

std::size_t SkillIndex::word_count() const noexcept {

    // Return the number of unique words in the index.
    return postings_.size();
}

std::vector<std::size_t> SkillIndex::search(std::string_view query, std::size_t k) const {

    std::unordered_map<std::size_t, std::size_t> score;         // doc_id -> count of query words appearing in this doc
    for (auto token : unique_tokens(query)) {
        auto it = postings_.find(std::string(token));
        if (it != postings_.end()) {
            for (auto doc_id : it->second) {
                score[doc_id]++;
            }
        }
    }

    std::vector<std::pair<std::size_t, std::size_t>> scored_docs;       // (count, doc_id) pairs for ranking

    // Convert the score map into a vector of (count, doc_id) pairs for ranking
    for (auto [doc_id, count] : score) {
        scored_docs.emplace_back(count, doc_id);
    }

    auto comp = [](const std::pair<std::size_t, std::size_t>& a,
                   const std::pair<std::size_t, std::size_t>& b) {

        if (a.first != b.first) return a.first < b.first; // lower score is worse
        return a.second > b.second; // larger doc_id is worse
    };

    // Get the top k scored documents according to the comparator
    auto top = top_k(scored_docs, k, comp);
    std::vector<std::size_t> result;

    // Extract the doc_ids from the top k scored documents
    for (auto [count, doc_id] : top) {
        result.push_back(doc_id);
    }
    return result;
}
