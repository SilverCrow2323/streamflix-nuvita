#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include <jansson.h>

#include "streamflix/tmdb.h"

static void sf_copy_text(char *destination, size_t capacity, const char *source)
{
    if (capacity == 0) {
        return;
    }
    if (source == NULL) {
        destination[0] = '\0';
        return;
    }
    snprintf(destination, capacity, "%s", source);
}

static unsigned short sf_parse_year(const char *date)
{
    unsigned int year = 0;
    size_t i;

    if (date == NULL || strlen(date) < 4) {
        return 0;
    }
    for (i = 0; i < 4; ++i) {
        if (!isdigit((unsigned char)date[i])) {
            return 0;
        }
        year = year * 10u + (unsigned int)(date[i] - '0');
    }
    if (year < 1888 || year > 2200) {
        return 0;
    }
    return (unsigned short)year;
}

static SfProviderResult sf_tmdb_parse_search(
    const char *json_data,
    size_t json_size,
    SfMediaItem *items,
    size_t capacity,
    size_t *written,
    const char *title_key,
    const char *date_key,
    SfMediaType media_type
)
{
    json_error_t error;
    json_t *root;
    json_t *results;
    size_t index;
    size_t count = 0;

    if (written == NULL) {
        return SF_PROVIDER_ERR_PARSE;
    }
    *written = 0;

    if (json_data == NULL || json_size == 0 ||
        (items == NULL && capacity != 0)) {
        return SF_PROVIDER_ERR_PARSE;
    }

    root = json_loadb(json_data, json_size, JSON_REJECT_DUPLICATES, &error);
    if (!json_is_object(root)) {
        if (root != NULL) {
            json_decref(root);
        }
        return SF_PROVIDER_ERR_PARSE;
    }

    results = json_object_get(root, "results");
    if (!json_is_array(results)) {
        json_decref(root);
        return SF_PROVIDER_ERR_PARSE;
    }

    for (index = 0; index < json_array_size(results); ++index) {
        json_t *entry = json_array_get(results, index);
        json_t *id_value;
        json_t *title_value;
        json_t *overview_value;
        json_t *poster_value;
        json_t *date_value;
        json_t *rating_value;
        const char *title;
        const char *overview;
        const char *poster;
        const char *release_date;
        json_int_t media_id;
        double rating;
        SfMediaItem *item;

        if (!json_is_object(entry)) {
            continue;
        }

        id_value = json_object_get(entry, "id");
        title_value = json_object_get(entry, title_key);
        if (!json_is_integer(id_value) || !json_is_string(title_value)) {
            continue;
        }
        media_id = json_integer_value(id_value);
        if (media_id <= 0) {
            continue;
        }
        if (count >= capacity) {
            *written = count;
            json_decref(root);
            return SF_PROVIDER_ERR_CAPACITY;
        }

        title = json_string_value(title_value);
        overview_value = json_object_get(entry, "overview");
        poster_value = json_object_get(entry, "poster_path");
        date_value = json_object_get(entry, date_key);
        rating_value = json_object_get(entry, "vote_average");

        overview = json_is_string(overview_value)
            ? json_string_value(overview_value) : NULL;
        poster = json_is_string(poster_value)
            ? json_string_value(poster_value) : NULL;
        release_date = json_is_string(date_value)
            ? json_string_value(date_value) : NULL;

        item = &items[count];
        memset(item, 0, sizeof(*item));
        snprintf(item->id, sizeof(item->id), "%lld", (long long)media_id);
        sf_copy_text(item->provider_id, sizeof(item->provider_id), "tmdb");
        sf_copy_text(item->title, sizeof(item->title), title);
        sf_copy_text(item->overview, sizeof(item->overview), overview);

        if (poster != NULL && poster[0] != '\0') {
            snprintf(
                item->poster_url,
                sizeof(item->poster_url),
                "https://image.tmdb.org/t/p/w185%s%s",
                poster[0] == '/' ? "" : "/",
                poster
            );
        }

        item->year = sf_parse_year(release_date);
        item->type = media_type;

        if (json_is_number(rating_value)) {
            rating = json_number_value(rating_value);
            if (rating < 0.0) {
                rating = 0.0;
            } else if (rating > 10.0) {
                rating = 10.0;
            }
            item->rating_tenths = (unsigned char)(rating * 10.0 + 0.5);
        }
        ++count;
    }

    *written = count;
    json_decref(root);
    return SF_PROVIDER_OK;
}

