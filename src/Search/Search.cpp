#include "Search.hpp"
#include "VanillaEmoteTags.hpp"
#include "src/API_Impl/CustomSearchManager/CustomSearchManager.hpp"
#include <Geode/Geode.hpp>
#include <kx_.custom-emotes-api/ExtendedCompatibility.hpp>

using namespace geode::prelude;
using namespace BetterEmotePicker;
using namespace BetterEmotePicker::API::Internal;


//cached vanilla emote defs map without section terminators
//also avoids going through EmoteSprite every time which is nice if theres an expensive hook :D
static std::vector<std::pair<std::string_view, int>>& GetCleanedVanillaMap() {
    static std::vector<std::pair<std::string_view, int>> v {};

    for (int i = 0; i < EmoteSprite::defCount(); ++i) {
        const auto* def = EmoteSprite::defAtIndex(i);
        if (def && def->m_name)
            v.emplace_back(def->m_name, def->m_particleIndex);
    }

    return v;
}

std::vector<int> Search::GetEmotesMatchingSearch(const std::string_view searchQuery, const bool doCustomEmotes) {
    if (searchQuery.empty()) return {};

    static std::vector<bool> seen {};
    seen.assign(seen.size(), false);

    int maxIdSeen = -1; //max we see so we dont iter all of seen (see end of this function)


    //vanilla tags
    for (const auto& [tag, ids]: g_emoteTagsMap) {
        if (tag.find(searchQuery) == std::string::npos) continue;

        for (const int id: ids) {
            //shouldnt take too many calls to grow to the size it needs even with custom emotes
            if (id > seen.size()) seen.resize(id + 256, false);

            seen[id] = true;
            if (id > maxIdSeen)
                maxIdSeen = id;
        }
    }

    //vanilla emotes by name
    for (const auto& [name, id]: GetCleanedVanillaMap()) {
        if (name.find(searchQuery) == std::string::npos) continue;

        if (id > seen.size())
            seen.resize(id + 256, false);


        seen[id] = true;
        if (id > maxIdSeen)
            maxIdSeen = id;
    }

    //custom search tags
    for (const auto& [tag, ids]: CustomSearchManager::GetSingleton()->GetAllCustomSearchTagEntries()) {
        if (tag.find(searchQuery) == std::string::npos) continue;

        for (const int id: ids) {
            if (id > seen.size())
                seen.resize(id + 256, false);


            seen[id] = true;
            if (id > maxIdSeen)
                maxIdSeen = id;
        }
    }

    //custom emotes by name
    if (doCustomEmotes) {
        for (const auto* container: CustomEmotes::ExtendedCompatibility::GetAllCustomEmoteContainers()) {
            for (const auto* def: container->GetAllCustomEmoteDefs()) {
                if (def->GetName().find(searchQuery) == std::string::npos) continue;
                const int id = def->GetAbsoluteParticleIndex();

                if (id > seen.size())
                    seen.resize(id + 256, false);


                seen[id] = true;
                if (id > maxIdSeen)
                    maxIdSeen = id;
            }
        }
    }


    std::vector<int> out {};
    for (int i = 0; i <= maxIdSeen; ++i)
        if (seen[i])
            out.push_back(i);

    return out;
}