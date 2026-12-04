#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "streamflix/persist.h"
#include "streamflix/favorites.h"
#include "streamflix/catalog.h"
#include "streamflix/provider_registry.h"
#include "streamflix/iptv_presets.h"
#include "streamflix/iptv.h"
#include "streamflix/xmltv.h"
#include "streamflix/extractor_registry.h"
#include "streamflix/tmdb.h"
#include "streamflix/streamingcommunity.h"
#include "streamflix/http.h"
#include "playback/yuv.h"
#include "hls.h"
#include "vod.h"

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "CHECK failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int test_streamingcommunity_archive_url(void)
{
    char url[256];
    CHECK(sf_sc_build_archive_url("streamingunity.fun", "it", 1, "movie", url, sizeof(url)) == SF_PROVIDER_OK);
    CHECK(strcmp(url, "https://streamingunity.fun/api/archive?lang=it&offset=0&type=movie") == 0);
    CHECK(sf_sc_build_archive_url("streamingunity.fun", "en", 2, "tv", url, sizeof(url)) == SF_PROVIDER_OK);
    CHECK(strcmp(url, "https://streamingunity.fun/api/archive?lang=en&offset=60&type=tv") == 0);
    CHECK(sf_sc_build_archive_url("bad/domain", "it", 1, "movie", url, sizeof(url)) == SF_PROVIDER_ERR_PARSE);
    CHECK(sf_sc_build_archive_url("streamingunity.fun", "it", 1, "other", url, sizeof(url)) == SF_PROVIDER_ERR_PARSE);
    CHECK(sf_sc_build_archive_url("streamingunity.fun", "it", 1, "movie", url, 8) == SF_PROVIDER_ERR_CAPACITY);
    return 0;
}

static int test_streamingcommunity_details(void)
{
 static const char details[]="{\"props\":{\"title\":{\"id\":\"99\",\"slug\":\"serie\",\"name\":\"Serie Completa\",\"type\":\"tv\",\"plot\":\"Trama\",\"last_air_date\":\"2023-01-02\",\"score\":\"9.1\",\"runtime\":45,\"images\":[{\"type\":\"poster\",\"filename\":\"p.jpg\"},{\"type\":\"background\",\"filename\":\"b.jpg\"}],\"seasons\":[{\"number\":\"1\",\"name\":\"Prima stagione\"},{\"number\":\"2\",\"name\":\"Seconda stagione\"}]}}}";
 static const char episodes[]="{\"props\":{\"loadedSeason\":{\"episodes\":[{\"id\":\"700\",\"number\":\"1\",\"name\":\"Pilota\",\"plot\":\"Inizio\"},{\"id\":\"701\",\"number\":\"2\",\"name\":\"Secondo\",\"plot\":\"Segue\"}]}}}";
 SfMediaItem item;SfSeason seasons[2];SfEpisode eps[2];size_t n=0;
 CHECK(sf_sc_parse_details(details,sizeof(details)-1,"it","streamingunity.fun",&item)==SF_PROVIDER_OK);
 CHECK(item.type==SF_MEDIA_TV_SHOW&&item.year==2023&&item.duration_minutes==45&&item.rating_tenths==91);
 CHECK(strcmp(item.overview,"Trama")==0&&strcmp(item.poster_url,"https://cdn.streamingunity.fun/images/p.jpg")==0);
 CHECK(sf_sc_parse_seasons(details,sizeof(details)-1,"it","streamingunity.fun",seasons,2,&n)==SF_PROVIDER_OK&&n==2&&seasons[1].season_number==2);
 CHECK(sf_sc_parse_episodes(episodes,sizeof(episodes)-1,"it","streamingunity.fun",1,eps,2,&n)==SF_PROVIDER_OK&&n==2);
 CHECK(strcmp(eps[0].id,"700")==0&&eps[0].episode_number==1&&strcmp(eps[0].overview,"Inizio")==0);
 return 0;
}

static int test_streamingcommunity_parser(void)
{
 static const char search_json[]="{\"data\":[{\"id\":42,\"slug\":\"titolo-test\",\"name\":\"Titolo Test\",\"type\":\"movie\",\"last_air_date\":\"2024-02-01\",\"score\":\"8.4\",\"images\":[{\"type\":\"poster\",\"filename\":\"poster-42.jpg\"}]},{\"id\":43,\"slug\":\"serie-test\",\"name\":\"Serie Test\",\"type\":\"tv\",\"last_air_date\":\"2021-10-12\",\"score\":\"7.1\",\"images\":[]}]}";
 static const char archive_json[]="{\"titles\":[{\"id\":7,\"slug\":\"archivio\",\"name\":\"Archivio\",\"type\":\"movie\",\"last_air_date\":\"2020-01-01\",\"images\":[]}]}";
 SfMediaItem items[2];size_t n=0;
 CHECK(sf_sc_parse_search(search_json,sizeof(search_json)-1,"it","streamingunity.fun",items,2,&n)==SF_PROVIDER_OK);
 CHECK(n==2&&strcmp(items[0].id,"42-titolo-test")==0);
 CHECK(strcmp(items[0].provider_id,"streaming-community-it")==0);
 CHECK(items[0].type==SF_MEDIA_MOVIE&&items[0].year==2024&&items[0].rating_tenths==84);
 CHECK(strcmp(items[0].poster_url,"https://cdn.streamingunity.fun/images/poster-42.jpg")==0);
 CHECK(items[1].type==SF_MEDIA_TV_SHOW&&items[1].year==2021);
 n=0;CHECK(sf_sc_parse_archive(archive_json,sizeof(archive_json)-1,"en","streamingunity.fun",items,2,&n)==SF_PROVIDER_OK);
 CHECK(n==1&&strcmp(items[0].provider_id,"streaming-community-en")==0);
 n=0;CHECK(sf_sc_parse_search(search_json,sizeof(search_json)-1,"it","bad/domain",items,2,&n)==SF_PROVIDER_ERR_PARSE&&n==0);
 n=0;CHECK(sf_sc_parse_search(search_json,sizeof(search_json)-1,"it","streamingunity.fun",items,1,&n)==SF_PROVIDER_ERR_CAPACITY&&n==1);
 return 0;
}

static int test_catalogue(void)
{
    size_t count = sf_catalog_count();
    const SfMediaItem *first;

    CHECK(count == 3);
    first = sf_catalog_get(0);
    CHECK(first != NULL);
    CHECK(strcmp(first->id, "pending-001") == 0);
    CHECK(first->type == SF_MEDIA_UNKNOWN);
    CHECK(sf_catalog_get(count) == NULL);
    return 0;
}

