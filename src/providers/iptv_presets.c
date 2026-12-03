#include <string.h>

#include "streamflix/iptv_presets.h"

/*
 * Public playlist indexes from iptv-org/iptv.
 * Playlist contents are maintained upstream and can change at any time.
 */
static const SfIptvPreset g_presets[] = {
    {
        "worldwide",
        "Worldwide / All channels",
        "Complete public channel index grouped by channel metadata.",
        "https://iptv-org.github.io/iptv/index.m3u",
        SF_IPTV_GROUP_ALL
    },
    {
        "by-country",
        "Browse by country",
        "All public channels grouped by broadcast country.",
        "https://iptv-org.github.io/iptv/index.country.m3u",
        SF_IPTV_GROUP_COUNTRY
    },
    {
        "iptv-org",
        "IPTV-Org Italy",
        "Native IPTV-Org provider entry used by the provider browser; public Italian channel playlist.",
        "https://iptv-org.github.io/iptv/countries/it.m3u",
        SF_IPTV_GROUP_COUNTRY
    },
    {
        "iptv-org-news",
        "IPTV-Org News",
        "News channels from the public IPTV-Org index.",
        "https://iptv-org.github.io/iptv/categories/news.m3u",
        SF_IPTV_GROUP_CATEGORY
    },
    {
        "iptv-org-sports",
        "IPTV-Org Sports",
        "Sports channels from the public IPTV-Org index.",
        "https://iptv-org.github.io/iptv/categories/sports.m3u",
        SF_IPTV_GROUP_CATEGORY
    },
    {
        "iptv-org-documentary",
        "IPTV-Org Documentary",
        "Documentary channels from the public IPTV-Org index.",
        "https://iptv-org.github.io/iptv/categories/documentary.m3u",
        SF_IPTV_GROUP_CATEGORY
    },
    {
        "iptv-org-movies",
        "IPTV-Org Movies",
        "Movie channels from the public IPTV-Org index.",
        "https://iptv-org.github.io/iptv/categories/movies.m3u",
        SF_IPTV_GROUP_CATEGORY
    },
    {
        "iptv-org-kids",
        "IPTV-Org Kids",
        "Kids and family channels from the public IPTV-Org index.",
        "https://iptv-org.github.io/iptv/categories/kids.m3u",
        SF_IPTV_GROUP_CATEGORY
    },
    {
        "iptv-org-music",
        "IPTV-Org Music",
        "Music channels from the public IPTV-Org index.",
        "https://iptv-org.github.io/iptv/categories/music.m3u",
        SF_IPTV_GROUP_CATEGORY
    },
    {
        "iptv-org-english",
        "IPTV-Org English",
        "English-language channels from the public IPTV-Org index.",
        "https://iptv-org.github.io/iptv/languages/eng.m3u",
        SF_IPTV_GROUP_LANGUAGE
    },
    {
        "iptv-spain",
        "IPTV Spain",
        "Spanish-language public channel playlist, matching the Streamflix Reborn IPTV Spain provider.",
        "https://iptv-org.github.io/iptv/languages/spa.m3u",
        SF_IPTV_GROUP_LANGUAGE
    },
    {
        "inthemix-italy",
        "InTheMix Italia",
        "Italian public M3U playlist supplied for Streamflix NuVita.",
        "https://inthemix.altervista.org/tv.m3u",
        SF_IPTV_GROUP_COUNTRY
    },
    {
        "italy",
        "Italy",
        "Channels listed for Italy; availability and rights vary by broadcaster.",
        "https://iptv-org.github.io/iptv/countries/it.m3u",
        SF_IPTV_GROUP_COUNTRY
    },
    {
        "pluto-tv-it",
        "Pluto TV Italia",
        "Regional Pluto TV playlist referenced by the bundled Reborn provider; maintained by a third party.",
        "https://raw.githubusercontent.com/BuddyChewChew/app-m3u-generator/main/playlists/plutotv_it.m3u",
        SF_IPTV_GROUP_COUNTRY
    },
    {
        "pluto-tv-us",
        "Pluto TV US",
        "Regional Pluto TV playlist referenced by the bundled Reborn provider; maintained by a third party.",
        "https://raw.githubusercontent.com/BuddyChewChew/app-m3u-generator/main/playlists/plutotv_us.m3u",
        SF_IPTV_GROUP_COUNTRY
    },
    {
        "pluto-tv-es",
        "Pluto TV España",
        "Regional Pluto TV playlist referenced by the bundled Reborn provider; maintained by a third party.",
        "https://raw.githubusercontent.com/BuddyChewChew/app-m3u-generator/main/playlists/plutotv_es.m3u",
        SF_IPTV_GROUP_COUNTRY
    },
    {
        "pluto-tv-fr",
        "Pluto TV France",
        "Regional Pluto TV playlist referenced by the bundled Reborn provider; maintained by a third party.",
        "https://raw.githubusercontent.com/BuddyChewChew/app-m3u-generator/main/playlists/plutotv_fr.m3u",
        SF_IPTV_GROUP_COUNTRY
    },
    {
        "pluto-tv-de",
        "Pluto TV Deutschland",
        "Regional Pluto TV playlist referenced by the bundled Reborn provider; maintained by a third party.",
        "https://raw.githubusercontent.com/BuddyChewChew/app-m3u-generator/main/playlists/plutotv_de.m3u",
        SF_IPTV_GROUP_COUNTRY
    },
    {
        "pluto-tv-mx",
        "Pluto TV México",
        "Regional Pluto TV playlist referenced by the bundled Reborn provider; maintained by a third party.",
        "https://raw.githubusercontent.com/BuddyChewChew/app-m3u-generator/main/playlists/plutotv_mx.m3u",
        SF_IPTV_GROUP_COUNTRY
    },
    {
        "pluto-tv-ar",
        "Pluto TV Argentina",
        "Regional Pluto TV playlist referenced by the bundled Reborn provider; maintained by a third party.",
        "https://raw.githubusercontent.com/BuddyChewChew/app-m3u-generator/main/playlists/plutotv_ar.m3u",
        SF_IPTV_GROUP_COUNTRY
    },
    {
        "by-category",
        "Browse by category",
        "Public channels grouped by category.",
        "https://iptv-org.github.io/iptv/index.category.m3u",
        SF_IPTV_GROUP_CATEGORY
    },
    {
        "news",
        "News",
        "News channels.",
        "https://iptv-org.github.io/iptv/categories/news.m3u",
        SF_IPTV_GROUP_CATEGORY
    },
    {
        "documentary",
        "Documentary",
        "Documentary channels.",
        "https://iptv-org.github.io/iptv/categories/documentary.m3u",
        SF_IPTV_GROUP_CATEGORY
    },
    {
        "movies",
        "Movies",
        "Channels categorized as movies.",
        "https://iptv-org.github.io/iptv/categories/movies.m3u",
        SF_IPTV_GROUP_CATEGORY
    },
    {
        "series",
        "Series",
        "Channels categorized as series.",
        "https://iptv-org.github.io/iptv/categories/series.m3u",
        SF_IPTV_GROUP_CATEGORY
    },
    {
        "sports",
        "Sports",
        "Sports channels.",
        "https://iptv-org.github.io/iptv/categories/sports.m3u",
        SF_IPTV_GROUP_CATEGORY
    },
    {
        "kids",
        "Kids & family",
        "Children and family channels.",
        "https://iptv-org.github.io/iptv/categories/kids.m3u",
        SF_IPTV_GROUP_CATEGORY
    },
    {
        "music",
        "Music",
        "Music channels.",
        "https://iptv-org.github.io/iptv/categories/music.m3u",
        SF_IPTV_GROUP_CATEGORY
    },
    {
        "culture",
        "Culture",
        "Culture channels.",
        "https://iptv-org.github.io/iptv/categories/culture.m3u",
        SF_IPTV_GROUP_CATEGORY
    },
    {
        "education",
        "Education",
        "Educational channels.",
        "https://iptv-org.github.io/iptv/categories/education.m3u",
        SF_IPTV_GROUP_CATEGORY
    },
    {
        "by-language",
        "Browse by language",
        "Public channels grouped by broadcast language.",
        "https://iptv-org.github.io/iptv/index.language.m3u",
        SF_IPTV_GROUP_LANGUAGE
    },
    {
        "italian-language",
        "Italian language",
        "Channels tagged as Italian-language.",
        "https://iptv-org.github.io/iptv/languages/ita.m3u",
        SF_IPTV_GROUP_LANGUAGE
    },
    {
        "english-language",
        "English language",
        "Channels tagged as English-language.",
        "https://iptv-org.github.io/iptv/languages/eng.m3u",
        SF_IPTV_GROUP_LANGUAGE
    },
    {
        "europe",
        "Europe",
        "Channels associated with the Europe broadcast region.",
        "https://iptv-org.github.io/iptv/regions/eur.m3u",
        SF_IPTV_GROUP_REGION
    },
    {
        "world-region",
        "Worldwide region",
        "Channels associated with the worldwide broadcast region.",
        "https://iptv-org.github.io/iptv/regions/ww.m3u",
        SF_IPTV_GROUP_REGION
    }
};

size_t sf_iptv_presets_count(void)
{
    return sizeof(g_presets) / sizeof(g_presets[0]);
}

const SfIptvPreset *sf_iptv_presets_get(size_t index)
{
    if (index >= sf_iptv_presets_count()) {
        return NULL;
    }
    return &g_presets[index];
}

const SfIptvPreset *sf_iptv_presets_find(const char *id)
{
    size_t i;

    if (id == NULL || id[0] == '\0') {
        return NULL;
    }
    for (i = 0; i < sf_iptv_presets_count(); ++i) {
        if (strcmp(g_presets[i].id, id) == 0) {
            return &g_presets[i];
        }
    }
    return NULL;
}
