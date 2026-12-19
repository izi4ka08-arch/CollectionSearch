#include "../include/DocumentExtractor.hpp"

#include "miniz.h"
#include "tinyxml2.h"

#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <memory>
#include <string_view>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace document_extraction {
namespace {
constexpr std::size_t max_text_size = 64 * 1024 * 1024;
constexpr std::uintmax_t max_archive_size = 256 * 1024 * 1024;

#ifdef COLLECTIONSEARCH_DEFAULT_PDFTOTEXT
std::filesystem::path configuredPdfTool() {
    const std::string bytes = COLLECTIONSEARCH_DEFAULT_PDFTOTEXT;
    const std::filesystem::path path(std::u8string(bytes.begin(), bytes.end()));
    std::error_code error;
    return std::filesystem::is_regular_file(path, error) ? path : std::filesystem::path{};
}
#endif

std::string_view localName(const char* name) {
    const std::string_view value(name);
    const auto colon = value.find(':');
    return colon == std::string_view::npos ? value : value.substr(colon + 1);
}

void appendWordText(const tinyxml2::XMLElement* element, std::string& text) {
    const auto name = localName(element->Name());
    if (name == "del" || name == "instrText") return;
    if (name == "t") {
        if (const char* value = element->GetText()) text += value;
        return;
    }
    if (name == "tab") text += '\t';
    if (name == "br" || name == "cr") text += '\n';
    for (auto* child = element->FirstChildElement(); child; child = child->NextSiblingElement()) {
        appendWordText(child, text);
    }
    if (name == "p") text += '\n';
}

bool extractDocx(const std::filesystem::path& path, std::string& text) {
    std::error_code error;
    const auto size = std::filesystem::file_size(path, error);
    if (error || size > max_archive_size) return false;
    std::ifstream input(path, std::ios::binary);
    if (!input) return false;
    const std::vector<char> archive((std::istreambuf_iterator<char>(input)), {});
    mz_zip_archive zip{};
    if (!mz_zip_reader_init_mem(&zip, archive.data(), archive.size(), 0)) return false;
    struct ZipGuard {
        mz_zip_archive* zip;
        ~ZipGuard() { mz_zip_reader_end(zip); }
    } guard{&zip};

    const int index = mz_zip_reader_locate_file(&zip, "word/document.xml", nullptr, 0);
    mz_zip_archive_file_stat stat{};
    if (index < 0 || !mz_zip_reader_file_stat(&zip, static_cast<mz_uint>(index), &stat) ||
        stat.m_uncomp_size > max_text_size) return false;
    std::size_t xml_size = 0;
    std::unique_ptr<void, decltype(&mz_free)> xml(
        mz_zip_reader_extract_to_heap(&zip, static_cast<mz_uint>(index), &xml_size, 0), &mz_free);
    if (!xml) return false;
    tinyxml2::XMLDocument document;
    if (document.Parse(static_cast<const char*>(xml.get()), xml_size) != tinyxml2::XML_SUCCESS) return false;
    auto* root = document.RootElement();
    if (!root || localName(root->Name()) != "document") return false;
    appendWordText(root, text);
    return true;
}

#ifdef _WIN32
bool extractPdf(const std::filesystem::path& path, std::string& text) {
    const wchar_t* configured = _wgetenv(L"COLLECTIONSEARCH_PDFTOTEXT");
    std::wstring executable = configured && *configured ? configured : L"pdftotext.exe";
#ifdef COLLECTIONSEARCH_DEFAULT_PDFTOTEXT
    if (!configured || !*configured) {
        const auto path_to_tool = configuredPdfTool();
        if (!path_to_tool.empty()) executable = path_to_tool.wstring();
    }
#endif
    // Windows paths cannot contain quotes. An absolute input path also avoids option parsing.
    std::wstring command = L"\"" + executable + L"\" -enc UTF-8 -nopgbrk \"" +
        std::filesystem::absolute(path).wstring() + L"\" -";
    SECURITY_ATTRIBUTES security{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    HANDLE read_pipe = nullptr, write_pipe = nullptr;
    if (!CreatePipe(&read_pipe, &write_pipe, &security, 0)) return false;
    SetHandleInformation(read_pipe, HANDLE_FLAG_INHERIT, 0);
    HANDLE null_handle = CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (null_handle == INVALID_HANDLE_VALUE) {
        CloseHandle(read_pipe);
        CloseHandle(write_pipe);
        return false;
    }
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = null_handle;
    startup.hStdError = null_handle;
    startup.hStdOutput = write_pipe;
    PROCESS_INFORMATION process{};
    const BOOL started = CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE,
        CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process);
    CloseHandle(write_pipe);
    CloseHandle(null_handle);
    if (!started) {
        CloseHandle(read_pipe);
        return false;
    }
    char buffer[8192];
    DWORD count = 0;
    bool within_limit = true;
    while (ReadFile(read_pipe, buffer, sizeof(buffer), &count, nullptr) && count) {
        if (text.size() + count > max_text_size) {
            within_limit = false;
            TerminateProcess(process.hProcess, 1);
            break;
        }
        text.append(buffer, count);
    }
    CloseHandle(read_pipe);
    WaitForSingleObject(process.hProcess, INFINITE);
    DWORD exit_code = 1;
    GetExitCodeProcess(process.hProcess, &exit_code);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return within_limit && exit_code == 0;
}
#else
bool extractPdf(const std::filesystem::path& path, std::string& text) {
    const char* configured = std::getenv("COLLECTIONSEARCH_PDFTOTEXT");
    std::string executable = configured && *configured ? configured : "pdftotext";
#ifdef COLLECTIONSEARCH_DEFAULT_PDFTOTEXT
    if (!configured || !*configured) {
        const auto path_to_tool = configuredPdfTool();
        if (!path_to_tool.empty()) executable = path_to_tool.string();
    }
#endif
    const std::string input = std::filesystem::absolute(path).string();
    int pipes[2];
    if (pipe(pipes) != 0) return false;
    const pid_t child = fork();
    if (child == 0) {
        close(pipes[0]);
        if (dup2(pipes[1], STDOUT_FILENO) < 0) _exit(1);
        close(pipes[1]);
        execlp(executable.c_str(), executable.c_str(), "-enc", "UTF-8", "-nopgbrk", input.c_str(), "-", nullptr);
        _exit(1);
    }
    close(pipes[1]);
    if (child < 0) {
        close(pipes[0]);
        return false;
    }
    char buffer[8192];
    bool success = true;
    for (;;) {
        const auto count = read(pipes[0], buffer, sizeof(buffer));
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) {
            if (count < 0) success = false;
            break;
        }
        if (text.size() + static_cast<std::size_t>(count) > max_text_size) {
            success = false;
            break;
        }
        text.append(buffer, static_cast<std::size_t>(count));
    }
    close(pipes[0]);
    int status = 0;
    while (waitpid(child, &status, 0) < 0) {
        if (errno != EINTR) return false;
    }
    return success && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}
#endif
} // namespace

bool extract(const std::filesystem::path& path, const std::string& extension, std::string& text) {
    std::string extracted;
    const bool success = extension == ".docx" ? extractDocx(path, extracted)
        : extension == ".pdf" && extractPdf(path, extracted);
    if (success) text = std::move(extracted);
    return success;
}
} // namespace document_extraction