static int test_provider_registry(void)
{
    const SfProviderDescriptor *tmdb;
    const SfProviderDescriptor *pluto;

    CHECK(sf_provider_registry_count() == 79);
    {
        size_t i, j;
        for (i = 0; i < sf_provider_registry_count(); ++i) {
            const SfProviderDescriptor *left = sf_provider_registry_get(i);
            CHECK(left != NULL);
            for (j = i + 1; j < sf_provider_registry_count(); ++j) {
                const SfProviderDescriptor *right = sf_provider_registry_get(j);
                CHECK(right != NULL);
                CHECK(strcmp(left->id, right->id) != 0);
            }
        }
    }
    tmdb = sf_provider_registry_find("tmdb");
    pluto = sf_provider_registry_find("pluto-tv-it");

    CHECK(tmdb != NULL);
    CHECK(strcmp(tmdb->name, "TMDb") == 0);
    CHECK(tmdb->kind == SF_PROVIDER_METADATA);
    CHECK(tmdb->status == SF_PROVIDER_AVAILABLE);
    CHECK((tmdb->capabilities & SF_PROVIDER_CAP_SEARCH) != 0);
    CHECK((tmdb->capabilities & SF_PROVIDER_CAP_STREAMS) == 0);

    CHECK(pluto != NULL);
    CHECK(strcmp(pluto->language, "it") == 0);
    CHECK(pluto->kind == SF_PROVIDER_LIVE_TV);
    CHECK(pluto->status == SF_PROVIDER_AVAILABLE);
    CHECK(pluto->capabilities == SF_PROVIDER_CAP_LIVE);
    CHECK((pluto->capabilities & SF_PROVIDER_CAP_LIVE) != 0);

    CHECK(sf_provider_registry_find("streaming-community-it") != NULL);
    CHECK((sf_provider_registry_find("streaming-community-it")->capabilities & SF_PROVIDER_CAP_STREAMS) != 0);
    CHECK(strcmp(sf_provider_registry_find("fanpelis")->language, "es") == 0);
    CHECK(strcmp(sf_provider_registry_find("serien-stream")->language, "de") == 0);
    CHECK(strcmp(sf_provider_registry_find("wiflix")->language, "fr") == 0);
    CHECK(strcmp(sf_provider_registry_find("iptv-org")->language, "it") == 0);
    CHECK(strcmp(sf_provider_registry_find("iptv-spain")->language, "es") == 0);
    CHECK(sf_provider_registry_find("iptv-spain")->status == SF_PROVIDER_AVAILABLE);
    CHECK(sf_provider_registry_find("iptv-spain")->kind == SF_PROVIDER_LIVE_TV);
    CHECK(sf_provider_registry_find("vavoo-en") != NULL);
    CHECK(sf_provider_registry_find("iptv-org") != NULL);
    CHECK(sf_provider_registry_find("iptv-org-news")->status == SF_PROVIDER_AVAILABLE);
    CHECK(sf_provider_registry_find("iptv-org-sports")->capabilities == SF_PROVIDER_CAP_LIVE);
    CHECK(sf_provider_registry_find("iptv-org-english") != NULL);
    CHECK(sf_provider_registry_find("iptv-org")->status == SF_PROVIDER_AVAILABLE);
    CHECK(sf_provider_registry_find("iptv-org")->capabilities == SF_PROVIDER_CAP_LIVE);
    {
        static const char *pluto_ids[] = {
            "pluto-tv-it", "pluto-tv-us", "pluto-tv-es", "pluto-tv-fr",
            "pluto-tv-de", "pluto-tv-mx", "pluto-tv-ar"
        };
        size_t i;
        for (i = 0; i < sizeof(pluto_ids) / sizeof(pluto_ids[0]); ++i) {
            const SfProviderDescriptor *pluto = sf_provider_registry_find(pluto_ids[i]);
            CHECK(pluto != NULL);
            CHECK(pluto->status == SF_PROVIDER_AVAILABLE);
            CHECK(pluto->kind == SF_PROVIDER_LIVE_TV);
            CHECK(pluto->capabilities == SF_PROVIDER_CAP_LIVE);
            CHECK(sf_iptv_presets_find(pluto_ids[i]) != NULL);
        }
    }
    CHECK(sf_provider_registry_find("not-a-provider") == NULL);
    CHECK(sf_provider_registry_find(NULL) == NULL);
    CHECK(sf_provider_registry_find("") == NULL);
    CHECK(sf_provider_registry_get(sf_provider_registry_count()) == NULL);
    return 0;
}

static int test_iptv_presets(void)
{
    const SfIptvPreset *italy;
    const SfIptvPreset *iptv_org;
    const SfIptvPreset *sports;

    CHECK(sf_iptv_presets_count() >= 15);
    CHECK(sf_iptv_presets_get(0) != NULL);
    CHECK(sf_iptv_presets_get(sf_iptv_presets_count()) == NULL);
    italy = sf_iptv_presets_find("italy");
    iptv_org = sf_iptv_presets_find("iptv-org");
    sports = sf_iptv_presets_find("sports");
    CHECK(italy != NULL);
    CHECK(italy->group == SF_IPTV_GROUP_COUNTRY);
    CHECK(iptv_org != NULL);
    CHECK(strcmp(iptv_org->playlist_url, italy->playlist_url) == 0);
    CHECK(iptv_org->group == SF_IPTV_GROUP_COUNTRY);
    CHECK(strcmp(italy->playlist_url,
        "https://iptv-org.github.io/iptv/countries/it.m3u") == 0);
    CHECK(sports != NULL);
    CHECK(sports->group == SF_IPTV_GROUP_CATEGORY);
    CHECK(strncmp(sports->playlist_url, "https://", 8) == 0);
    CHECK(sf_iptv_presets_find("iptv-org-news") != NULL);
    CHECK(sf_iptv_presets_find("iptv-org-sports") != NULL);
    CHECK(sf_iptv_presets_find("iptv-org-documentary") != NULL);
    CHECK(sf_iptv_presets_find("iptv-org-movies") != NULL);
    CHECK(sf_iptv_presets_find("iptv-org-kids") != NULL);
    CHECK(sf_iptv_presets_find("iptv-org-music") != NULL);
    CHECK(sf_iptv_presets_find("iptv-org-english") != NULL);
    CHECK(sf_iptv_presets_find("iptv-spain") != NULL);
    CHECK(strcmp(sf_iptv_presets_find("iptv-spain")->playlist_url,
        "https://iptv-org.github.io/iptv/languages/spa.m3u") == 0);
    CHECK(sf_iptv_presets_find("pluto-tv-it") != NULL);
    CHECK(strcmp(sf_iptv_presets_find("pluto-tv-it")->playlist_url,
        "https://raw.githubusercontent.com/BuddyChewChew/app-m3u-generator/main/playlists/plutotv_it.m3u") == 0);
    CHECK(sf_iptv_presets_find("missing") == NULL);
    CHECK(sf_iptv_presets_find(NULL) == NULL);
    CHECK(sf_iptv_presets_find("") == NULL);
    return 0;
}

