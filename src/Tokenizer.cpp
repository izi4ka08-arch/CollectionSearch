#include "Tokenizer.hpp"
#include "../include/DocumentExtractor.hpp"
#include <cwctype>
#include <fstream>
#include <filesystem>
#include <codecvt>
#include <locale>
#include <algorithm>
#include <system_error>
#include <cctype>
#include <type_traits>

namespace {
std::string lowercaseExtension(const std::filesystem::path& path) {
    std::string extension = path.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return extension;
}
}

void Tokenizer::tokenize(const Document& doc, Index& index) {
    for (std::size_t i = 0; i < doc.lines().size(); ++i) {
        std::wstring current_word;
        for (wchar_t c : doc.lines()[i]) {
            if (iswalnum(c) || c == L'_') current_word += static_cast<wchar_t>(towlower(c));
            else {
                if (!current_word.empty()) {
                    index.addWord(current_word, doc.id(), static_cast<int>(i + 1));
                    current_word.clear();
                }
            }
        }

        if (!current_word.empty()) {
            index.addWord(current_word, doc.id(), static_cast<int>(i + 1));
        }
    }
}

std::vector<std::wstring> Tokenizer::tokenizeText(const std::wstring& text) {
    std::vector<std::wstring> tokens;
    std::wstring current_word;
    for (wchar_t c : text) {
        if (iswalnum(c) || c == L'_') current_word += static_cast<wchar_t>(towlower(c));
        else {
            if (!current_word.empty()) {
                tokens.push_back(current_word);
                current_word.clear();
            }
        }
    }
    if (!current_word.empty()) {
        tokens.push_back(current_word);
    }
    return tokens;
}

bool Tokenizer::loadDocumentFromFile(const std::string& filepath, Document& doc, int doc_id) {
    const std::filesystem::path path(std::u8string(filepath.begin(), filepath.end()));
    const auto extension = lowercaseExtension(path);
    std::string content;
    if (extension == ".pdf" || extension == ".docx") {
        if (!document_extraction::extract(path, extension, content)) return false;
    } else {
        std::ifstream file(path, std::ios::binary);
        if (!file) return false;
        content.assign(std::istreambuf_iterator<char>(file), {});
        if (file.bad()) return false;
    }

    // Convert UTF-8 to wstring
    using Utf8Codec = std::conditional_t<sizeof(wchar_t) == 2,
        std::codecvt_utf8_utf16<wchar_t>, std::codecvt_utf8<wchar_t>>;
    std::wstring_convert<Utf8Codec> converter;
    std::wstring wcontent;
    try {
        wcontent = converter.from_bytes(content);
        if (converter.converted() != content.size()) return false;
    } catch (const std::range_error&) {
        return false;
    }
    if (!wcontent.empty() && wcontent.front() == L'\uFEFF') wcontent.erase(0, 1);

    // Split into lines
    std::vector<std::wstring> lines;
    std::wstring current_line;
    for (std::size_t i = 0; i < wcontent.size(); ++i) {
        const wchar_t c = wcontent[i];
        if (c == L'\n' || c == L'\r') {
            lines.push_back(current_line);
            current_line.clear();
            if (c == L'\r' && i + 1 < wcontent.size() && wcontent[i + 1] == L'\n') ++i;
        } else {
            current_line += c;
        }
    }
    if (!current_line.empty()) {
        lines.push_back(current_line);
    }

    // Extract filename as document name
    const auto separator = filepath.find_last_of("/\\");
    const std::string filename = filepath.substr(separator == std::string::npos ? 0 : separator + 1);
    std::wstring name;
    try {
        name = converter.from_bytes(filename);
    } catch (const std::range_error&) {
        return false;
    }

    doc = Document(doc_id, name, lines);
    return true;
}

bool Tokenizer::loadDocumentsFromDirectory(const std::string& dirpath, std::vector<Document>& docs, Index& index) {
    std::filesystem::path dir(std::u8string(dirpath.begin(), dirpath.end()));
    std::error_code ec;
    if (!std::filesystem::exists(dir, ec) || ec || !std::filesystem::is_directory(dir, ec) || ec) {
        return false;
    }

    static const std::vector<std::string> supported = {
        ".txt", ".md", ".cpp", ".hpp", ".h", ".c", ".py", ".cc", ".cxx", ".hh", ".hxx", ".json", ".yaml", ".yml", ".html", ".css", ".js", ".ts", ".pdf", ".docx"
    };
    std::vector<std::filesystem::path> files;
    std::filesystem::recursive_directory_iterator it(dir, std::filesystem::directory_options::skip_permission_denied, ec), end;
    for (; it != end; it.increment(ec)) {
        if (ec) { ec.clear(); continue; }
        if (it->is_regular_file(ec) && !ec) {
            const std::string ext = lowercaseExtension(it->path());
            if (std::find(supported.begin(), supported.end(), ext) != supported.end()) files.push_back(it->path());
        }
    }
    std::sort(files.begin(), files.end());
    int doc_id = index.getNextDocumentId();
    int loaded = 0;
    for (const auto& path : files) {
        const auto utf8_path = path.u8string();
        const std::string path_bytes(utf8_path.begin(), utf8_path.end());
        Document doc(doc_id, L"", {});
        if (!loadDocumentFromFile(path_bytes, doc, doc_id)) continue;
        index.registerDocument(doc.id(), doc.name(), doc.lines());
        tokenize(doc, index);
        docs.push_back(std::move(doc));
        ++doc_id;
        ++loaded;
    }
    return loaded > 0;
}
