#include <ctype.h>
#include <stdio.h>
#include <strings.h>
#include <string.h>
#include "streamflix/streamingcommunity.h"
#include "streamflix/http.h"
#include "streamflix/http_stream.h"
#define SC_RESPONSE_CAPACITY SF_HTTP_MAX_BODY
#define SC_URL_CAPACITY 2048
static char sc_response[SC_RESPONSE_CAPACITY];
static int sc_encode(const char *src,char *dst,size_t cap){
 static const char hex[]="0123456789ABCDEF";size_t n=0;if(!src||!dst||!cap)return 0;
 while(*src){unsigned char c=(unsigned char)*src++;if(isalnum(c)||c=='-'||c=='_'||c=='.'||c=='~'){if(n+1>=cap)return 0;dst[n++]=(char)c;}else{if(n+3>=cap)return 0;dst[n++]='%';dst[n++]=hex[c>>4];dst[n++]=hex[c&15];}}
 dst[n]=0;return 1;
}
static int sc_valid_domain(const char*d){const unsigned char*p=(const unsigned char*)d;if(!p||!*p)return 0;for(;*p;p++)if(!(isalnum(*p)||*p=='.'||*p=='-'))return 0;return 1;}
static int sc_valid_language(const char*l){return l&&(!strcmp(l,"it")||!strcmp(l,"en"));}
static SfProviderResult sc_fetch_parse(const char*url,const char*key,const char*lang,const char*domain,SfMediaItem*items,size_t cap,size_t*written){
 size_t bytes=0;int status=0;SfHttpStreamHeader headers[5];SfProviderResult r;
 memset(headers,0,sizeof(headers));
 snprintf(headers[0].name,sizeof(headers[0].name),"Accept");
 snprintf(headers[0].value,sizeof(headers[0].value),"application/json, text/plain, */*");
 snprintf(headers[1].name,sizeof(headers[1].name),"Accept-Language");
 snprintf(headers[1].value,sizeof(headers[1].value),"%s",strcmp(lang,"en")==0?"en-US,en;q=0.9":"it-IT,it;q=0.9");
 snprintf(headers[2].name,sizeof(headers[2].name),"Cookie");
 snprintf(headers[2].value,sizeof(headers[2].value),"language=%s",lang);
 snprintf(headers[3].name,sizeof(headers[3].name),"Referer");
 snprintf(headers[3].value,sizeof(headers[3].value),"https://%s/%s/",domain,lang);
 snprintf(headers[4].name,sizeof(headers[4].name),"User-Agent");
 snprintf(headers[4].value,sizeof(headers[4].value),"Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 Chrome/124.0.0.0 Safari/537.36");
 r=sf_http_get_with_headers(url,headers,5,sc_response,sizeof(sc_response),&bytes,&status);if(r!=SF_PROVIDER_OK)return r;
 return !strcmp(key,"data")?sf_sc_parse_search(sc_response,bytes,lang,domain,items,cap,written):sf_sc_parse_archive(sc_response,bytes,lang,domain,items,cap,written);
}
SfProviderResult sf_sc_search(const char*domain,const char*language,const char*query,unsigned int page,SfMediaItem*items,size_t capacity,size_t*written){
 char encoded[576],url[SC_URL_CAPACITY];int n;
 if(!sc_valid_domain(domain)||!sc_valid_language(language)||!query||!*query||strlen(query)>=192||(!items&&capacity)||!written)return SF_PROVIDER_ERR_PARSE;
 *written=0;if(!sc_encode(query,encoded,sizeof(encoded)))return SF_PROVIDER_ERR_CAPACITY;if(page==0)page=1;if(page>500)page=500;
 n=snprintf(url,sizeof(url),"https://%s/%s/search?q=%s&page=%u&lang=%s",domain,language,encoded,page,language);
 if(n<0||(size_t)n>=sizeof(url))return SF_PROVIDER_ERR_CAPACITY;return sc_fetch_parse(url,"data",language,domain,items,capacity,written);
}
static SfProviderResult sc_archive(const char*domain,const char*language,unsigned int page,const char*type,SfMediaItem*items,size_t capacity,size_t*written){
 char url[SC_URL_CAPACITY];SfProviderResult r;
 if((!items&&capacity)||!written)return SF_PROVIDER_ERR_PARSE;
 *written=0;
 r=sf_sc_build_archive_url(domain,language,page,type,url,sizeof(url));
 if(r!=SF_PROVIDER_OK)return r;
 return sc_fetch_parse(url,"titles",language,domain,items,capacity,written);
}
SfProviderResult sf_sc_get_movies(const char*d,const char*l,unsigned int p,SfMediaItem*i,size_t c,size_t*w){return sc_archive(d,l,p,"movie",i,c,w);}
SfProviderResult sf_sc_get_tv_shows(const char*d,const char*l,unsigned int p,SfMediaItem*i,size_t c,size_t*w){return sc_archive(d,l,p,"tv",i,c,w);}