static int test_iptv_m3u_parser(void)
{
    static const char playlist[] =
        "#EXTM3U url-tvg=\"https://epg.example/guide.xml\"\n"
        "#EXTINF:-1 tvg-id=\"rai-1\" tvg-name=\"Rai Uno\" tvg-language=\"ita\" tvg-country=\"IT\" tvg-logo=\"https://img.example/rai.png\" group-title=\"General\",Rai 1\n"
        "https://stream.example/rai1.m3u8\n"
        "#EXTINF:-1 group-title=\"News\",News Channel\n"
        "#EXTVLCOPT:http-user-agent=NuVita-Test-Agent\n"
        "#EXTVLCOPT:http-referrer=https://guide.example.test/channel\n"
        "http://stream.example/news.m3u8\n"
        "#EXTINF:-1,Blocked invalid\n"
        "javascript:alert(1)\n"
        "#EXTINF:-1,Missing URL\n";
    SfIptvChannel channels[2];
    size_t written = 0;

    CHECK(sf_iptv_parse_m3u(playlist, sizeof(playlist) - 1,
        channels, 2, &written) == 0);
    CHECK(written == 2);
    CHECK(strcmp(channels[0].name, "Rai 1") == 0);
    CHECK(strcmp(channels[0].tvg_id, "rai-1") == 0);
    CHECK(strcmp(channels[0].tvg_name, "Rai Uno") == 0);
    CHECK(strcmp(channels[0].tvg_language, "ita") == 0);
    CHECK(strcmp(channels[0].tvg_country, "IT") == 0);
    CHECK(strcmp(channels[0].epg_url, "https://epg.example/guide.xml") == 0);
    CHECK(channels[0].source_index == 0);
    CHECK(strcmp(channels[0].group, "General") == 0);
    CHECK(strcmp(channels[0].logo, "https://img.example/rai.png") == 0);
    CHECK(strcmp(channels[0].url, "https://stream.example/rai1.m3u8") == 0);
    CHECK(strcmp(channels[1].name, "News Channel") == 0);
    CHECK(strcmp(channels[1].epg_url, "https://epg.example/guide.xml") == 0);
    CHECK(channels[1].source_index == 1);
    CHECK(strcmp(channels[1].user_agent, "NuVita-Test-Agent") == 0);
    CHECK(strcmp(channels[1].referrer,
        "https://guide.example.test/channel") == 0);
    CHECK(strcmp(channels[1].url, "http://stream.example/news.m3u8") == 0);

    written = 0;
    CHECK(sf_iptv_parse_m3u(playlist, sizeof(playlist) - 1,
        channels, 1, &written) == -2);
    CHECK(written == 1);
    written = 99;
    CHECK(sf_iptv_parse_m3u(NULL, 0, channels, 2, &written) == -1);
    CHECK(written == 0);

    {
        static const char multi_epg[] =
            "#EXTM3U url-tvg=\"https://epg.example/global.xml\"\n"
            "#EXTINF:-1 tvg-id=\"one\" tvg-url=\"https://epg.example/one.xml\",One\n"
            "https://stream.example/one.m3u8\n"
            "#EXTINF:-1 tvg-id=\"two\",Two\n"
            "https://stream.example/two.m3u8\n";
        SfIptvChannel multi[2];
        written = 0;
        CHECK(sf_iptv_parse_m3u(multi_epg, sizeof(multi_epg) - 1,
            multi, 2, &written) == 0);
        CHECK(written == 2);
        CHECK(strcmp(multi[0].epg_url, "https://epg.example/one.xml") == 0);
        CHECK(strcmp(multi[1].epg_url, "https://epg.example/global.xml") == 0);
    }
    return 0;
}

#define SF_TEST_PERSIST "sf_persist_test.json"

static int sf_test_json_array(const char *data, size_t size, void *context)
{
    (void)context;
    return size >= 2 && data[0] == '[' && data[size - 1] == ']';
}

static void sf_test_persist_put(const char *suffix, const char *text)
{
    char name[64];
    FILE *file;
    snprintf(name, sizeof(name), "%s%s", SF_TEST_PERSIST, suffix);
    file = fopen(name, "wb");
    if (file != NULL) {
        fwrite(text, 1, strlen(text), file);
        fclose(file);
    }
}

static int sf_test_persist_exists(const char *suffix)
{
    char name[64];
    FILE *file;
    snprintf(name, sizeof(name), "%s%s", SF_TEST_PERSIST, suffix);
    file = fopen(name, "rb");
    if (file == NULL) return 0;
    fclose(file);
    return 1;
}

static void sf_test_persist_clean(void)
{
    remove(SF_TEST_PERSIST);
    remove(SF_TEST_PERSIST ".tmp");
    remove(SF_TEST_PERSIST ".bak");
}

