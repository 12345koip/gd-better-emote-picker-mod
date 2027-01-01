#pragma once

#include <Geode/Geode.hpp>
#include <Geode/loader/EventExport.hpp>

#undef MY_MOD_ID
#define MY_MOD_ID "kx_.better-emote-picker"

namespace BetterEmotePicker::API {
    /**
     * @brief Adds a search tag for the search bar. Emotes under this tag will show when this tag is searched.
     * @param entries A vector of raw emote indices to add as a search tag. Corresponds to EmoteDef::m_particleIndex.
     * @return An error message on failure.
     * @note If you are registering custom emotes through Custom Emotes API, you can read the required index using CustomEmoteDef::GetAbsoluteParticleIndex. Custom emotes can already be searched for by name.
     * @warning It is up to you to verify that the indices supplied to this function are correct.
     */
    GEODE_EVENT_EXPORT(geode::Result<>, AddSearchTag, (std::string tag, std::vector<int> entries), (tag, entries));

    /**
     * @brief Checks if the given search tag exists as a vanilla search tag or a custom search tag.
     * @param tag The tag.
     * @return Whether the given tag is a search tag.
     * @note A tag name being a vanilla and custom search tag are not mutually exclusive events.
     */
    GEODE_EVENT_EXPORT(bool, SearchTagExists, (const std::string& tag), (tag));

    /**
     * @brief Checks if the given search tag exists as a vanilla search tag.
     * @param tag The tag.
     * @return Whether the given tag is a vanilla search tag.
     * @note A tag name being a vanilla and custom search tag are not mutually exclusive events.
     */
    GEODE_EVENT_EXPORT(bool, IsVanillaSearchTag, (const std::string& tag), (tag));

    /**
     * @brief Checks if the given search tag exists as a custom search tag.
     * @param tag The tag to check.
     * @return Whether the given tag is a custom search tag.
     * @note A tag name being a vanilla and custom search tag are not mutually exclusive events.
     */
    GEODE_EVENT_EXPORT(bool, IsCustomSearchTag, (const std::string& tag), (tag));

    /**
     * @brief Returns the tag list associated with the given custom search tag.
     * @param tag The tag to retrieve the container for.
     * @return The container, if present.
     * @note This will not return vanilla search containers. Those are not retrievable.
     */
    GEODE_EVENT_EXPORT(geode::Result<std::vector<int>&>, GetListForCustomTag, (const std::string& tag), (tag));
}

#undef MY_MOD_ID