static char sc_cached_version[SF_SC_INERTIA_VERSION_MAX];
static char sc_inertia_json[SC_RESPONSE_CAPACITY];
static char sc_cached_domain[128];
static char sc_cached_language[8];

static int sc_valid_media_id(const char *id)
{
    const unsigned char *p = (const unsigned char *)id;
    if (!p || !*p || strlen(id) >= SF_MEDIA_ID_MAX) return 0;
    for (; *p; ++p) if (!(isalnum(*p) || *p == '-')) return 0;
    return 1;
}

static SfProviderResult sc_get_page_version(const char *domain, const char *language)
{
    char url[SC_URL_CAPACITY], version[SF_SC_INERTIA_VERSION_MAX];
    size_t bytes = 0, json_size = 0;
    int status = 0, n;
    SfHttpStreamHeader headers[4];
    n = snprintf(url, sizeof(url), "https://%s/%s/", domain, language);
    if (n < 0 || (size_t)n >= sizeof(url)) return SF_PROVIDER_ERR_CAPACITY;
    memset(headers, 0, sizeof(headers));
    snprintf(headers[0].name, sizeof(headers[0].name), "Accept");
    snprintf(headers[0].value, sizeof(headers[0].value), "text/html,application/xhtml+xml");
    snprintf(headers[1].name, sizeof(headers[1].name), "Accept-Language");
    snprintf(headers[1].value, sizeof(headers[1].value), "%s", strcmp(language, "en") == 0 ? "en-US,en;q=0.9" : "it-IT,it;q=0.9");
    snprintf(headers[2].name, sizeof(headers[2].name), "Cookie");
    snprintf(headers[2].value, sizeof(headers[2].value), "language=%s", language);
    snprintf(headers[3].name, sizeof(headers[3].name), "User-Agent");
    snprintf(headers[3].value, sizeof(headers[3].value), "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 Chrome/124.0.0.0 Safari/537.36");
    {
        SfProviderResult r = sf_http_get_with_headers(url, headers, 4, sc_response,
            sizeof(sc_response), &bytes, &status);
        if (r != SF_PROVIDER_OK) return r;
    }
    if (sf_sc_parse_inertia_page(sc_response, bytes, sc_inertia_json, sizeof(sc_inertia_json),
        &json_size, version, sizeof(version)) != SF_PROVIDER_OK || version[0] == 0)
        return SF_PROVIDER_ERR_PARSE;
    snprintf(sc_cached_version, sizeof(sc_cached_version), "%s", version);
    snprintf(sc_cached_domain, sizeof(sc_cached_domain), "%s", domain);
    snprintf(sc_cached_language, sizeof(sc_cached_language), "%s", language);
    return SF_PROVIDER_OK;
}

