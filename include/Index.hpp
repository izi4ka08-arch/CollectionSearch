#ifndef COLLECTONSEARCH_INDEX_HPP
#define COLLECTONSEARCH_INDEX_HPP

#include <unordered_map>
#include <vector>
#include <string>
#include <map>

struct WordInfo {
    int document_id;
    int line_num;
    int count;
};

class Index {
private:
    std::unordered_map<std::wstring, std::vector<WordInfo>> data_;
    std::map<int, std::wstring> doc_names_; // doc_id -> name
    std::map<int, std::vector<std::wstring>> doc_lines_; // doc_id -> lines
public:
    void addWord(const std::wstring& word, int documentId, int stringNum);
    [[nodiscard]] std::vector<int> getDocuments(const std::wstring& word) const;
    [[nodiscard]] const std::vector<WordInfo>* getWordInfo(const std::wstring& word) const;
    [[nodiscard]] int getTotalDocs() const;
    [[nodiscard]] int getNextDocumentId() const;
    [[nodiscard]] const std::wstring& getDocName(int doc_id) const;
    [[nodiscard]] const std::vector<std::wstring>& getDocLines(int doc_id) const;
    void registerDocument(int doc_id, const std::wstring& name, const std::vector<std::wstring>& lines);
    [[nodiscard]] int getDocLineCount(int doc_id) const;
    [[nodiscard]] int getWordDocFrequency(const std::wstring& word) const;
};


#endif //COLLECTONSEARCH_INDEX_HPP
