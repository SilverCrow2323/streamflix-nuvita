#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <jansson.h>
#include "streamflix/streamingcommunity.h"


static int sc_archive_domain_ok(const char *domain)
{
    const unsigned char *p = (const unsigned char *)domain;
    if (!p || !*p) return 0;
    for (; *p; ++p) if (!(isalnum(*p) || *p == '.' || *p == '-')) return 0;
    return 1;
}

SfProviderResult sf_sc_build_archive_url(const char *domain, const char *language,
    unsigned int page, const char *type, char *url, size_t url_capacity)
{
    unsigned int offset;
    int n;
    if (!sc_archive_domain_ok(domain) || !language ||
        (strcmp(language, "it") != 0 && strcmp(language, "en") != 0) ||
        !type || (strcmp(type, "movie") != 0 && strcmp(type, "tv") != 0) ||
        !url || url_capacity == 0) return SF_PROVIDER_ERR_PARSE;
    if (page == 0) page = 1;
    if (page > 500) page = 500;
    offset = (page - 1) * 60;
    n = snprintf(url, url_capacity, "https://%s/api/archive?lang=%s&offset=%u&type=%s",
        domain, language, offset, type);
    if (n < 0 || (size_t)n >= url_capacity) return SF_PROVIDER_ERR_CAPACITY;
    return SF_PROVIDER_OK;
}

static void sc_copy(char *d,size_t n,const char *s){if(!n)return;if(!s){d[0]=0;return;}snprintf(d,n,"%s",s);}
static unsigned short sc_year(const char *s){unsigned y=0;size_t i;if(!s||strlen(s)<4)return 0;for(i=0;i<4;i++){if(!isdigit((unsigned char)s[i]))return 0;y=y*10u+(unsigned)(s[i]-'0');}return y>=1888&&y<=2200?(unsigned short)y:0;}
static int sc_domain_ok(const char *s){const unsigned char *p=(const unsigned char*)s;if(!p||!*p)return 0;for(;*p;p++)if(!(isalnum(*p)||*p=='.'||*p=='-'))return 0;return 1;}
static SfProviderResult sc_parse(const char *data,size_t size,const char *key,const char *lang,const char *domain,SfMediaItem *items,size_t cap,size_t *written){
 json_error_t err;json_t *root,*arr;size_t i,count=0;
 if(!written)return SF_PROVIDER_ERR_PARSE;*written=0;
 if(!data||!size||(!items&&cap)||!sc_domain_ok(domain))return SF_PROVIDER_ERR_PARSE;
 root=json_loadb(data,size,JSON_REJECT_DUPLICATES,&err);
 if(!json_is_object(root)){if(root)json_decref(root);return SF_PROVIDER_ERR_PARSE;}
 arr=json_object_get(root,key);if(!json_is_array(arr)){json_decref(root);return SF_PROVIDER_ERR_PARSE;}
 for(i=0;i<json_array_size(arr);i++){
  json_t *e=json_array_get(arr,i),*v,*imgs,*img;const char *id=NULL,*slug="",*title,*type="",*date=NULL,*score=NULL,*poster=NULL;char idbuf[32],full[SF_MEDIA_ID_MAX];size_t j;SfMediaItem *o;
  if(!json_is_object(e))continue;
  v=json_object_get(e,"id");if(json_is_string(v))id=json_string_value(v);else if(json_is_integer(v)){snprintf(idbuf,sizeof(idbuf),"%lld",(long long)json_integer_value(v));id=idbuf;}else continue;
  v=json_object_get(e,"slug");if(json_is_string(v))slug=json_string_value(v);
  v=json_object_get(e,"name");title=json_is_string(v)?json_string_value(v):NULL;
  v=json_object_get(e,"type");if(json_is_string(v))type=json_string_value(v);
  if(!id||!*id||!title||!*title)continue;
  if(count>=cap){*written=count;json_decref(root);return SF_PROVIDER_ERR_CAPACITY;}
  if(snprintf(full,sizeof(full),"%s-%s",id,slug)<0)continue;
  o=&items[count];memset(o,0,sizeof(*o));sc_copy(o->id,sizeof(o->id),full);
  sc_copy(o->provider_id,sizeof(o->provider_id),lang&&strcmp(lang,"en")==0?"streaming-community-en":"streaming-community-it");
  sc_copy(o->title,sizeof(o->title),title);o->type=strcmp(type,"movie")==0?SF_MEDIA_MOVIE:SF_MEDIA_TV_SHOW;
  v=json_object_get(e,"last_air_date");if(json_is_string(v))date=json_string_value(v);o->year=sc_year(date);
  v=json_object_get(e,"score");if(json_is_string(v))score=json_string_value(v);
  if(score){char *end=NULL;double r=strtod(score,&end);if(end!=score&&r>=0&&r<=10)o->rating_tenths=(unsigned char)(r*10.0+0.5);}
  imgs=json_object_get(e,"images");if(json_is_array(imgs))for(j=0;j<json_array_size(imgs);j++){img=json_array_get(imgs,j);if(!json_is_object(img))continue;v=json_object_get(img,"type");if(!json_is_string(v)||strcmp(json_string_value(v),"poster"))continue;v=json_object_get(img,"filename");if(json_is_string(v)){poster=json_string_value(v);break;}}
  if(poster&&*poster&&!strstr(poster,"..")&&!strchr(poster,'\\'))snprintf(o->poster_url,sizeof(o->poster_url),"https://cdn.%s/images/%s",domain,poster);
  count++;
 }
 *written=count;json_decref(root);return SF_PROVIDER_OK;
}
SfProviderResult sf_sc_parse_search(const char*d,size_t n,const char*l,const char*h,SfMediaItem*o,size_t c,size_t*w){return sc_parse(d,n,"data",l,h,o,c,w);}
SfProviderResult sf_sc_parse_archive(const char*d,size_t n,const char*l,const char*h,SfMediaItem*o,size_t c,size_t*w){return sc_parse(d,n,"titles",l,h,o,c,w);}