static int test_persist_atomic_files(void)
{
    char buffer[64];
    size_t size = 99;
    SfPersistSource source = SF_PERSIST_FROM_NONE;

    sf_test_persist_clean();

    /* Nothing stored yet. */
    CHECK(sf_persist_read(SF_TEST_PERSIST, buffer, sizeof(buffer), &size,
        sf_test_json_array, NULL, &source) == 0);
    CHECK(size == 0 && source == SF_PERSIST_FROM_NONE);

    /* First write and overwrite leave exactly one file behind. */
    CHECK(sf_persist_write(SF_TEST_PERSIST, "[1]", 3) == 0);
    CHECK(sf_persist_write(SF_TEST_PERSIST, "[1,2]", 5) == 0);
    CHECK(!sf_test_persist_exists(".tmp") && !sf_test_persist_exists(".bak"));
    CHECK(sf_persist_read(SF_TEST_PERSIST, buffer, sizeof(buffer), &size,
        sf_test_json_array, NULL, &source) == 1);
    CHECK(size == 5 && strcmp(buffer, "[1,2]") == 0);
    CHECK(source == SF_PERSIST_FROM_MAIN);

    /* Power loss after main -> .bak but before .tmp -> main: newest wins. */
    sf_test_persist_clean();
    sf_test_persist_put(".bak", "[old]");
    sf_test_persist_put(".tmp", "[new]");
    CHECK(sf_persist_read(SF_TEST_PERSIST, buffer, sizeof(buffer), &size,
        sf_test_json_array, NULL, &source) == 1);
    CHECK(strcmp(buffer, "[new]") == 0 && source == SF_PERSIST_FROM_TEMP);

    /* Same crash, but .tmp is missing or was cut short: fall back to .bak. */
    sf_test_persist_clean();
    sf_test_persist_put(".bak", "[old]");
    CHECK(sf_persist_read(SF_TEST_PERSIST, buffer, sizeof(buffer), &size,
        sf_test_json_array, NULL, &source) == 1);
    CHECK(strcmp(buffer, "[old]") == 0 && source == SF_PERSIST_FROM_BACKUP);
    sf_test_persist_put(".tmp", "[ne");
    CHECK(sf_persist_read(SF_TEST_PERSIST, buffer, sizeof(buffer), &size,
        sf_test_json_array, NULL, &source) == 1);
    CHECK(strcmp(buffer, "[old]") == 0 && source == SF_PERSIST_FROM_BACKUP);

    /* Corrupt main with a good backup recovers instead of failing. */
    sf_test_persist_clean();
    sf_test_persist_put("", "[corr");
    sf_test_persist_put(".bak", "[old]");
    CHECK(sf_persist_read(SF_TEST_PERSIST, buffer, sizeof(buffer), &size,
        sf_test_json_array, NULL, &source) == 1);
    CHECK(strcmp(buffer, "[old]") == 0 && source == SF_PERSIST_FROM_BACKUP);

    /* A valid main beats a leftover complete .tmp (crash before the swap). */
    sf_test_persist_clean();
    sf_test_persist_put("", "[main]");
    sf_test_persist_put(".tmp", "[tmp]");
    CHECK(sf_persist_read(SF_TEST_PERSIST, buffer, sizeof(buffer), &size,
        sf_test_json_array, NULL, &source) == 1);
    CHECK(strcmp(buffer, "[main]") == 0 && source == SF_PERSIST_FROM_MAIN);

    /* Files exist but none is usable: reported as -1, never as "empty". */
    sf_test_persist_clean();
    sf_test_persist_put("", "garbage");
    CHECK(sf_persist_read(SF_TEST_PERSIST, buffer, sizeof(buffer), &size,
        sf_test_json_array, NULL, &source) == -1);
    CHECK(size == 0 && source == SF_PERSIST_FROM_NONE);

    /* A copy that does not fit the buffer is unusable, even if valid. */
    sf_test_persist_clean();
    sf_test_persist_put("", "[0123456789]");
    CHECK(sf_persist_read(SF_TEST_PERSIST, buffer, 8, &size,
        sf_test_json_array, NULL, &source) == -1);
    CHECK(sf_persist_read(SF_TEST_PERSIST, buffer, 13, &size,
        sf_test_json_array, NULL, &source) == 1);
    CHECK(size == 12);

    /* Argument validation. */
    CHECK(sf_persist_write(NULL, "x", 1) == -1);
    CHECK(sf_persist_write("", "x", 1) == -1);
    CHECK(sf_persist_write(SF_TEST_PERSIST, NULL, 1) == -1);
    CHECK(sf_persist_read(NULL, buffer, sizeof(buffer), &size, NULL, NULL, &source) == -1);
    CHECK(sf_persist_read(SF_TEST_PERSIST, NULL, sizeof(buffer), &size, NULL, NULL, &source) == -1);
    CHECK(sf_persist_read(SF_TEST_PERSIST, buffer, 1, &size, NULL, NULL, &source) == -1);

    sf_test_persist_clean();
    return 0;
}

#define SF_TEST_FAV_DIR "ux0:data/streamflix-nuvita"
#define SF_TEST_FAV SF_TEST_FAV_DIR "/favorites.json"

static void sf_test_fav_item(SfMediaItem *item, const char *id, const char *title)
{
    memset(item, 0, sizeof(*item));
    snprintf(item->id, sizeof(item->id), "%s", id);
    snprintf(item->provider_id, sizeof(item->provider_id), "%s", "test");
    snprintf(item->title, sizeof(item->title), "%s", title);
    item->type = SF_MEDIA_MOVIE;
}

static void sf_test_fav_clean(void)
{
    remove(SF_TEST_FAV);
    remove(SF_TEST_FAV ".tmp");
    remove(SF_TEST_FAV ".bak");
}

static int test_favorites_survive_interrupted_save(void)
{
    SfMediaItem first, second, third;
    FILE *file;

    /* Directories are relative to the test's working directory. */
    mkdir("ux0:data", 0777);
    mkdir(SF_TEST_FAV_DIR, 0777);
    sf_test_fav_clean();
    sf_test_fav_item(&first, "1", "First");
    sf_test_fav_item(&second, "2", "Second");
    sf_test_fav_item(&third, "3", "Third");

    CHECK(sf_favorites_load() == SF_PROVIDER_OK && sf_favorites_count() == 0);
    CHECK(sf_favorites_toggle(&first) == SF_PROVIDER_OK);
    CHECK(sf_favorites_toggle(&second) == SF_PROVIDER_OK);
    CHECK(sf_favorites_count() == 2);
    CHECK(sf_favorites_load() == SF_PROVIDER_OK && sf_favorites_count() == 2);

    /* Power loss between "main -> .bak" and ".tmp -> main": main is gone. */
    CHECK(rename(SF_TEST_FAV, SF_TEST_FAV ".bak") == 0);
    CHECK(sf_favorites_load() == SF_PROVIDER_OK);
    CHECK(sf_favorites_count() == 2);
    CHECK(sf_favorites_contains(&first) && sf_favorites_contains(&second));

    /* The next save must not destroy the recovered list. */
    CHECK(sf_favorites_toggle(&third) == SF_PROVIDER_OK);
    CHECK(sf_favorites_load() == SF_PROVIDER_OK && sf_favorites_count() == 3);

    /* Main truncated on disk while a good backup is present. */
    CHECK(rename(SF_TEST_FAV, SF_TEST_FAV ".bak") == 0);
    file = fopen(SF_TEST_FAV, "wb");
    CHECK(file != NULL);
    fputs("[{\"id\":\"1\",", file);
    fclose(file);
    CHECK(sf_favorites_load() == SF_PROVIDER_OK && sf_favorites_count() == 3);

    /* Every copy unusable: reported, not silently emptied. */
    sf_test_fav_clean();
    file = fopen(SF_TEST_FAV, "wb");
    CHECK(file != NULL);
    fputs("not json", file);
    fclose(file);
    CHECK(sf_favorites_load() == SF_PROVIDER_ERR_PARSE);

    sf_test_fav_clean();
    return 0;
}