SfProviderResult sf_sc_get_details(const char *domain, const char *language,
    const char *media_id, SfMediaItem *item)
{
    char url[SC_URL_CAPACITY], referer[SC_URL_CAPACITY];
    SfHttpStreamHeader headers[7];
    size_t bytes = 0;
    int status = 0, n, attempt;
    SfProviderResult result;
    if (!sc_valid_domain(domain) || !sc_valid_language(language) ||
        !sc_valid_media_id(media_id) || !item) return SF_PROVIDER_ERR_PARSE;
    if (strcmp(sc_cached_domain, domain) != 0 ||
        strcmp(sc_cached_language, language) != 0 || sc_cached_version[0] == 0) {
        result = sc_get_page_version(domain, language);
        if (result != SF_PROVIDER_OK) return result;
    }
    n = snprintf(referer, sizeof(referer), "https://%s/%s/", domain, language);
    if (n < 0 || (size_t)n >= sizeof(referer)) return SF_PROVIDER_ERR_CAPACITY;
    n = snprintf(url, sizeof(url), "https://%s/%s/titles/%s?lang=%s",
        domain, language, media_id, language);
    if (n < 0 || (size_t)n >= sizeof(url)) return SF_PROVIDER_ERR_CAPACITY;

    for (attempt = 0; attempt < 2; ++attempt) {
        memset(headers, 0, sizeof(headers));
        snprintf(headers[0].name, sizeof(headers[0].name), "X-Inertia");
        snprintf(headers[0].value, sizeof(headers[0].value), "true");
        snprintf(headers[1].name, sizeof(headers[1].name), "X-Inertia-Version");
        snprintf(headers[1].value, sizeof(headers[1].value), "%s", sc_cached_version);
        snprintf(headers[2].name, sizeof(headers[2].name), "X-Requested-With");
        snprintf(headers[2].value, sizeof(headers[2].value), "XMLHttpRequest");
        snprintf(headers[3].name, sizeof(headers[3].name), "Accept");
        snprintf(headers[3].value, sizeof(headers[3].value), "application/json, text/plain, */*");
        snprintf(headers[4].name, sizeof(headers[4].name), "Referer");
        snprintf(headers[4].value, sizeof(headers[4].value), "%s", referer);
        snprintf(headers[5].name, sizeof(headers[5].name), "Cookie");
        snprintf(headers[5].value, sizeof(headers[5].value), "language=%s", language);
        snprintf(headers[6].name, sizeof(headers[6].name), "User-Agent");
        snprintf(headers[6].value, sizeof(headers[6].value), "%s",
            "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 Chrome/124.0.0.0 Safari/537.36");
        result = sf_http_get_with_headers(url, headers, 7, sc_response,
            sizeof(sc_response), &bytes, &status);
        if (result == SF_PROVIDER_OK)
            return sf_sc_parse_details(sc_response, bytes, language, domain, item);
        if (status != 409 || attempt != 0) return result;
        result = sc_get_page_version(domain, language);
        if (result != SF_PROVIDER_OK) return result;
    }
    return SF_PROVIDER_ERR_NETWORK;
}


/* Shared Inertia request path for title seasons and loaded season episodes. */
static SfProviderResult sc_inertia_get(const char *domain, const char *language,
    const char *path, size_t *response_size)
{
    char url[SC_URL_CAPACITY], referer[SC_URL_CAPACITY];
    SfHttpStreamHeader headers[7];
    int n, status = 0, attempt;
    SfProviderResult result;
    if (!sc_valid_domain(domain) || !sc_valid_language(language) ||
        !path || path[0] != '/' || !response_size)
        return SF_PROVIDER_ERR_PARSE;
    *response_size = 0;
    if (strcmp(sc_cached_domain, domain) != 0 ||
        strcmp(sc_cached_language, language) != 0 || sc_cached_version[0] == 0) {
        result = sc_get_page_version(domain, language);
        if (result != SF_PROVIDER_OK) return result;
    }
    n = snprintf(referer, sizeof(referer), "https://%s/%s/", domain, language);
    if (n < 0 || (size_t)n >= sizeof(referer)) return SF_PROVIDER_ERR_CAPACITY;
    n = snprintf(url, sizeof(url), "https://%s/%s%s", domain, language, path);
    if (n < 0 || (size_t)n >= sizeof(url)) return SF_PROVIDER_ERR_CAPACITY;
    for (attempt = 0; attempt < 2; ++attempt) {
        memset(headers, 0, sizeof(headers));
        snprintf(headers[0].name, sizeof(headers[0].name), "X-Inertia");
        snprintf(headers[0].value, sizeof(headers[0].value), "true");
        snprintf(headers[1].name, sizeof(headers[1].name), "X-Inertia-Version");
        snprintf(headers[1].value, sizeof(headers[1].value), "%s", sc_cached_version);
        snprintf(headers[2].name, sizeof(headers[2].name), "X-Requested-With");
        snprintf(headers[2].value, sizeof(headers[2].value), "XMLHttpRequest");
        snprintf(headers[3].name, sizeof(headers[3].name), "Accept");
        snprintf(headers[3].value, sizeof(headers[3].value), "application/json, text/plain, */*");
        snprintf(headers[4].name, sizeof(headers[4].name), "Referer");
        snprintf(headers[4].value, sizeof(headers[4].value), "%s", referer);
        snprintf(headers[5].name, sizeof(headers[5].name), "Cookie");
        snprintf(headers[5].value, sizeof(headers[5].value), "language=%s", language);
        snprintf(headers[6].name, sizeof(headers[6].name), "User-Agent");
        snprintf(headers[6].value, sizeof(headers[6].value), "%s",
            "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 Chrome/124.0.0.0 Safari/537.36");
        result = sf_http_get_with_headers(url, headers, 7, sc_response,
            sizeof(sc_response), response_size, &status);
        if (result == SF_PROVIDER_OK) return result;
        if (status != 409 || attempt != 0) return result;
        result = sc_get_page_version(domain, language);
        if (result != SF_PROVIDER_OK) return result;
    }
    return SF_PROVIDER_ERR_NETWORK;
}