SfProviderResult sf_tmdb_parse_movie_search(
    const char *json_data,
    size_t json_size,
    SfMediaItem *items,
    size_t capacity,
    size_t *written
)
{
    return sf_tmdb_parse_search(
        json_data, json_size, items, capacity, written,
        "title", "release_date", SF_MEDIA_MOVIE
    );
}

SfProviderResult sf_tmdb_parse_tv_search(
    const char *json_data,
    size_t json_size,
    SfMediaItem *items,
    size_t capacity,
    size_t *written
)
{
    return sf_tmdb_parse_search(
        json_data, json_size, items, capacity, written,
        "name", "first_air_date", SF_MEDIA_TV_SHOW
    );
}

SfProviderResult sf_tmdb_parse_genres(
    const char *json_data, size_t json_size,
    SfGenre *genres, size_t capacity, size_t *written
)
{
    json_error_t error;
    json_t *root;
    json_t *array;
    size_t i;
    size_t count = 0;

    if (written == NULL) {
        return SF_PROVIDER_ERR_PARSE;
    }
    *written = 0;
    if (json_data == NULL || json_size == 0 ||
        (genres == NULL && capacity != 0)) {
        return SF_PROVIDER_ERR_PARSE;
    }

    root = json_loadb(json_data, json_size, JSON_REJECT_DUPLICATES, &error);
    if (!json_is_object(root)) {
        if (root != NULL) {
            json_decref(root);
        }
        return SF_PROVIDER_ERR_PARSE;
    }

    array = json_object_get(root, "genres");
    if (!json_is_array(array)) {
        json_decref(root);
        return SF_PROVIDER_ERR_PARSE;
    }

    for (i = 0; i < json_array_size(array); ++i) {
        json_t *entry = json_array_get(array, i);
        json_t *id_value;
        json_t *name_value;
        json_int_t id;
        const char *name;

        if (!json_is_object(entry)) {
            continue;
        }
        id_value = json_object_get(entry, "id");
        name_value = json_object_get(entry, "name");
        if (!json_is_integer(id_value) || !json_is_string(name_value)) {
            continue;
        }
        id = json_integer_value(id_value);
        name = json_string_value(name_value);
        if (id <= 0 || id > SF_GENRE_ID_MAX || name == NULL || name[0] == '\\0') {
            continue;
        }
        if (count >= capacity) {
            *written = count;
            json_decref(root);
            return SF_PROVIDER_ERR_CAPACITY;
        }
        genres[count].id = (int)id;
        sf_copy_text(genres[count].name, sizeof(genres[count].name), name);
        ++count;
    }

    *written = count;
    json_decref(root);
    return SF_PROVIDER_OK;
}