static int test_extractor_registry(void)
{
    const SfExtractorDescriptor *first;
    const SfExtractorDescriptor *filemoon;
    const SfExtractorDescriptor *nested;
    const SfExtractorDescriptor *direct;
    const SfExtractorDescriptor *dailymotion;

    CHECK(sf_extractor_registry_count() == 113);
    first = sf_extractor_registry_get(0);
    CHECK(first != NULL);
    CHECK(first->status == SF_EXTRACTOR_RESEARCH);
    filemoon = sf_extractor_registry_find("filemoon");
    CHECK(filemoon != NULL);
    CHECK(strcmp(filemoon->upstream_class, "FilemoonExtractor()") == 0);
    dailymotion = sf_extractor_registry_find("dailymotion");
    CHECK(dailymotion != NULL && dailymotion->status == SF_EXTRACTOR_PORTABLE);
    CHECK(sf_extractor_registry_find("vixcloud") != NULL);
    CHECK(sf_extractor_registry_find("vixcloud")->status == SF_EXTRACTOR_PORTABLE);
    direct = sf_extractor_registry_find("direct-hls");
    CHECK(direct != NULL && direct->status == SF_EXTRACTOR_AVAILABLE);
    nested = sf_extractor_registry_find("rabbitstream-extractor-megacloud");
    CHECK(nested != NULL);
    CHECK(sf_extractor_registry_get(sf_extractor_registry_count()) == NULL);
    CHECK(sf_extractor_registry_find(NULL) == NULL);
    CHECK(sf_extractor_registry_find("") == NULL);
    CHECK(sf_extractor_registry_find("not-an-extractor") == NULL);
    return 0;
}

static int test_tmdb_movie_parser(void)
{
    static const char response[] =
        "{\"page\":1,\"results\":["
        "{\"id\":550,\"title\":\"Fight Club\","
        "\"overview\":\"A test synopsis\",\"poster_path\":\"/p.jpg\","
        "\"release_date\":\"1999-10-15\",\"vote_average\":8.4},"
        "{\"id\":11,\"title\":\"Spirited Away\","
        "\"overview\":\"\",\"poster_path\":null,"
        "\"release_date\":\"2001-07-20\",\"vote_average\":8.6}"
        "],\"total_pages\":1}";
    SfMediaItem items[2];
    size_t written = 0;
    SfProviderResult result;

    result = sf_tmdb_parse_movie_search(
        response, sizeof(response) - 1, items, 2, &written
    );

    CHECK(result == SF_PROVIDER_OK);
    CHECK(written == 2);
    CHECK(strcmp(items[0].id, "550") == 0);
    CHECK(strcmp(items[0].provider_id, "tmdb") == 0);
    CHECK(strcmp(items[0].title, "Fight Club") == 0);
    CHECK(strcmp(items[0].poster_url,
        "https://image.tmdb.org/t/p/w185/p.jpg") == 0);
    CHECK(items[0].year == 1999);
    CHECK(items[0].rating_tenths == 84);
    CHECK(items[0].type == SF_MEDIA_MOVIE);

    CHECK(strcmp(items[1].id, "11") == 0);
    CHECK(strcmp(items[1].title, "Spirited Away") == 0);
    CHECK(items[1].poster_url[0] == '\0');
    CHECK(items[1].year == 2001);
    CHECK(items[1].rating_tenths == 86);

    written = 0;
    result = sf_tmdb_parse_movie_search(
        response, sizeof(response) - 1, items, 1, &written
    );
    CHECK(result == SF_PROVIDER_ERR_CAPACITY);
    CHECK(written == 1);

    static const char tv_response[] =
        "{\"page\":1,\"results\":["
        "{\"id\":1399,\"name\":\"Game of Thrones\","
        "\"overview\":\"A TV synopsis\",\"poster_path\":\"/tv.jpg\","
        "\"first_air_date\":\"2011-04-17\",\"vote_average\":8.3}"
        "],\"total_pages\":1}";
    SfMediaItem tv_item;
    written = 0;
    result = sf_tmdb_parse_tv_search(
        tv_response, sizeof(tv_response) - 1, &tv_item, 1, &written
    );
    CHECK(result == SF_PROVIDER_OK);
    CHECK(written == 1);
    CHECK(strcmp(tv_item.id, "1399") == 0);
    CHECK(strcmp(tv_item.title, "Game of Thrones") == 0);
    CHECK(tv_item.type == SF_MEDIA_TV_SHOW);
    CHECK(tv_item.year == 2011);
    CHECK(tv_item.rating_tenths == 83);

    written = 0;
    result = sf_tmdb_parse_movie_search("{bad json", 9, items, 2, &written);
    CHECK(result == SF_PROVIDER_ERR_PARSE);
    CHECK(written == 0);

    return 0;
}


static int test_tmdb_search_capacity_ignores_invalid_rows(void)
{
    static const char response[] =
        "{\"results\":["
        "{\"id\":550,\"title\":\"Fight Club\"},"
        "{\"id\":0,\"title\":\"Invalid zero ID\"}]}";
    SfMediaItem item;
    size_t written = 0;

    CHECK(sf_tmdb_parse_movie_search(
        response, sizeof(response) - 1, &item, 1, &written
    ) == SF_PROVIDER_OK);
    CHECK(written == 1);
    CHECK(strcmp(item.id, "550") == 0);
    return 0;
}


static int test_tmdb_genre_parser(void)
{
    static const char genres_json[] =
        "{\"genres\":["
        "{\"id\":28,\"name\":\"Azione\"},"
        "{\"id\":12,\"name\":\"Avventura\"},"
        "{\"id\":0,\"name\":\"Invalid\"},"
        "{\"id\":35,\"name\":\"Commedia\"}]}";
    SfGenre genres[3];
    size_t written = 0;

    CHECK(sf_tmdb_parse_genres(
        genres_json, sizeof(genres_json) - 1, genres, 3, &written
    ) == SF_PROVIDER_OK);
    CHECK(written == 3);
    CHECK(genres[0].id == 28);
    CHECK(strcmp(genres[0].name, "Azione") == 0);
    CHECK(genres[1].id == 12);
    CHECK(strcmp(genres[1].name, "Avventura") == 0);
    CHECK(genres[2].id == 35);

    written = 0;
    CHECK(sf_tmdb_parse_genres(
        genres_json, sizeof(genres_json) - 1, genres, 2, &written
    ) == SF_PROVIDER_ERR_CAPACITY);
    CHECK(written == 2);

    written = 0;
    CHECK(sf_tmdb_parse_genres("{bad", 4, genres, 3, &written) ==
        SF_PROVIDER_ERR_PARSE);
    CHECK(written == 0);
    return 0;
}

