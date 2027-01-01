#pragma once

#include <Geode/Geode.hpp>

namespace BetterEmotePicker::Search {
    std::vector<int> GetEmotesMatchingSearch(const std::string& searchQuery, const bool doCustomEmotes);
}