static SfProviderResult sf_tmdb_parse_details(
    const char *json_data,
    size_t json_size,
    SfMediaItem *item,
    const char *title_key,
    const char *date_key,
    SfMediaType media_type
)
{
    json_error_t error;
    json_t *root;
    json_t *id_value;
    json_t *title_value;
    json_t *overview_value;
    json_t *poster_value;
    json_t *backdrop_value;
    json_t *date_value;
    json_t *rating_value;
    json_t *runtime_value;
    const char *title;
    const char *overview;
    const char *poster;
    const char *backdrop;
    const char *release_date;
    json_int_t media_id;
    double rating;
    int runtime = 0;

    if (json_data == NULL || json_size == 0 || item == NULL) {
        return SF_PROVIDER_ERR_PARSE;
    }

    root = json_loadb(json_data, json_size, JSON_REJECT_DUPLICATES, &error);
    if (!json_is_object(root)) {
        if (root != NULL) {
            json_decref(root);
        }
        return SF_PROVIDER_ERR_PARSE;
    }

    id_value = json_object_get(root, "id");
    title_value = json_object_get(root, title_key);
    if (!json_is_integer(id_value) || !json_is_string(title_value)) {
        json_decref(root);
        return SF_PROVIDER_ERR_PARSE;
    }

    media_id = json_integer_value(id_value);
    if (media_id <= 0) {
        json_decref(root);
        return SF_PROVIDER_ERR_PARSE;
    }

    overview_value = json_object_get(root, "overview");
    poster_value = json_object_get(root, "poster_path");
    backdrop_value = json_object_get(root, "backdrop_path");
    date_value = json_object_get(root, date_key);
    rating_value = json_object_get(root, "vote_average");
    runtime_value = json_object_get(root, "runtime");

    title = json_string_value(title_value);
    overview = json_is_string(overview_value)
        ? json_string_value(overview_value) : NULL;
    poster = json_is_string(poster_value)
        ? json_string_value(poster_value) : NULL;
    backdrop = json_is_string(backdrop_value)
        ? json_string_value(backdrop_value) : NULL;
    release_date = json_is_string(date_value)
        ? json_string_value(date_value) : NULL;

    memset(item, 0, sizeof(*item));
    snprintf(item->id, sizeof(item->id), "%lld", (long long)media_id);
    sf_copy_text(item->provider_id, sizeof(item->provider_id), "tmdb");
    sf_copy_text(item->title, sizeof(item->title), title);
    sf_copy_text(item->overview, sizeof(item->overview), overview);
    item->year = sf_parse_year(release_date);
    item->type = media_type;

    if (poster != NULL && poster[0] != '\0') {
        snprintf(item->poster_url, sizeof(item->poster_url),
            "https://image.tmdb.org/t/p/w185%s%s",
            poster[0] == '/' ? "" : "/", poster);
    }
    if (backdrop != NULL && backdrop[0] != '\0') {
        snprintf(item->backdrop_url, sizeof(item->backdrop_url),
            "https://image.tmdb.org/t/p/w780%s%s",
            backdrop[0] == '/' ? "" : "/", backdrop);
    }

    if (media_type == SF_MEDIA_MOVIE && json_is_integer(runtime_value)) {
        runtime = (int)json_integer_value(runtime_value);
    } else if (media_type == SF_MEDIA_TV_SHOW) {
        json_t *runtime_array = json_object_get(root, "episode_run_time");
        if (json_is_array(runtime_array) && json_array_size(runtime_array) > 0) {
            json_t *first_runtime = json_array_get(runtime_array, 0);
            if (json_is_integer(first_runtime)) {
                runtime = (int)json_integer_value(first_runtime);
            }
        }
    }
    if (runtime > 0 && runtime <= 1000) {
        item->duration_minutes = (unsigned short)runtime;
    }

    if (json_is_number(rating_value)) {
        rating = json_number_value(rating_value);
        if (rating < 0.0) {
            rating = 0.0;
        } else if (rating > 10.0) {
            rating = 10.0;
        }
        item->rating_tenths = (unsigned char)(rating * 10.0 + 0.5);
    }

    json_decref(root);
    return SF_PROVIDER_OK;
}

SfProviderResult sf_tmdb_parse_movie_details(
    const char *json_data, size_t json_size, SfMediaItem *item
)
{
    return sf_tmdb_parse_details(
        json_data, json_size, item,
        "title", "release_date", SF_MEDIA_MOVIE
    );
}

SfProviderResult sf_tmdb_parse_tv_details(
    const char *json_data, size_t json_size, SfMediaItem *item
)
{
    return sf_tmdb_parse_details(
        json_data, json_size, item,
        "name", "first_air_date", SF_MEDIA_TV_SHOW
    );
}

SfProviderResult sf_tmdb_parse_tv_seasons(
    const char *json_data, size_t json_size,
    SfSeason *seasons, size_t capacity, size_t *written
)
{
    json_error_t error;
    json_t *root;
    json_t *array;
    size_t i;
    size_t count = 0;

    if (written == NULL) {
        return SF_PROVIDER_ERR_PARSE;
    }
    *written = 0;
    if (json_data == NULL || json_size == 0 ||
        (seasons == NULL && capacity != 0)) {
        return SF_PROVIDER_ERR_PARSE;
    }

    root = json_loadb(json_data, json_size, JSON_REJECT_DUPLICATES, &error);
    if (!json_is_object(root)) {
        if (root != NULL) json_decref(root);
        return SF_PROVIDER_ERR_PARSE;
    }
    array = json_object_get(root, "seasons");
    if (!json_is_array(array)) {
        json_decref(root);
        return SF_PROVIDER_ERR_PARSE;
    }

    for (i = 0; i < json_array_size(array); ++i) {
        json_t *entry = json_array_get(array, i);
        json_t *number;
        if (!json_is_object(entry)) {
            continue;
        }
        number = json_object_get(entry, "season_number");
        json_t *name = json_object_get(entry, "name");
        json_t *overview = json_object_get(entry, "overview");
        json_t *poster = json_object_get(entry, "poster_path");
        json_t *episode_count = json_object_get(entry, "episode_count");
        json_t *air_date = json_object_get(entry, "air_date");
        const char *poster_path;
        const char *date;
        SfSeason *season;
        json_int_t season_number;

        if (!json_is_object(entry) || !json_is_integer(number) ||
            !json_is_string(name)) {
            continue;
        }
        season_number = json_integer_value(number);
        if (season_number < 0 || season_number > 100) {
            continue;
        }
        if (count >= capacity) {
            *written = count;
            json_decref(root);
            return SF_PROVIDER_ERR_CAPACITY;
        }

        season = &seasons[count++];
        memset(season, 0, sizeof(*season));
        season->season_number = (int)season_number;
        sf_copy_text(season->name, sizeof(season->name),
            json_string_value(name));
        if (json_is_string(overview)) {
            sf_copy_text(season->overview, sizeof(season->overview),
                json_string_value(overview));
        }
        if (json_is_integer(episode_count)) {
            json_int_t value = json_integer_value(episode_count);
            if (value >= 0 && value <= 1000) {
                season->episode_count = (unsigned short)value;
            }
        }
        if (json_is_string(air_date)) {
            date = json_string_value(air_date);
            season->year = sf_parse_year(date);
        }
        if (json_is_string(poster)) {
            poster_path = json_string_value(poster);
            if (poster_path != NULL && poster_path[0] != '\0') {
                snprintf(season->poster_url, sizeof(season->poster_url),
                    "https://image.tmdb.org/t/p/w185%s%s",
                    poster_path[0] == '/' ? "" : "/", poster_path);
            }
        }
    }

    *written = count;
    json_decref(root);
    return SF_PROVIDER_OK;
}