SfProviderResult sf_sc_get_seasons(const char *domain, const char *language,
    const char *media_id, SfSeason *seasons, size_t capacity, size_t *written)
{
    char path[SC_URL_CAPACITY];
    int n;
    size_t bytes = 0;
    SfProviderResult result;
    if (!sc_valid_media_id(media_id) || (!seasons && capacity) || !written)
        return SF_PROVIDER_ERR_PARSE;
    *written = 0;
    n = snprintf(path, sizeof(path), "/titles/%s?lang=%s", media_id, language ? language : "");
    if (n < 0 || (size_t)n >= sizeof(path)) return SF_PROVIDER_ERR_CAPACITY;
    result = sc_inertia_get(domain, language, path, &bytes);
    if (result != SF_PROVIDER_OK) return result;
    return sf_sc_parse_seasons(sc_response, bytes, language, domain,
        seasons, capacity, written);
}

SfProviderResult sf_sc_get_episodes(const char *domain, const char *language,
    const char *media_id, unsigned int season_number, SfEpisode *episodes,
    size_t capacity, size_t *written)
{
    char path[SC_URL_CAPACITY];
    int n;
    size_t bytes = 0;
    SfProviderResult result;
    if (!sc_valid_media_id(media_id) || season_number > 999 ||
        (!episodes && capacity) || !written)
        return SF_PROVIDER_ERR_PARSE;
    *written = 0;
    n = snprintf(path, sizeof(path), "/titles/%s/season-%u?lang=%s",
        media_id, season_number, language ? language : "");
    if (n < 0 || (size_t)n >= sizeof(path)) return SF_PROVIDER_ERR_CAPACITY;
    result = sc_inertia_get(domain, language, path, &bytes);
    if (result != SF_PROVIDER_OK) return result;
    return sf_sc_parse_episodes(sc_response, bytes, language, domain,
        season_number, episodes, capacity, written);
}


static int sc_copy_js_value(const char *begin, const char *end,
    const char *key, char *out, size_t capacity)
{
    const char *p = begin;
    size_t key_len = strlen(key);
    if (!begin || !end || !key || !out || capacity < 2) return 0;
    out[0] = 0;
    while (p < end) {
        const char *found = NULL;
        const char *q = p;
        while (q + key_len <= end) {
            if (memcmp(q, key, key_len) == 0 &&
                (q == begin || !(isalnum((unsigned char)q[-1]) || q[-1] == '_')) &&
                (q + key_len == end || !(isalnum((unsigned char)q[key_len]) || q[key_len] == '_'))) {
                found = q;
                break;
            }
            ++q;
        }
        if (!found) return 0;
        q = found + key_len;
        if (q < end && (*q == '\'' || *q == '"')) ++q;
        while (q < end && (*q == ' ' || *q == '\t' || *q == '\r' || *q == '\n')) ++q;
        if (q < end && *q == ':') {
            ++q;
            while (q < end && (*q == ' ' || *q == '\t' || *q == '\r' || *q == '\n')) ++q;
            if (q < end && (*q == '\'' || *q == '"')) {
                char quote = *q++;
                const char *v = q;
                while (q < end && *q != quote) {
                    if (*q == '\\' && q + 1 < end) q += 2;
                    else ++q;
                }
                if (q >= end || (size_t)(q - v) >= capacity) return 0;
                memcpy(out, v, (size_t)(q - v));
                out[q - v] = 0;
                return out[0] != 0;
            }
            if (q < end && isdigit((unsigned char)*q)) {
                const char *v = q;
                while (q < end && isdigit((unsigned char)*q)) ++q;
                if ((size_t)(q - v) >= capacity) return 0;
                memcpy(out, v, (size_t)(q - v));
                out[q - v] = 0;
                return 1;
            }
        }
        p = found + key_len;
    }
    return 0;
}

