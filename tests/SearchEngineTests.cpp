#include "Document.hpp"
#include "Index.hpp"
#include "SearchEngine.hpp"
#include "Tokenizer.hpp"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <clocale>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {

void testSearchAndRanking() {
    Index index;
    const Document first(0, L"first", {L"Alpha common common", L"beta", L"cartography"});
    const Document second(1, L"second", {L"common beta", L"art"});
    const Document third(2, L"third", {L"alpha common"});

    for (const auto* doc : {&first, &second, &third}) {
        index.registerDocument(doc->id(), doc->name(), doc->lines());
        Tokenizer::tokenize(*doc, index);
    }

    assert((SearchEngine::search(L"ALPHA", index) == std::vector<int>{0, 2}));
    assert(SearchEngine::searchBoolean(L"absent AND alpha", index).empty());
    assert((SearchEngine::searchBoolean(L"absent OR beta", index) == std::vector<int>{0, 1}));

    const auto ubiquitous = SearchEngine::searchRanked(L"common", index);
    assert(ubiquitous.size() == 3);
    assert(std::all_of(ubiquitous.begin(), ubiquitous.end(), [](const SearchResult& result) {
        return result.score > 0.0;
    }));

    const auto snippets = SearchEngine::searchRanked(L"art", index);
    assert(snippets.size() == 1);
    assert(snippets.front().doc_id == 1);
    assert(snippets.front().snippets.size() == 1);
    assert(snippets.front().snippets.front().second == L"art");

    const auto tokens = Tokenizer::tokenizeText(L"Access_token v2 КОД");
    assert((tokens == std::vector<std::wstring>{L"access_token", L"v2", L"код"}));
}

void testRecursiveUtf8LoadingAndAppending() {
    const auto unique = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto root = std::filesystem::temp_directory_path() /
        ("collectionsearch_test_" + std::to_string(unique));
    const auto nested = root / "nested";
    std::filesystem::create_directories(nested);

    const auto first_path = root / std::filesystem::path(std::u8string(u8"первый.TXT"));
    const auto second_path = nested / std::filesystem::path(std::u8string(u8"второй.md"));
    {
        std::ofstream first(first_path, std::ios::binary);
        first << "UTF8 alpha\r\nbeta\r\n";
        std::ofstream second(second_path, std::ios::binary);
        second << "nested gamma\n";
    }

    const auto toUtf8 = [](const std::filesystem::path& path) {
        const auto value = path.u8string();
        return std::string(value.begin(), value.end());
    };

    Index index;
    std::vector<Document> docs;
    assert(Tokenizer::loadDocumentsFromDirectory(toUtf8(root), docs, index));
    assert(docs.size() == 2);
    assert(index.getTotalDocs() == 2);
    assert(docs.front().id() == 0);
    assert(docs.back().id() == 1);
    const auto crlf_doc = std::find_if(docs.begin(), docs.end(), [](const Document& doc) {
        return std::find(doc.lines().begin(), doc.lines().end(), L"beta") != doc.lines().end();
    });
    assert(crlf_doc != docs.end());
    assert(crlf_doc->lines().size() == 2);
    const auto nested_doc = std::find_if(docs.begin(), docs.end(), [](const Document& doc) {
        return std::find(doc.lines().begin(), doc.lines().end(), L"nested gamma") != doc.lines().end();
    });
    assert(nested_doc != docs.end());
    assert(nested_doc->name().size() == 9);
    assert(nested_doc->name().substr(6) == L".md");
    assert((SearchEngine::search(L"gamma", index) == std::vector<int>{nested_doc->id()}));

    std::vector<Document> appended;
    assert(Tokenizer::loadDocumentsFromDirectory(toUtf8(root), appended, index));
    assert(appended.size() == 2);
    assert(appended.front().id() == 2);
    assert(appended.back().id() == 3);
    assert(index.getTotalDocs() == 4);

    std::error_code cleanup_error;
    std::filesystem::remove_all(root, cleanup_error);
}

} // namespace

int main() {
    std::setlocale(LC_ALL, "");
    testSearchAndRanking();
    testRecursiveUtf8LoadingAndAppending();
}
