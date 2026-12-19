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
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

std::string utf8Path(const std::filesystem::path& path) {
    const auto value = path.u8string();
    return std::string(value.begin(), value.end());
}

void testDocxExtraction() {
    const auto unique = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto root = std::filesystem::temp_directory_path() /
        ("collectionsearch_docx_" + std::to_string(unique));
    std::filesystem::create_directories(root);
    std::filesystem::copy_file(std::filesystem::path(TEST_FIXTURE_DIR) / "sample.docx", root / "sample.DOCX");
    { std::ofstream invalid(root / "broken.docx", std::ios::binary); invalid << "not a zip"; }

    Document doc(0, L"", {});
    assert(!Tokenizer::loadDocumentFromFile(utf8Path(root / "broken.docx"), doc, 0));
    Index index;
    std::vector<Document> docs;
    assert(Tokenizer::loadDocumentsFromDirectory(utf8Path(root), docs, index));
    assert(docs.size() == 1 && index.getTotalDocs() == 1);
    assert(docs.front().lines().size() == 3);
    assert(docs.front().lines()[0] == L"docxneedle & данные");
    assert(docs.front().lines()[1] == L"second\tline");
    SearchEngine engine(std::make_unique<BooleanSearchStrategy>());
    assert(engine.search(L"docxneedle", index).size() == 1);
    std::error_code error;
    std::filesystem::remove_all(root, error);
}

void testPdfExtraction() {
    const auto unique = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto root = std::filesystem::temp_directory_path() /
        ("collectionsearch_pdf_" + std::to_string(unique));
    std::filesystem::create_directories(root);
    const auto file = root / std::filesystem::path(std::u8string(u8"проверка & test.PDF"));
    std::filesystem::copy_file(std::filesystem::path(TEST_FIXTURE_DIR) / "sample.pdf", file);
    Index index;
    std::vector<Document> docs;
    assert(Tokenizer::loadDocumentsFromDirectory(utf8Path(root), docs, index));
    assert(docs.size() == 1);
    SearchEngine engine(std::make_unique<RankedSearchStrategy>());
    const auto results = engine.search(L"pdfneedle", index);
    assert(results.size() == 1 && !results.front().snippets.empty());
    std::error_code error;
    std::filesystem::remove_all(root, error);
}

void testPolymorphicSearch() {
    Index index;
    const Document first(0, L"first", {L"alpha alpha"});
    const Document second(1, L"second", {L"alpha"});
    for (const Document* doc : {&first, &second}) {
        index.registerDocument(doc->id(), doc->name(), doc->lines());
        Tokenizer::tokenize(*doc, index);
    }
    SearchEngine engine(std::make_unique<BooleanSearchStrategy>());
    const auto boolean = engine.search(L"alpha", index, 1);
    assert(boolean.size() == 1 && boolean.front().doc_id == 0 && boolean.front().score == 0.0);
    engine.setStrategy(std::make_unique<RankedSearchStrategy>());
    const auto ranked = engine.search(L"alpha", index);
    assert(ranked.size() == 2 && ranked.front().doc_id == 0 && ranked.front().score > 0.0);
    assert(!ranked.front().snippets.empty());
    assert(engine.search(L"alpha", index, 0).empty());
    bool rejected = false;
    try { engine.setStrategy(nullptr); } catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
    assert(engine.search(L"alpha", index).size() == 2);
}

void testSearchAndRanking() {
    Index index;
    const Document first(0, L"first", {L"Alpha common common", L"beta", L"cartography"});
    const Document second(1, L"second", {L"common beta", L"art"});
    const Document third(2, L"third", {L"alpha common"});

    for (const auto* doc : {&first, &second, &third}) {
        index.registerDocument(doc->id(), doc->name(), doc->lines());
        Tokenizer::tokenize(*doc, index);
    }

    SearchEngine engine(std::make_unique<BooleanSearchStrategy>());
    const auto ids = [](const std::vector<SearchResult>& results) {
        std::vector<int> values;
        for (const auto& result : results) values.push_back(result.doc_id);
        return values;
    };
    assert((ids(engine.search(L"ALPHA", index)) == std::vector<int>{0, 2}));
    assert(engine.search(L"absent AND alpha", index).empty());
    assert((ids(engine.search(L"absent OR beta", index)) == std::vector<int>{0, 1}));

    engine.setStrategy(std::make_unique<RankedSearchStrategy>());
    const auto ubiquitous = engine.search(L"common", index);
    assert(ubiquitous.size() == 3);
    assert(std::all_of(ubiquitous.begin(), ubiquitous.end(), [](const SearchResult& result) {
        return result.score > 0.0;
    }));

    const auto snippets = engine.search(L"art", index);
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
    SearchEngine engine(std::make_unique<BooleanSearchStrategy>());
    const auto matches = engine.search(L"gamma", index);
    assert(matches.size() == 1 && matches.front().doc_id == nested_doc->id());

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

int main(int argc, char** argv) {
    std::setlocale(LC_ALL, "");
    if (argc > 1 && std::string(argv[1]) == "--pdf") {
        testPdfExtraction();
        return 0;
    }
    testSearchAndRanking();
    testPolymorphicSearch();
    testRecursiveUtf8LoadingAndAppending();
    testDocxExtraction();
}