static int sc_html_iframe_src(const char *html, size_t size, char *out, size_t capacity)
{
    size_t i;
    const char *tag = NULL, *end;
    if (!html || !out || capacity < 8) return 0;
    out[0] = 0;
    for (i = 0; i + 7 < size; ++i) {
        if (strncasecmp(html + i, "<iframe", 7) == 0) { tag = html + i; break; }
    }
    if (!tag) return 0;
    end = memchr(tag, '>', size - (size_t)(tag - html));
    if (!end) return 0;
    for (i = 0; tag + i + 3 < end; ++i) {
        const char *p = tag + i;
        if (strncasecmp(p, "src", 3) == 0 &&
            (p == tag || !(isalnum((unsigned char)p[-1]) || p[-1] == '-')) &&
            (p + 3 == end || isspace((unsigned char)p[3]) || p[3] == '=')) {
            const char *v = p + 3, *finish;
            char quote;
            while (v < end && isspace((unsigned char)*v)) ++v;
            if (v >= end || *v++ != '=') continue;
            while (v < end && isspace((unsigned char)*v)) ++v;
            if (v >= end || (*v != '"' && *v != '\'')) continue;
            quote = *v++;
            finish = v;
            while (finish < end && *finish != quote) ++finish;
            if (finish >= end || (size_t)(finish - v) >= capacity) return 0;
            memcpy(out, v, (size_t)(finish - v));
            out[finish - v] = 0;
            {
                char *amp;
                while ((amp = strstr(out, "&amp;")) != NULL)
                    memmove(amp + 1, amp + 5, strlen(amp + 5) + 1);
            }
            if (strncmp(out, "//", 2) == 0) {
                memmove(out + 8, out + 2, strlen(out + 2) + 1);
                memcpy(out, "https://", 8);
            }
            return sf_http_url_is_allowed(out);
        }
    }
    return 0;
}

static int sc_url_encode(const char *src, char *dst, size_t capacity)
{
    static const char hex[] = "0123456789ABCDEF";
    size_t used = 0;
    if (!src || !dst || capacity < 2) return 0;
    while (*src) {
        unsigned char ch = (unsigned char)*src++;
        if (isalnum(ch) || ch == '-' || ch == '_' || ch == '.' || ch == '~') {
            if (used + 1 >= capacity) return 0;
            dst[used++] = (char)ch;
        } else {
            if (used + 3 >= capacity) return 0;
            dst[used++] = '%'; dst[used++] = hex[ch >> 4]; dst[used++] = hex[ch & 15];
        }
    }
    dst[used] = 0;
    return 1;
}

