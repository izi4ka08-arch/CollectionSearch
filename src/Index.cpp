#include "Index.hpp"
#include <algorithm>
#include <cmath>

void Index::addWord(const std::wstring& word, int documentId, int stringNum) {
    auto& entries = data_[word];
    for (auto& entry : entries) {
        if (entry.document_id == documentId && entry.line_num == stringNum) {
            ++entry.count;
            return;
        }
    }
    entries.push_back({documentId, stringNum, 1});
}

std::vector<int> Index::getDocuments(const std::wstring& word) const {
    if (const auto it = data_.find(word); it != data_.end()) {
        std::vector<int> result;
        for (const auto& entry : it->second) {
            if (std::ranges::find(result, entry.document_id) == result.end()) {
                result.push_back(entry.document_id);
            }
        }
        std::sort(result.begin(), result.end());
        return result;
    }
    else {
        return {};
    }
}

const std::vector<WordInfo>* Index::getWordInfo(const std::wstring& word) const {
    if (data_.contains(word)) {
        return &data_.at(word);
    }
    return nullptr;
}

int Index::getTotalDocs() const {
    return static_cast<int>(doc_names_.size());
}

int Index::getNextDocumentId() const {
    return doc_names_.empty() ? 0 : doc_names_.rbegin()->first + 1;
}

const std::wstring& Index::getDocName(int doc_id) const {
    static const std::wstring empty;
    auto it = doc_names_.find(doc_id);
    return (it != doc_names_.end()) ? it->second : empty;
}

const std::vector<std::wstring>& Index::getDocLines(int doc_id) const {
    static const std::vector<std::wstring> empty;
    auto it = doc_lines_.find(doc_id);
    return (it != doc_lines_.end()) ? it->second : empty;
}

void Index::registerDocument(int doc_id, const std::wstring& name, const std::vector<std::wstring>& lines) {
    doc_names_[doc_id] = name;
    doc_lines_[doc_id] = lines;
}

int Index::getDocLineCount(int doc_id) const {
    auto it = doc_lines_.find(doc_id);
    return (it != doc_lines_.end()) ? static_cast<int>(it->second.size()) : 0;
}

int Index::getWordDocFrequency(const std::wstring& word) const {
    if (const auto it = data_.find(word); it != data_.end()) {
        std::vector<int> docs;
        for (const auto& entry : it->second) {
            if (std::ranges::find(docs, entry.document_id) == docs.end()) {
                docs.push_back(entry.document_id);
            }
        }
        return static_cast<int>(docs.size());
    }
    return 0;
}
