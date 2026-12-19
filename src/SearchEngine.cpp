#include "SearchEngine.hpp"
#include <algorithm>
#include <cmath>
#include <cwctype>
#include <stdexcept>
#include <utility>

namespace {

std::vector<std::wstring> parseQuery(const std::wstring& query) {
    std::vector<std::wstring> tokens;
    std::wstring current;
    for (wchar_t c : query) {
        if (iswalnum(c) || c == L'_') {
            current += static_cast<wchar_t>(towlower(c));
        } else {
            if (!current.empty()) {
                tokens.push_back(current);
                current.clear();
            }
        }
    }
    if (!current.empty()) tokens.push_back(current);
    return tokens;
}

std::vector<int> intersect(const std::vector<int>& a, const std::vector<int>& b) {
    std::vector<int> result;
    std::size_t i = 0, j = 0;
    while (i < a.size() && j < b.size()) {
        if (a[i] == b[j]) {
            result.push_back(a[i]);
            ++i; ++j;
        } else if (a[i] < b[j]) {
            ++i;
        } else {
            ++j;
        }
    }
    return result;
}

std::vector<int> unionDocs(const std::vector<int>& a, const std::vector<int>& b) {
    std::vector<int> result = a;
    for (int id : b) {
        if (std::ranges::find(result, id) == result.end()) {
            result.push_back(id);
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<int> evaluateBooleanQuery(const std::wstring& query, const Index& index) {
    std::vector<std::wstring> tokens = parseQuery(query);
    if (tokens.empty()) return {};

    bool use_and = true;
    std::vector<int> result;
    bool has_term = false;

    for (std::size_t i = 0; i < tokens.size(); ++i) {
        const std::wstring& token = tokens[i];
        if (token == L"and" || token == L"и") {
            use_and = true;
            continue;
        } else if (token == L"or" || token == L"или") {
            use_and = false;
            continue;
        }

        std::vector<int> docs = index.getDocuments(token);
        if (!has_term) {
            result = docs;
            has_term = true;
        } else if (use_and) {
            result = intersect(result, docs);
        } else {
            result = unionDocs(result, docs);
        }
    }
    return result;
}

double computeTFIDF(const std::wstring& word, int doc_id, const Index& index) {
    const auto* word_info = index.getWordInfo(word);
    if (!word_info) return 0.0;

    // TF: term frequency in this document
    int tf = 0;
    for (const auto& entry : *word_info) {
        if (entry.document_id == doc_id) {
            tf += entry.count;
        }
    }
    if (tf == 0) return 0.0;

    // IDF: inverse document frequency
    int df = index.getWordDocFrequency(word);
    int N = index.getTotalDocs();
    if (df == 0 || N == 0) return 0.0;

    // Smoothed IDF remains positive even when every document contains the term.
    const double idf = std::log(1.0 + (static_cast<double>(N - df) + 0.5) /
                                      (static_cast<double>(df) + 0.5));
    return (1.0 + std::log(static_cast<double>(tf))) * idf;
}

std::vector<std::pair<int, std::wstring>> generateSnippets(int doc_id, const std::vector<std::wstring>& query_terms, const Index& index, int max_snippets = 3) {
    const auto& lines = index.getDocLines(doc_id);
    std::vector<std::pair<int, std::wstring>> snippets;

    for (std::size_t i = 0; i < lines.size() && snippets.size() < static_cast<std::size_t>(max_snippets); ++i) {
        const std::wstring& line = lines[i];
        const auto line_terms = parseQuery(line);
        bool contains_query = false;
        for (const auto& term : query_terms) {
            if (std::ranges::find(line_terms, term) != line_terms.end()) {
                contains_query = true;
                break;
            }
        }

        if (contains_query) {
            snippets.emplace_back(static_cast<int>(i + 1), line);
        }
    }
    return snippets;
}

} // namespace

std::vector<SearchResult> RankedSearchStrategy::search(const std::wstring& query, const Index& index, int top_k) const {
    if (top_k <= 0) return {};
    std::vector<std::wstring> terms = parseQuery(query);
    if (terms.empty()) return {};
    std::sort(terms.begin(), terms.end());
    terms.erase(std::unique(terms.begin(), terms.end()), terms.end());

    // Get candidate documents (union of all terms)
    std::vector<int> candidates;
    for (const auto& term : terms) {
        std::vector<int> docs = index.getDocuments(term);
        candidates = unionDocs(candidates, docs);
    }

    // Score each candidate
    std::vector<SearchResult> results;
    for (int doc_id : candidates) {
        double score = 0.0;
        for (const auto& term : terms) {
            score += computeTFIDF(term, doc_id, index);
        }
        if (score > 0) {
            SearchResult res;
            res.doc_id = doc_id;
            res.score = score;
            res.snippets = generateSnippets(doc_id, terms, index);
            results.push_back(res);
        }
    }

    // Sort by score descending
    std::sort(results.begin(), results.end(),
              [](const SearchResult& a, const SearchResult& b) {
                  if (a.score != b.score) return a.score > b.score;
                  return a.doc_id < b.doc_id;
              });

    if (static_cast<int>(results.size()) > top_k) {
        results.resize(top_k);
    }
    return results;
}

std::vector<SearchResult> BooleanSearchStrategy::search(
    const std::wstring& query, const Index& index, int limit) const {
    if (limit <= 0) return {};
    const auto ids = evaluateBooleanQuery(query, index);
    std::vector<SearchResult> results;
    for (int id : ids) {
        if (results.size() >= static_cast<std::size_t>(limit)) break;
        results.push_back({id, 0.0, {}});
    }
    return results;
}

SearchEngine::SearchEngine(std::unique_ptr<SearchStrategy> strategy) {
    setStrategy(std::move(strategy));
}

void SearchEngine::setStrategy(std::unique_ptr<SearchStrategy> strategy) {
    if (!strategy) throw std::invalid_argument("Search strategy must not be null");
    strategy_ = std::move(strategy);
}

std::vector<SearchResult> SearchEngine::search(
    const std::wstring& query, const Index& index, int limit) const {
    return strategy_->search(query, index, limit);
}
