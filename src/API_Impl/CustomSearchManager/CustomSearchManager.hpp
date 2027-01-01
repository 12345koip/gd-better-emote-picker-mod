#pragma once
#include <Geode/Geode.hpp>

namespace BetterEmotePicker::API::Internal {
    class CustomSearchManager final {
        private:
            //search tag against absolute indices
            std::unordered_map<std::string, std::vector<int>> m_customSearchEntries {};

            CustomSearchManager() = default;

        public:
            static CustomSearchManager* GetSingleton() {
                static CustomSearchManager singleton;
                return &singleton;
            }

            bool HasEntryForName(const std::string& name) const;
            geode::Result<> AddEntryForName(std::string tag, std::vector<int> entries);
            geode::Result<std::vector<int>&> EntryForTag(const std::string& tag);
            std::unordered_map<std::string, std::vector<int>>& GetAllCustomSearchTagEntries();
    };
}