static int test_tmdb_detail_parser(void)
{
    static const char movie_json[] =
        "{\"id\":550,\"title\":\"Fight Club\","
        "\"overview\":\"Movie detail overview\","
        "\"poster_path\":\"/poster.jpg\","
        "\"backdrop_path\":\"/backdrop.jpg\","
        "\"release_date\":\"1999-10-15\","
        "\"runtime\":139,\"vote_average\":8.4}";
    static const char tv_json[] =
        "{\"id\":1399,\"name\":\"Game of Thrones\","
        "\"overview\":\"TV detail overview\","
        "\"poster_path\":\"/tv-poster.jpg\","
        "\"backdrop_path\":null,"
        "\"first_air_date\":\"2011-04-17\","
        "\"episode_run_time\":[60,58],\"vote_average\":8.3}";
    SfMediaItem item;

    CHECK(sf_tmdb_parse_movie_details(
        movie_json, sizeof(movie_json) - 1, &item
    ) == SF_PROVIDER_OK);
    CHECK(strcmp(item.id, "550") == 0);
    CHECK(strcmp(item.title, "Fight Club") == 0);
    CHECK(item.type == SF_MEDIA_MOVIE);
    CHECK(item.duration_minutes == 139);
    CHECK(item.year == 1999);
    CHECK(item.rating_tenths == 84);
    CHECK(strcmp(item.backdrop_url,
        "https://image.tmdb.org/t/p/w780/backdrop.jpg") == 0);

    CHECK(sf_tmdb_parse_tv_details(
        tv_json, sizeof(tv_json) - 1, &item
    ) == SF_PROVIDER_OK);
    CHECK(strcmp(item.id, "1399") == 0);
    CHECK(strcmp(item.title, "Game of Thrones") == 0);
    CHECK(item.type == SF_MEDIA_TV_SHOW);
    CHECK(item.duration_minutes == 60);
    CHECK(item.year == 2011);
    CHECK(item.rating_tenths == 83);
    CHECK(item.backdrop_url[0] == '\0');

    CHECK(sf_tmdb_parse_movie_details("{bad", 4, &item) ==
        SF_PROVIDER_ERR_PARSE);
    return 0;
}


static int test_tmdb_seasons_episodes_parser(void)
{
    static const char seasons_json[] =
        "{\"seasons\":["
        "{\"season_number\":1,\"name\":\"Season 1\","
        "\"overview\":\"First season\",\"poster_path\":\"/s1.jpg\","
        "\"episode_count\":10,\"air_date\":\"2011-04-17\"},"
        "{\"season_number\":0,\"name\":\"Specials\","
        "\"overview\":\"Special episodes\",\"poster_path\":null,"
        "\"episode_count\":2,\"air_date\":null}]}";
    static const char episodes_json[] =
        "{\"episodes\":["
        "{\"id\":63056,\"season_number\":1,\"episode_number\":1,"
        "\"name\":\"Winter Is Coming\",\"overview\":\"Pilot\","
        "\"runtime\":62}]}";
    SfSeason seasons[2];
    SfEpisode episodes[2];
    size_t written = 0;

    CHECK(sf_tmdb_parse_tv_seasons(
        seasons_json, sizeof(seasons_json) - 1, seasons, 2, &written
    ) == SF_PROVIDER_OK);
    CHECK(written == 2);
    CHECK(seasons[0].season_number == 1);
    CHECK(strcmp(seasons[0].name, "Season 1") == 0);
    CHECK(seasons[0].episode_count == 10);
    CHECK(seasons[0].year == 2011);
    CHECK(strstr(seasons[0].poster_url, "w185") != NULL);
    CHECK(seasons[1].season_number == 0);

    written = 0;
    CHECK(sf_tmdb_parse_season_episodes(
        episodes_json, sizeof(episodes_json) - 1, episodes, 2, &written
    ) == SF_PROVIDER_OK);
    CHECK(written == 1);
    CHECK(strcmp(episodes[0].id, "63056") == 0);
    CHECK(strcmp(episodes[0].name, "Winter Is Coming") == 0);
    CHECK(episodes[0].season_number == 1);
    CHECK(episodes[0].episode_number == 1);
    CHECK(episodes[0].runtime_minutes == 62);

    return 0;
}

static int test_vitaiptv_hls_parser(void)
{
    static const char master[] =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:BANDWIDTH=800000,RESOLUTION=640x360,CODECS=\"avc1.42E01E,mp4a.40.2\"\n"
        "low/index.m3u8\n"
        "#EXT-X-STREAM-INF:BANDWIDTH=1800000,RESOLUTION=1280x720,CODECS=\"avc1.64001F,mp4a.40.2\"\n"
        "high/index.m3u8\n";
    static const char media[] =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:6\n"
        "#EXT-X-MEDIA-SEQUENCE:42\n"
        "#EXTINF:5.5,\n"
        "seg-42.ts\n"
        "#EXT-X-DISCONTINUITY\n"
        "#EXTINF:6.0,\n"
        "seg-43.ts\n"
        "#EXT-X-ENDLIST\n";
    static const char unsupported_media[] =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:4\n"
        "#EXT-X-KEY:METHOD=AES-128,URI=\"key.bin\"\n"
        "#EXT-X-MAP:URI=\"init.mp4\"\n"
        "#EXTINF:4.0,\n"
        "seg-1.m4s\n"
        "#EXT-X-ENDLIST\n";
    HlsVariant variants[4];
    HlsMedia parsed;
    int count;

    CHECK(hls_is_playlist(master, sizeof(master) - 1));
    CHECK(hls_is_master(master));
    count = hls_parse_master(master, "https://cdn.example.test/live/master.m3u8",
        variants, 4);
    CHECK(count == 2);
    CHECK(variants[0].width == 640 && variants[0].height == 360);
    CHECK(variants[1].width == 1280 && variants[1].height == 720);
    CHECK(strcmp(variants[0].uri,
        "https://cdn.example.test/live/low/index.m3u8") == 0);
    CHECK(hls_pick_variant(variants, count, 720) == 1);

    memset(&parsed, 0, sizeof(parsed));
    CHECK(hls_parse_media(media, &parsed) == 0);
    CHECK(parsed.target_ms == 6000);
    CHECK(parsed.first_seq == 42);
    CHECK(parsed.nseg == 2);
    CHECK(parsed.seg[0].duration_ms == 5500);
    CHECK(parsed.seg[0].seq == 42);
    CHECK(parsed.seg[1].seq == 43);
    CHECK(parsed.seg[1].discontinuity == 1);
    CHECK(parsed.endlist == 1);
    hls_media_free(&parsed);

    memset(&parsed, 0, sizeof(parsed));
    CHECK(hls_parse_media(unsupported_media, &parsed) == 0);
    CHECK(parsed.encrypted == 1);
    CHECK(parsed.fmp4 == 1);
    hls_media_free(&parsed);
    return 0;
}

static int test_vitaiptv_vod_container_probe(void)
{
    uint8_t mp4[12] = { 0 };
    uint8_t ts[377] = { 0 };

    memcpy(mp4 + 4, "ftyp", 4);
    CHECK(vod_container(mp4, sizeof(mp4)) == VOD_MP4);

    ts[0] = 0x47;
    ts[188] = 0x47;
    ts[376] = 0x47;
    CHECK(vod_container(ts, sizeof(ts)) == VOD_TS);
    CHECK(strcmp(vod_container_name(VOD_MP4), "MP4") == 0);
    return 0;
}


