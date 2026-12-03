#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "streamflix/streamingcommunity.h"
#include "streamflix/http.h"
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
SfProviderResult sf_sc_build_archive_url(
    const char *domain, const char *language, unsigned int page,
    const char *type, char *url, size_t url_capacity
){
 unsigned int offset;int n;
 if(!sc_valid_domain(domain)||!sc_valid_language(language)||!type||(!strcmp(type,"movie")==0 && !strcmp(type,"tv")==0) || !url || url_capacity==0)
     return SF_PROVIDER_ERR_PARSE;
 if(page==0)page=1;if(page>500)page=500;offset=(page-1)*60;
 n=snprintf(url,url_capacity,"https://%s/api/archive?lang=%s&offset=%u&type=%s",domain,language,offset,type);
 if(n<0||(size_t)n>=url_capacity)return SF_PROVIDER_ERR_CAPACITY;
 return SF_PROVIDER_OK;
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
