#pragma once

#include <Geode/Geode.hpp>

namespace BetterEmotePicker::Search {
    std::vector<int> GetEmotesMatchingSearch(std::string_view searchQuery, const bool doCustomEmotes);
}