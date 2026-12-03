#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <jansson.h>
#include "streamflix/streamingcommunity.h"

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
