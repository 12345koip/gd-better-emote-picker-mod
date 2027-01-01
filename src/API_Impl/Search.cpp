#define GEODE_DEFINE_EVENT_EXPORTS
#include "include/Search.hpp"
#include "src/Search/VanillaEmoteTags.hpp"
#include "CustomSearchManager/CustomSearchManager.hpp"

using namespace BetterEmotePicker;
using namespace BetterEmotePicker::API::Internal;
using namespace geode::prelude;

Result<> API::AddSearchTag(std::string tag, std::vector<int> entries) {
    auto* searchManager = CustomSearchManager::GetSingleton();
    return searchManager->AddEntryForName(std::move(tag), std::move(entries));
}

bool API::SearchTagExists(const std::string& tag) {
    const auto* searchManager = CustomSearchManager::GetSingleton();
    return searchManager->HasEntryForName(tag) || g_emoteTagsMap.contains(tag);
}

bool API::IsVanillaSearchTag(const std::string& tag) {
    return g_emoteTagsMap.contains(tag);
}

bool API::IsCustomSearchTag(const std::string& tag) {
    const auto* searchManager = CustomSearchManager::GetSingleton();
    return searchManager->HasEntryForName(tag);
}

Result<std::vector<int>&> API::GetListForCustomTag(const std::string& tag) {
    auto* searchManager = CustomSearchManager::GetSingleton();
    return searchManager->EntryForTag(tag);
}