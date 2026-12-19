#pragma once

#include <filesystem>
#include <string>

namespace document_extraction {
// Extract UTF-8 text from a PDF or DOCX file. Returns false on failure.
bool extract(const std::filesystem::path& path, const std::string& extension, std::string& text);
}