static const char *sc_string(json_t *obj,const char *key){json_t*v=json_object_get(obj,key);return json_is_string(v)?json_string_value(v):NULL;}
static json_t *sc_images(json_t *obj){json_t*v=json_object_get(obj,"images");return json_is_array(v)?v:NULL;}
static const char *sc_image(json_t *obj,const char *kind){json_t*a=sc_images(obj);size_t i;if(!a)return NULL;for(i=0;i<json_array_size(a);i++){json_t*e=json_array_get(a,i);const char*t=sc_string(e,"type");if(t&&!strcmp(t,kind))return sc_string(e,"filename");}return NULL;}
static void sc_image_url(char *out,size_t cap,const char *domain,const char *file){if(!cap)return;out[0]=0;if(file&&*file&&!strstr(file,"..")&&!strchr(file,'\\'))snprintf(out,cap,"https://cdn.%s/images/%s",domain,file);}
static json_t *sc_title_root(const char*d,size_t n,json_error_t*err){json_t*r=json_loadb(d,n,JSON_REJECT_DUPLICATES,err);json_t*props;if(!json_is_object(r)){if(r)json_decref(r);return NULL;}props=json_object_get(r,"props");if(!json_is_object(props)){json_decref(r);return NULL;}return r;}
SfProviderResult sf_sc_parse_details(const char*d,size_t n,const char*l,const char*domain,SfMediaItem*out){
 json_error_t err;json_t*r=sc_title_root(d,n,&err),*props,*title,*v;const char*id,*slug,*name,*type,*date,*score;char full[SF_MEDIA_ID_MAX],idbuf[24];if(!r||!out||!sc_domain_ok(domain)){if(r)json_decref(r);return SF_PROVIDER_ERR_PARSE;}
 props=json_object_get(r,"props");title=json_object_get(props,"title");if(!json_is_object(title)){json_decref(r);return SF_PROVIDER_ERR_PARSE;}
 id=sc_string(title,"id");if(!id){v=json_object_get(title,"id");if(json_is_integer(v)){snprintf(idbuf,sizeof(idbuf),"%lld",(long long)json_integer_value(v));id=idbuf;}}slug=sc_string(title,"slug");name=sc_string(title,"name");type=sc_string(title,"type");date=sc_string(title,"last_air_date");score=sc_string(title,"score");
 if(!id||!slug||!name||snprintf(full,sizeof(full),"%s-%s",id,slug)<0){json_decref(r);return SF_PROVIDER_ERR_PARSE;}
 memset(out,0,sizeof(*out));sc_copy(out->id,sizeof(out->id),full);sc_copy(out->provider_id,sizeof(out->provider_id),l&&!strcmp(l,"en")?"streaming-community-en":"streaming-community-it");sc_copy(out->title,sizeof(out->title),name);sc_copy(out->overview,sizeof(out->overview),sc_string(title,"plot"));
 out->type=type&&!strcmp(type,"movie")?SF_MEDIA_MOVIE:SF_MEDIA_TV_SHOW;out->year=sc_year(date);
 v=json_object_get(title,"runtime");if(json_is_integer(v)&&json_integer_value(v)>0&&json_integer_value(v)<=65535)out->duration_minutes=(unsigned short)json_integer_value(v);
 if(score){char*end=NULL;double rating=strtod(score,&end);if(end!=score&&rating>=0&&rating<=10)out->rating_tenths=(unsigned char)(rating*10.0+0.5);}
 sc_image_url(out->poster_url,sizeof(out->poster_url),domain,sc_image(title,"poster"));sc_image_url(out->backdrop_url,sizeof(out->backdrop_url),domain,sc_image(title,"background"));
 json_decref(r);return SF_PROVIDER_OK;
}
SfProviderResult sf_sc_parse_seasons(const char*d,size_t n,const char*l,const char*domain,SfSeason*out,size_t cap,size_t*written){
 json_error_t err;json_t*r=sc_title_root(d,n,&err),*props,*title,*arr;size_t i,count=0;if(!written)return SF_PROVIDER_ERR_PARSE;*written=0;
 if(!r||!out||!sc_domain_ok(domain)){if(r)json_decref(r);return SF_PROVIDER_ERR_PARSE;}props=json_object_get(r,"props");title=json_object_get(props,"title");arr=json_object_get(title,"seasons");
 if(!json_is_array(arr)){json_decref(r);return SF_PROVIDER_ERR_PARSE;}
 for(i=0;i<json_array_size(arr);i++){json_t*e=json_array_get(arr,i),*v;const char*num=sc_string(e,"number"),*name=sc_string(e,"name");char*end=NULL;long sn;if(!num)continue;sn=strtol(num,&end,10);if(end==num||sn<0||sn>65535)continue;if(count>=cap){*written=count;json_decref(r);return SF_PROVIDER_ERR_CAPACITY;}memset(&out[count],0,sizeof(out[count]));out[count].season_number=(int)sn;sc_copy(out[count].name,sizeof(out[count].name),name?name:"");v=json_object_get(e,"episode_count");if(json_is_integer(v)&&json_integer_value(v)>0&&json_integer_value(v)<=65535)out[count].episode_count=(unsigned short)json_integer_value(v);count++;}
 *written=count;json_decref(r);return SF_PROVIDER_OK;
}
SfProviderResult sf_sc_parse_episodes(const char*d,size_t n,const char*l,const char*domain,unsigned int season,SfEpisode*out,size_t cap,size_t*written){
 json_error_t err;json_t*r=json_loadb(d,n,JSON_REJECT_DUPLICATES,&err),*props,*loaded,*arr;size_t i,count=0;if(!written)return SF_PROVIDER_ERR_PARSE;*written=0;
 if(!json_is_object(r)||!out||!sc_domain_ok(domain)){if(r)json_decref(r);return SF_PROVIDER_ERR_PARSE;}props=json_object_get(r,"props");loaded=json_is_object(props)?json_object_get(props,"loadedSeason"):NULL;arr=json_is_object(loaded)?json_object_get(loaded,"episodes"):NULL;
 if(!json_is_array(arr)){json_decref(r);return SF_PROVIDER_ERR_PARSE;}
 for(i=0;i<json_array_size(arr);i++){json_t*e=json_array_get(arr,i);const char*id=sc_string(e,"id"),*num=sc_string(e,"number"),*name=sc_string(e,"name"),*plot=sc_string(e,"plot");char*end=NULL;long ep;if(!id||!num)continue;ep=strtol(num,&end,10);if(end==num||ep<0||ep>65535)continue;if(count>=cap){*written=count;json_decref(r);return SF_PROVIDER_ERR_CAPACITY;}memset(&out[count],0,sizeof(out[count]));sc_copy(out[count].id,sizeof(out[count].id),id);out[count].season_number=(unsigned short)season;out[count].episode_number=(unsigned short)ep;sc_copy(out[count].name,sizeof(out[count].name),name?name:"");sc_copy(out[count].overview,sizeof(out[count].overview),plot);count++;}
 *written=count;json_decref(r);return SF_PROVIDER_OK;
}