static SfProviderResult sc_vixcloud_extract(const char *embed_url,
    const char *page_referer, const char *language, SfStream *stream)
{
    static const char user_agent[] =
        "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 Chrome/150.0.0.0 Safari/537.36";
    char host[128], page_url[SC_URL_CAPACITY], video_id[64], token[128], expires[64];
    char encoded_token[384], encoded_expires[192], final_url[SF_STREAM_URL_MAX];
    const char *host_start, *host_end, *video, *video_end, *master, *master_end;
    SfHttpStreamHeader headers[5];
    size_t bytes = 0;
    int status = 0, n;
    SfProviderResult result;
    if (!embed_url || !page_referer || !language || !stream ||
        !sf_http_url_is_allowed(embed_url) || !sf_http_url_is_allowed(page_referer))
        return SF_PROVIDER_ERR_PARSE;
    memset(stream, 0, sizeof(*stream));
    host_start = strstr(embed_url, "://") + 3;
    host_end = strpbrk(host_start, "/?#");
    if (!host_end) host_end = embed_url + strlen(embed_url);
    if (host_end <= host_start || (size_t)(host_end - host_start) >= sizeof(host))
        return SF_PROVIDER_ERR_PARSE;
    memcpy(host, host_start, (size_t)(host_end - host_start));
    host[host_end - host_start] = 0;
    if (!sc_valid_domain(host)) return SF_PROVIDER_ERR_PARSE;
    n = snprintf(page_url, sizeof(page_url), "%s", embed_url);
    if (n < 0 || (size_t)n >= sizeof(page_url)) return SF_PROVIDER_ERR_CAPACITY;
    memset(headers, 0, sizeof(headers));
    snprintf(headers[0].name, sizeof(headers[0].name), "User-Agent");
    snprintf(headers[0].value, sizeof(headers[0].value), "%s", user_agent);
    snprintf(headers[1].name, sizeof(headers[1].name), "Referer");
    snprintf(headers[1].value, sizeof(headers[1].value), "%s", page_referer);
    snprintf(headers[2].name, sizeof(headers[2].name), "Accept");
    snprintf(headers[2].value, sizeof(headers[2].value), "text/html,application/xhtml+xml");
    snprintf(headers[3].name, sizeof(headers[3].name), "Accept-Language");
    snprintf(headers[3].value, sizeof(headers[3].value), "%s",
        strcmp(language, "en") == 0 ? "en-US,en;q=0.9" : "it-IT,it;q=0.9");
    snprintf(headers[4].name, sizeof(headers[4].name), "Cookie");
    snprintf(headers[4].value, sizeof(headers[4].value), "language=%s", language);
    result = sf_http_get_with_headers(page_url, headers, 5, sc_response,
        sizeof(sc_response), &bytes, &status);
    if (result != SF_PROVIDER_OK) return result;
    video = strstr(sc_response, "window.video");
    if (!video) return SF_PROVIDER_ERR_PARSE;
    video = strchr(video, '{');
    if (!video) return SF_PROVIDER_ERR_PARSE;
    video_end = strstr(video, "};");
    if (!video_end) return SF_PROVIDER_ERR_PARSE;
    if (!sc_copy_js_value(video, video_end, "id", video_id, sizeof(video_id)))
        return SF_PROVIDER_ERR_PARSE;
    master = strstr(video_end, "window.masterPlaylist");
    if (!master) master = video_end;
    master_end = strstr(master, "};");
    if (!master_end) master_end = sc_response + bytes;
    if (!sc_copy_js_value(master, master_end, "token", token, sizeof(token)) ||
        !sc_copy_js_value(master, master_end, "expires", expires, sizeof(expires)))
        return SF_PROVIDER_ERR_PARSE;
    if (!sc_url_encode(token, encoded_token, sizeof(encoded_token)) ||
        !sc_url_encode(expires, encoded_expires, sizeof(encoded_expires)))
        return SF_PROVIDER_ERR_CAPACITY;
    n = snprintf(final_url, sizeof(final_url),
        "https://%s/playlist/%s?token=%s&expires=%s%s%s&language=%s",
        host, video_id, encoded_token, encoded_expires,
        strstr(sc_response, "b=1") ? "&b=1" : "",
        strstr(embed_url, "canPlayFHD") ? "&h=1" : "",
        language);
    if (n < 0 || (size_t)n >= sizeof(final_url) ||
        !sf_http_url_is_allowed(final_url)) return SF_PROVIDER_ERR_CAPACITY;
    snprintf(stream->url, sizeof(stream->url), "%s", final_url);
    snprintf(stream->mime_type, sizeof(stream->mime_type), "%s",
        "application/vnd.apple.mpegurl");
    stream->protocol = SF_STREAM_HLS;
    snprintf(stream->headers[0].name, sizeof(stream->headers[0].name), "Referer");
    snprintf(stream->headers[0].value, sizeof(stream->headers[0].value), "https://%s/", host);
    snprintf(stream->headers[1].name, sizeof(stream->headers[1].name), "User-Agent");
    snprintf(stream->headers[1].value, sizeof(stream->headers[1].value), "%s", user_agent);
    snprintf(stream->headers[2].name, sizeof(stream->headers[2].name), "Accept-Language");
    snprintf(stream->headers[2].value, sizeof(stream->headers[2].value), "%s",
        strcmp(language, "en") == 0 ? "en-US,en;q=0.9" : "it-IT,it;q=0.9");
    snprintf(stream->headers[3].name, sizeof(stream->headers[3].name), "Cookie");
    snprintf(stream->headers[3].value, sizeof(stream->headers[3].value), "language=%s", language);
    stream->header_count = 4;
    return SF_PROVIDER_OK;
}

