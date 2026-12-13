#ifndef COLLECTONSEARCH_TOKENIZER_HPP
#define COLLECTONSEARCH_TOKENIZER_HPP

#include "Document.hpp"
#include "Index.hpp"
#include <string>
#include <vector>

class Tokenizer {
public:
    static void tokenize(const Document& doc, Index& index);
    static std::vector<std::wstring> tokenizeText(const std::wstring& text);
    static bool loadDocumentFromFile(const std::string& filepath, Document& doc, int doc_id);
    static bool loadDocumentsFromDirectory(const std::string& dirpath, std::vector<Document>& docs, Index& index);
};


#endif //COLLECTONSEARCH_TOKENIZER_HPP