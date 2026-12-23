#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace tvc {

// Extract a JSON string value for the first occurrence of "key" at any depth.
// Returns false if the key is missing or the value is not a string.
bool JsonFindString(std::string_view json, std::string_view key, std::string& out);

// Collect every string value of "key" in document order.
void JsonFindAllStrings(std::string_view json, std::string_view key, std::vector<std::string>& out);

// OpenAI-style choices[0].message.content, ignoring reasoning_content.
bool JsonOpenAiContent(std::string_view json, std::string& out);

// DeepL translations[].text or Azure [].translations[].text
bool JsonTranslationTexts(std::string_view json, std::vector<std::string>& out);

}  // namespace tvc
