#include "CustomSearchManager.hpp"

using namespace BetterEmotePicker::API::Internal;
using namespace BetterEmotePicker;
using namespace geode::prelude;

bool CustomSearchManager::HasEntryForName(const std::string& name) const {
    return this->m_customSearchEntries.contains(geode::utils::string::toLower(name));
}

Result<> CustomSearchManager::AddEntryForName(std::string tag, std::vector<int> entries) {
    tag = geode::utils::string::toLower(tag);
    if (this->m_customSearchEntries.contains(tag))
        return Err("search tag entry '{}' already exists", tag);

    this->m_customSearchEntries.emplace(std::move(tag), std::move(entries));
    return Ok();
}

Result<std::vector<int>&> CustomSearchManager::EntryForTag(const std::string& tag) {
    auto lowered = geode::utils::string::toLower(tag);
    if (!this->m_customSearchEntries.contains(lowered))
        return Err("no entry for tag '{}' found", lowered);

    return Ok(this->m_customSearchEntries.at(lowered));
}

std::unordered_map<std::string, std::vector<int>>& CustomSearchManager::GetAllCustomSearchTagEntries() {
    return this->m_customSearchEntries;
}