SfProviderResult sf_tmdb_parse_season_episodes(
    const char *json_data, size_t json_size,
    SfEpisode *episodes, size_t capacity, size_t *written
)
{
    json_error_t error;
    json_t *root;
    json_t *array;
    size_t i;
    size_t count = 0;

    if (written == NULL) {
        return SF_PROVIDER_ERR_PARSE;
    }
    *written = 0;
    if (json_data == NULL || json_size == 0 ||
        (episodes == NULL && capacity != 0)) {
        return SF_PROVIDER_ERR_PARSE;
    }

    root = json_loadb(json_data, json_size, JSON_REJECT_DUPLICATES, &error);
    if (!json_is_object(root)) {
        if (root != NULL) json_decref(root);
        return SF_PROVIDER_ERR_PARSE;
    }
    array = json_object_get(root, "episodes");
    if (!json_is_array(array)) {
        json_decref(root);
        return SF_PROVIDER_ERR_PARSE;
    }

    for (i = 0; i < json_array_size(array); ++i) {
        json_t *entry = json_array_get(array, i);
        json_t *id;
        if (!json_is_object(entry)) {
            continue;
        }
        id = json_object_get(entry, "id");
        json_t *number = json_object_get(entry, "episode_number");
        json_t *season = json_object_get(entry, "season_number");
        json_t *name = json_object_get(entry, "name");
        json_t *overview = json_object_get(entry, "overview");
        json_t *runtime = json_object_get(entry, "runtime");
        SfEpisode *episode;
        json_int_t episode_id;

        if (!json_is_object(entry) || !json_is_integer(id) ||
            !json_is_integer(number) || !json_is_integer(season) ||
            !json_is_string(name)) {
            continue;
        }
        episode_id = json_integer_value(id);
        if (episode_id <= 0) {
            continue;
        }
        if (count >= capacity) {
            *written = count;
            json_decref(root);
            return SF_PROVIDER_ERR_CAPACITY;
        }

        episode = &episodes[count++];
        memset(episode, 0, sizeof(*episode));
        snprintf(episode->id, sizeof(episode->id), "%lld",
            (long long)episode_id);
        sf_copy_text(episode->name, sizeof(episode->name),
            json_string_value(name));
        if (json_is_string(overview)) {
            sf_copy_text(episode->overview, sizeof(episode->overview),
                json_string_value(overview));
        }
        if (json_integer_value(number) >= 0 &&
            json_integer_value(number) <= 1000) {
            episode->episode_number =
                (unsigned short)json_integer_value(number);
        }
        if (json_integer_value(season) >= 0 &&
            json_integer_value(season) <= 100) {
            episode->season_number =
                (unsigned short)json_integer_value(season);
        }
        if (json_is_integer(runtime)) {
            json_int_t value = json_integer_value(runtime);
            if (value > 0 && value <= 1000) {
                episode->runtime_minutes = (unsigned short)value;
            }
        }
    }

    *written = count;
    json_decref(root);
    return SF_PROVIDER_OK;
}

