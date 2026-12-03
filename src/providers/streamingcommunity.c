#include <ctype.h>
#include <stdio.h>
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
 size_t bytes=0;int status=0;SfProviderResult r=sf_http_get(url,NULL,sc_response,sizeof(sc_response),&bytes,&status);if(r!=SF_PROVIDER_OK)return r;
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
    SfHttpStreamHeader headers[6];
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
        result = sf_http_get_with_headers(url, headers, 6, sc_response,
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
    SfHttpStreamHeader headers[6];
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
        result = sf_http_get_with_headers(url, headers, 6, sc_response,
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
