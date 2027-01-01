#include "Search.hpp"
#include "VanillaEmoteTags.hpp"
#include "src/API_Impl/CustomSearchManager/CustomSearchManager.hpp"
#include <Geode/Geode.hpp>
#include <kx_.custom-emotes-api/ExtendedCompatibility.hpp>

using namespace geode::prelude;
using namespace BetterEmotePicker;
using namespace BetterEmotePicker::API::Internal;

//TODO: fucking optimise this PLEASE
std::vector<int> Search::GetEmotesMatchingSearch(std::string_view searchQuery, const bool doCustomEmotes) {
    if (searchQuery.empty()) return {}; //no point populating it if it's not going to be used.
    std::vector<int> out {};

    for (const auto& [tag, matchingIndices]: g_emoteTagsMap) {
        if (tag.find(searchQuery) != std::string::npos)
            out.insert(out.end(), matchingIndices.begin(), matchingIndices.end());
    }

    for (int i = 0; i < EmoteSprite::defCount(); ++i) {
        auto* def = EmoteSprite::defAtIndex(i);
        if (!def || !def->m_name) continue;

        const std::string_view name = def->m_name;
        if (name.find(searchQuery) != std::string::npos)
            out.push_back(def->m_particleIndex);
    }

    for (const auto& [tag, matchingIndices]: CustomSearchManager::GetSingleton()->GetAllCustomSearchTagEntries()) {
        if (tag.find(searchQuery) != std::string::npos)
            out.insert(out.end(), matchingIndices.begin(), matchingIndices.end());
    }


    //add custom emotes which match the query by name
    if (doCustomEmotes) {
        for (const auto* container: CustomEmotes::ExtendedCompatibility::GetAllCustomEmoteContainers()) {
            for (const auto* def: container->GetAllCustomEmoteDefs()) {
                if (def->GetName().find(searchQuery) != std::string::npos)
                    out.push_back(def->GetAbsoluteParticleIndex());
            }
        }
    }



    std::ranges::sort(out);
    const auto uniqueEnd = std::ranges::unique(out).begin();
    out.erase(uniqueEnd, out.end());

    return out;
}