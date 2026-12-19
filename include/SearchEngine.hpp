#ifndef COLLECTONSEARCH_SEARCHENGINE_HPP
#define COLLECTONSEARCH_SEARCHENGINE_HPP
#include <string>
#include <vector>
#include <memory>
#include <utility>
#include "Index.hpp"

struct SearchResult {
    int doc_id;
    double score;
    std::vector<std::pair<int, std::wstring>> snippets; // line_num, line_text
};

// Search strategies share a result type so callers can switch algorithms at runtime.
class SearchStrategy {
public:
    virtual ~SearchStrategy() = default;
    [[nodiscard]] virtual std::vector<SearchResult> search(
        const std::wstring& query, const Index& index, int limit) const = 0;
};

class BooleanSearchStrategy final : public SearchStrategy {
public:
    [[nodiscard]] std::vector<SearchResult> search(
        const std::wstring& query, const Index& index, int limit) const override;
};

class RankedSearchStrategy final : public SearchStrategy {
public:
    [[nodiscard]] std::vector<SearchResult> search(
        const std::wstring& query, const Index& index, int limit) const override;
};

class SearchEngine {
public:
    explicit SearchEngine(std::unique_ptr<SearchStrategy> strategy);
    void setStrategy(std::unique_ptr<SearchStrategy> strategy);
    [[nodiscard]] std::vector<SearchResult> search(
        const std::wstring& query, const Index& index, int limit = 10) const;

private:
    std::unique_ptr<SearchStrategy> strategy_;
};


#endif //COLLECTONSEARCH_SEARCHENGINE_HPP