SfProviderResult sf_sc_get_stream(const char *domain, const char *language,
    const char *media_id, const char *episode_id, SfStream *stream)
{
    char iframe_url[SC_URL_CAPACITY], iframe_src[SC_URL_CAPACITY];
    char title_id[SF_MEDIA_ID_MAX];
    const char *dash;
    SfHttpStreamHeader headers[6];
    size_t bytes = 0;
    int status = 0, n;
    SfProviderResult result;
    if (!sc_valid_domain(domain) || !sc_valid_language(language) ||
        !sc_valid_media_id(media_id) || !stream ||
        (episode_id && !sc_valid_media_id(episode_id)))
        return SF_PROVIDER_ERR_PARSE;
    memset(stream, 0, sizeof(*stream));
    dash = strchr(media_id, '-');
    if (dash == NULL || dash == media_id || (size_t)(dash - media_id) >= sizeof(title_id))
        return SF_PROVIDER_ERR_PARSE;
    memcpy(title_id, media_id, (size_t)(dash - media_id));
    title_id[dash - media_id] = 0;
    if (episode_id && *episode_id) {
        n = snprintf(iframe_url, sizeof(iframe_url),
            "https://%s/%s/iframe/%s?episode_id=%s&next_episode=1&language=%s",
            domain, language, title_id, episode_id, language);
    } else {
        n = snprintf(iframe_url, sizeof(iframe_url),
            "https://%s/%s/iframe/%s?language=%s", domain, language,
            title_id, language);
    }
    if (n < 0 || (size_t)n >= sizeof(iframe_url)) return SF_PROVIDER_ERR_CAPACITY;
    memset(headers, 0, sizeof(headers));
    snprintf(headers[0].name, sizeof(headers[0].name), "User-Agent");
    snprintf(headers[0].value, sizeof(headers[0].value),
        "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 Chrome/124.0.0.0 Safari/537.36");
    snprintf(headers[1].name, sizeof(headers[1].name), "Referer");
    snprintf(headers[1].value, sizeof(headers[1].value), "https://%s/%s/", domain, language);
    snprintf(headers[2].name, sizeof(headers[2].name), "Accept");
    snprintf(headers[2].value, sizeof(headers[2].value), "text/html,application/xhtml+xml");
    snprintf(headers[3].name, sizeof(headers[3].name), "Accept-Language");
    snprintf(headers[3].value, sizeof(headers[3].value), "%s",
        strcmp(language, "en") == 0 ? "en-US,en;q=0.9" : "it-IT,it;q=0.9");
    snprintf(headers[4].name, sizeof(headers[4].name), "Cookie");
    snprintf(headers[4].value, sizeof(headers[4].value), "language=%s", language);
    snprintf(headers[5].name, sizeof(headers[5].name), "X-Requested-With");
    snprintf(headers[5].value, sizeof(headers[5].value), "XMLHttpRequest");
    result = sf_http_get_with_headers(iframe_url, headers, 6, sc_response,
        sizeof(sc_response), &bytes, &status);
    if (result != SF_PROVIDER_OK) return result;
    if (!sc_html_iframe_src(sc_response, bytes, iframe_src, sizeof(iframe_src)))
        return SF_PROVIDER_ERR_PARSE;
    return sc_vixcloud_extract(iframe_src, iframe_url, language, stream);
}