static int test_yuv420sp_to_rgba8888(void)
{
    /* Chroma values are swapped between NV12 and NV21 representations. */
    static const uint8_t nv12[] = {
        81, 81,
        81, 81,
        90, 200
    };
    static const uint8_t nv21[] = {
        81, 81,
        81, 81,
        200, 90
    };
    uint8_t rgba12[16];
    uint8_t rgba21[16];

    memset(rgba12, 0, sizeof(rgba12));
    memset(rgba21, 0, sizeof(rgba21));
    CHECK(sf_yuv420sp_to_rgba8888(
        nv12, 2, 2, 2, 2, SF_YUV420SP_NV12, rgba12, 8
    ) == 0);
    CHECK(sf_yuv420sp_to_rgba8888(
        nv21, 2, 2, 2, 2, SF_YUV420SP_NV21, rgba21, 8
    ) == 0);
    CHECK(memcmp(rgba12, rgba21, sizeof(rgba12)) == 0);
    CHECK(rgba12[3] == 255 && rgba12[7] == 255 &&
        rgba12[11] == 255 && rgba12[15] == 255);

    CHECK(sf_yuv420sp_to_rgba8888(
        nv12, 2, 2, 1, 2, SF_YUV420SP_NV12, rgba12, 8
    ) == -1);
    CHECK(sf_yuv420sp_to_rgba8888(
        nv12, 2, 2, 2, 2, SF_YUV420SP_NV12, rgba12, 7
    ) == -1);
    CHECK(sf_yuv420sp_to_rgba8888(
        nv12, 2, 2, 2, 2, (SfYuv420SpOrder)9, rgba12, 8
    ) == -1);
    return 0;
}

static int test_https_url_policy(void)
{
    CHECK(sf_http_url_is_allowed("https://api.themoviedb.org/3/search/movie"));
    CHECK(sf_http_url_is_allowed("https://example.test:8443/path"));
    CHECK(sf_http_url_is_allowed("https://[2001:db8::1]:443/path"));
    CHECK(sf_http_url_same_origin("https://example.test/a", "https://EXAMPLE.test/b"));
    CHECK(sf_http_url_same_origin("https://example.test/a", "https://example.test:443/b"));
    CHECK(!sf_http_url_same_origin("https://example.test/a", "https://cdn.example.test/b"));
    CHECK(!sf_http_url_same_origin("https://example.test:8443/a", "https://example.test/b"));
    CHECK(!sf_http_url_same_origin("https://example.test/a", "http://example.test/b"));
    CHECK(sf_http_stream_url_is_allowed("https://example.test/live/index.m3u8"));
    CHECK(sf_http_stream_url_is_allowed("http://example.test/live/index.m3u8"));
    CHECK(!sf_http_stream_url_is_allowed("ftp://example.test/live.ts"));
    CHECK(sf_http_stream_url_same_origin("http://example.test/a", "http://EXAMPLE.test/b"));
    CHECK(!sf_http_stream_url_same_origin("http://example.test/a", "https://example.test/b"));
    CHECK(!sf_http_url_is_allowed(NULL));
    CHECK(!sf_http_url_is_allowed(""));
    CHECK(!sf_http_url_is_allowed("http://example.test/path"));
    CHECK(!sf_http_url_is_allowed("https:///missing-host"));
    CHECK(!sf_http_url_is_allowed("https://user@example.test/path"));
    CHECK(!sf_http_url_is_allowed("https://bad host/path"));
    CHECK(!sf_http_url_is_allowed("https://example.test:0/path"));
    CHECK(!sf_http_url_is_allowed("https://example.test:65536/path"));
    CHECK(!sf_http_url_is_allowed("https://-bad.example/path"));
    CHECK(!sf_http_url_is_allowed("https://bad..example/path"));
    return 0;
}


static int test_dailymotion_video_id(void)
{
    char id[SF_MEDIA_ID_MAX];
    CHECK(sf_dailymotion_parse_video_id(
        "https://www.dailymotion.com/video/x8abc12_sample-title", id, sizeof(id)
    ) == SF_PROVIDER_OK);
    CHECK(strcmp(id, "x8abc12") == 0);
    CHECK(sf_dailymotion_parse_video_id(
        "https://geo.dailymotion.com/player/xtv3w.html?video=x7def34",
        id, sizeof(id)
    ) == SF_PROVIDER_OK);
    CHECK(strcmp(id, "x7def34") == 0);
    CHECK(sf_dailymotion_parse_video_id("x9ghi56", id, sizeof(id)) == SF_PROVIDER_OK);
    CHECK(strcmp(id, "x9ghi56") == 0);
    CHECK(sf_dailymotion_parse_video_id(
        "http://www.dailymotion.com/video/x8abc12", id, sizeof(id)
    ) == SF_PROVIDER_ERR_PARSE);
    CHECK(sf_dailymotion_parse_video_id(
        "https://evil.example/video/x8abc12", id, sizeof(id)
    ) == SF_PROVIDER_ERR_PARSE);
    CHECK(sf_dailymotion_parse_video_id("bad id", id, sizeof(id)) == SF_PROVIDER_ERR_PARSE);
    return 0;
}

static int test_dailymotion_parser(void)
{
    static const char response[] =
        "{\"qualities\":{\"auto\":["
        "{\"type\":\"application/dash+xml\",\"url\":\"https://cdn.example.test/video/manifest.mpd\"},"
        "{\"type\":\"application/vnd.apple.mpegurl\",\"url\":\"https://cdn.example.test/video/master.m3u8?token=abc\"}]}}";
    static const char dash_only[] =
        "{\"qualities\":{\"auto\":[{\"url\":\"https://cdn.example.test/video/manifest.mpd\"}]}}";
    static const char unsafe[] =
        "{\"qualities\":{\"auto\":[{\"url\":\"http://cdn.example.test/video/master.m3u8\"}]}}";
    SfStream stream;
    memset(&stream, 0, sizeof(stream));
    CHECK(sf_dailymotion_parse_response(response, sizeof(response) - 1, &stream) == SF_PROVIDER_OK);
    CHECK(stream.protocol == SF_STREAM_HLS);
    CHECK(strcmp(stream.url, "https://cdn.example.test/video/master.m3u8?token=abc") == 0);
    CHECK(stream.header_count == 1);
    CHECK(strcmp(stream.headers[0].name, "Referer") == 0);
    CHECK(strcmp(stream.headers[0].value, "https://geo.dailymotion.com") == 0);
    CHECK(sf_dailymotion_parse_response(dash_only, sizeof(dash_only) - 1, &stream) == SF_PROVIDER_ERR_UNSUPPORTED);
    CHECK(sf_dailymotion_parse_response(unsafe, sizeof(unsafe) - 1, &stream) == SF_PROVIDER_ERR_UNSUPPORTED);
    CHECK(sf_dailymotion_parse_response("{bad", 4, &stream) == SF_PROVIDER_ERR_PARSE);
    CHECK(sf_dailymotion_parse_response(response, sizeof(response) - 1, NULL) == SF_PROVIDER_ERR_PARSE);
    return 0;
}

