#ifndef COLLECTONSEARCH_SEARCHENGINE_HPP
#define COLLECTONSEARCH_SEARCHENGINE_HPP
#include <string>
#include <vector>
#include <map>
#include "Index.hpp"

struct SearchResult {
    int doc_id;
    double score;
    std::vector<std::pair<int, std::wstring>> snippets; // line_num, line_text
};

class SearchEngine {
public:
    // Boolean search: supports "word1 AND word2", "word1 OR word2", "word1 word2" (implicit AND)
    [[nodiscard]] static std::vector<int> searchBoolean(const std::wstring& query, const Index& index);

    // Ranked search with TF-IDF scoring
    [[nodiscard]] static std::vector<SearchResult> searchRanked(const std::wstring& query, const Index& index, int top_k = 10);

    // Simple single-word search (backward compatibility)
    [[nodiscard]] static std::vector<int> search(const std::wstring& query, const Index& index);

private:
    [[nodiscard]] static std::vector<std::wstring> parseQuery(const std::wstring& query);
    [[nodiscard]] static std::vector<int> intersect(const std::vector<int>& a, const std::vector<int>& b);
    [[nodiscard]] static std::vector<int> unionDocs(const std::vector<int>& a, const std::vector<int>& b);
    [[nodiscard]] static double computeTFIDF(const std::wstring& word, int doc_id, const Index& index);
    [[nodiscard]] static std::vector<std::pair<int, std::wstring>> generateSnippets(int doc_id, const std::vector<std::wstring>& query_terms, const Index& index, int max_snippets = 3);
};


#endif //COLLECTONSEARCH_SEARCHENGINE_HPP