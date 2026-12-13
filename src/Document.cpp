#include "Document.hpp"
#include <utility>

Document::Document(int id, std::wstring name, std::vector<std::wstring> lines)
    : id_(id), name_(std::move(name)), lines_(std::move(lines)){}

int Document::id() const {
    return id_;
}

const std::wstring& Document::name() const {
    return name_;
}

const std::vector<std::wstring>& Document::lines() const {
    return lines_;
}


