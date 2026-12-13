#ifndef COLLECTONSEARCH_DOCUMENT_HPP
#define COLLECTONSEARCH_DOCUMENT_HPP
#include <string>
#include <vector>


class Document {
private:
    int id_;
    std::wstring name_;
    std::vector<std::wstring> lines_;
public:
    Document(int id, std::wstring name, std::vector<std::wstring> lines);

    [[nodiscard]] int id() const;
    [[nodiscard]] const std::wstring& name() const;
    [[nodiscard]] const std::vector<std::wstring>& lines() const;
};


#endif //COLLECTONSEARCH_DOCUMENT_HPP