static int test_direct_hls_extractor(void)
{
    SfStream stream;
    memset(&stream, 0, sizeof(stream));
    CHECK(sf_extractor_resolve_direct_stream(
        "https://cdn.example.test/live/index.m3u8?token=abc", &stream
    ) == SF_PROVIDER_OK);
    CHECK(stream.protocol == SF_STREAM_HLS);
    CHECK(strcmp(stream.mime_type, "application/vnd.apple.mpegurl") == 0);
    CHECK(strcmp(stream.url, "https://cdn.example.test/live/index.m3u8?token=abc") == 0);
    CHECK(sf_extractor_resolve_direct_stream("http://cdn.example.test/live.m3u8", &stream)
        == SF_PROVIDER_OK);
    CHECK(stream.protocol == SF_STREAM_HLS);
    CHECK(sf_extractor_resolve_direct_stream("https://cdn.example.test/live/123.ts?token=abc", &stream)
        == SF_PROVIDER_OK);
    CHECK(stream.protocol == SF_STREAM_MPEG_TS);
    CHECK(strcmp(stream.mime_type, "video/mp2t") == 0);
    CHECK(sf_extractor_resolve_direct_stream("http://cdn.example.test/live/123.ts", &stream)
        == SF_PROVIDER_OK);
    CHECK(stream.protocol == SF_STREAM_MPEG_TS);
    CHECK(sf_extractor_resolve_direct_stream("https://cdn.example.test/live/channel?id=42", &stream)
        == SF_PROVIDER_OK);
    CHECK(stream.protocol == SF_STREAM_AUTO);
    CHECK(sf_extractor_resolve_direct_stream("https://cdn.example.test/live/manifest.mpd", &stream)
        == SF_PROVIDER_ERR_UNSUPPORTED);
    CHECK(sf_extractor_resolve_direct_stream("https://cdn.example.test/player?id=1", &stream)
        == SF_PROVIDER_ERR_UNSUPPORTED);
    CHECK(sf_extractor_resolve_direct_stream("https://cdn.example.test/player?id=live", &stream)
        == SF_PROVIDER_ERR_UNSUPPORTED);
    CHECK(sf_extractor_resolve_direct_stream("https://user@cdn.example.test/live.m3u8", &stream)
        == SF_PROVIDER_ERR_PARSE);
    CHECK(sf_extractor_resolve_direct_stream("https://cdn.example.test/live.m3u8", NULL)
        == SF_PROVIDER_ERR_PARSE);
    return 0;
}

static int test_streamingcommunity_inertia_page(void)
{
    static const char html[] =
        "<html><div id=\"app\" data-page=\"{&quot;version&quot;:&quot;v1.2.3&quot;,&quot;props&quot;:{&quot;title&quot;:{&quot;name&quot;:&quot;L&#039;isola&quot;}}}\"></div></html>";
    char json[512], version[SF_SC_INERTIA_VERSION_MAX];
    size_t written = 0;
    SfMediaItem item;
    CHECK(sf_sc_parse_inertia_page(html, sizeof(html) - 1, json, sizeof(json),
        &written, version, sizeof(version)) == SF_PROVIDER_OK);
    CHECK(written > 0);
    CHECK(strcmp(version, "v1.2.3") == 0);
    CHECK(strstr(json, "\"name\":\"L'isola\"") != NULL);
    CHECK(sf_sc_parse_inertia_page("<html></html>", 13, json, sizeof(json),
        &written, version, sizeof(version)) == SF_PROVIDER_ERR_PARSE);
    CHECK(sf_sc_parse_details(json, written, "it", "streamingunity.fun", &item)
        == SF_PROVIDER_ERR_PARSE);
    return 0;
}


static int test_xmltv_parser(void)
{
    static const char xml[] =
        "<?xml version=\"1.0\"?><tv>"
        "<programme start=\"20261203170000 +0100\" stop=\"20261203180000 +0100\" channel=\"rai1.it\">"
        "<title>Notizie &amp; attualita</title><desc>Edizione &lt;sera&gt;</desc></programme>"
        "<programme start=\"20261203180000 +0100\" stop=\"20261203190000 +0100\" channel=\"rai1.it\">"
        "<title>Film successivo</title></programme>"
        "<programme start=\"20261203170000 +0100\" stop=\"20261203180000 +0100\" channel=\"other.it\">"
        "<title>Altro canale</title></programme></tv>";
    SfXmltvProgramme programmes[4], current, next;
    size_t count = 0;
    int64_t now = 1796315400; /* 2026-12-03 17:30 UTC */
    int found;
    CHECK(sf_xmltv_parse(xml, sizeof(xml) - 1, programmes, 4, &count) == 0);
    CHECK(count == 3);
    CHECK(strcmp(programmes[0].channel_id, "rai1.it") == 0);
    CHECK(strcmp(programmes[0].title, "Notizie & attualita") == 0);
    CHECK(strcmp(programmes[0].description, "Edizione <sera>") == 0);
    found = sf_xmltv_find_current_next(programmes, count, "rai1.it",
        now, &current, &next);
    CHECK(found == 3);
    CHECK(strcmp(current.title, "Notizie & attualita") == 0);
    CHECK(strcmp(next.title, "Film successivo") == 0);
    CHECK(sf_xmltv_parse(xml, sizeof(xml) - 1, programmes, 1, &count) == -2);
    return 0;
}

int main(void)
{
    if (test_yuv420sp_to_rgba8888() != 0 ||
        test_vitaiptv_hls_parser() != 0 ||
        test_vitaiptv_vod_container_probe() != 0 ||
        test_https_url_policy() != 0 ||
        test_streamingcommunity_archive_url() != 0 ||
        test_streamingcommunity_details() != 0 ||
        test_streamingcommunity_inertia_page() != 0 ||
        test_streamingcommunity_parser() != 0 ||
        test_catalogue() != 0 ||
        test_provider_registry() != 0 ||
        test_iptv_presets() != 0 ||
        test_persist_atomic_files() != 0 ||
        test_favorites_survive_interrupted_save() != 0 ||
        test_iptv_m3u_parser() != 0 ||
        test_xmltv_parser() != 0 ||
        test_extractor_registry() != 0 ||
        test_direct_hls_extractor() != 0 ||
        test_dailymotion_video_id() != 0 ||
        test_dailymotion_parser() != 0 ||
        test_tmdb_movie_parser() != 0 ||
        test_tmdb_search_capacity_ignores_invalid_rows() != 0 ||
        test_tmdb_genre_parser() != 0 ||
        test_tmdb_detail_parser() != 0 ||
        test_tmdb_seasons_episodes_parser() != 0) {
        return 1;
    }

    puts("Streamflix NuVita core tests: OK");
    return 0;
}
