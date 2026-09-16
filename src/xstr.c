#include "xstr.h"
#include "xmem.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>

#define xmin(a,b) ((a)>(b)?(b):(a))

static inline xstrhdr* get_hdr(char *str)
{
    return (xstrhdr*)(str-offsetof(xstrhdr,buf));
}

xstr xstr_reserve(xstr string,size_t e_cap)
{
    if(string == NULL) return NULL;
    xstrhdr *hd = get_hdr(string);
    size_t cap = hd->len+hd->free;
    if(cap>=e_cap) return string;
    size_t tot = sizeof(xstrhdr)+e_cap+1;
    xstrhdr *tmp = xrealloc(hd,tot);
    if(tmp == NULL) return NULL;
    tmp->free=e_cap - tmp->len;
    return tmp->buf;
}

xstr xstr_grow(xstr string,size_t need)
{
    if(string == NULL) return NULL;
    xstrhdr *hd = get_hdr(string);
    if(hd->free>=need) return string;
    if(SIZE_MAX-hd->len <need) return NULL;
    size_t new_cap = (hd->len+need)*2;
    size_t tot = sizeof(xstrhdr)+new_cap+1;
    xstrhdr *tmp = xrealloc(hd,tot);
    if(tmp == NULL) return NULL;
    tmp->free = new_cap-tmp->len;
    return tmp->buf;
}

void xstr_shrink(xstr string)
{
    if(string == NULL) return;
    xstrhdr *hd = get_hdr(string);
    if(hd->free == 0) return;
    size_t tot = sizeof(xstrhdr)+hd->len+1;
    xstrhdr *tmp = xrealloc(hd,tot);
    if(tmp == NULL) return;
    tmp->free = 0;
}

xstr xstr_create()
{
    size_t freespace = XSTR_FREE_LIMIT;
    size_t tot = sizeof(xstrhdr)+freespace+1;
    xstrhdr *hd = xmalloc(tot);
    if(hd == NULL) return NULL;
    hd->len = 0;
    hd->free = freespace;
    hd->buf[0] = '\0';
    return hd->buf;
}

xstr xstr_newlen(const char *str,size_t len)
{
    if(str == NULL) return xstr_create();
    size_t cap = (len>=XSTR_FREE_LIMIT)?(len):(XSTR_FREE_LIMIT);
    size_t tot_size = sizeof(xstrhdr)+cap+1;
    xstrhdr *hd = xmalloc(tot_size);
    if(hd == NULL) return NULL;
    hd->len = len;
    hd->free = cap-len;
    memcpy(hd->buf,str,len);
    hd->buf[len] = '\0';
    return hd->buf;
}

xstr xstr_new(const char *str)
{
    if(str == NULL) return xstr_create();
    return xstr_newlen(str,strlen(str));
}

xstr xstr_substr(const xstr string,size_t pos,size_t len)
{
    if(string == NULL) return xstr_create();
    xstrhdr *hd = get_hdr(string);
    if(pos>=hd->len) return xstr_create();
    if(len > hd->len-pos) len = hd->len-pos;
    return xstr_newlen(string+pos,len);
}

size_t xstr_len(const xstr string)
{
    if(string == NULL) return -1;
    return get_hdr(string)->len;
}

size_t xstr_freespace(const xstr string)
{
    if(string == NULL) return -1;
    return get_hdr(string)->free;
}

xstr xstr_append(xstr string,const char *src,size_t len)
{
    string = xstr_grow(string,len);
    if(string == NULL) return NULL;
    xstrhdr *hd = get_hdr(string);
    memcpy(hd->buf+hd->len,src,len);
    hd->len += len;
    hd->free -= len;
    hd->buf[hd->len]='\0';
    return hd->buf;
}

xstr xstr_insert(xstr string,size_t pos,const char *src)
{
    if(string == NULL || src == NULL) return NULL;
    size_t len = strlen(src);
    xstrhdr *hd = get_hdr(string);
    if(len == 0) return string;
    if(pos > hd->len) pos = hd->len;
    string = xstr_grow(string,len);
    if(string == NULL) return NULL;
    hd=get_hdr(string);
    memmove(string+pos+len,string+pos,hd->len-pos);
    memcpy(string+pos,src,len);
    hd->len+=len;
    hd->free-=len;
    hd->buf[hd->len] = '\0';
    return hd->buf;
}

xstr xstr_erase(xstr string,size_t pos,size_t d_len)
{
    if(string == NULL) return NULL;
    xstrhdr *hd = get_hdr(string);
    if(pos>=hd->len) return string;
    if(pos+d_len>hd->len) d_len = hd->len-pos;
    memmove(string+pos,string+pos+d_len,hd->len-(pos+d_len));
    hd->len-=d_len;
    hd->free+=d_len;
    hd->buf[hd->len]='\0';
    return hd->buf;
}

xstr xstr_cat(xstr string,const char *src)
{
    if(string == NULL) return NULL;
    if(src == NULL) return string;
    size_t len = strlen(src);
    if(len == 0) return string;
    string = xstr_grow(string,len);
    if(string == NULL) return NULL;
    xstrhdr *hd = get_hdr(string);
    memcpy(string+hd->len,src,len);
    hd->len += len;
    hd->free -=len;
    hd->buf[hd->len] = '\0';
    return hd->buf;
}

xstr xstr_cut(xstr string,size_t start,size_t end)
{
    if(string == NULL) return NULL;
    xstrhdr *hd = get_hdr(string);
    if(start >= hd->len || start >= end) return xstr_create();
    if(end > hd->len) end = hd->len;
    size_t cut_len = end-start;
    xstr _new = xstr_create();
    _new = xstr_grow(_new,cut_len);
    if(_new == NULL) return NULL;
    xstrhdr *n_hd = get_hdr(_new);
    memcpy(n_hd->buf,hd->buf+start,cut_len);
    n_hd->len = cut_len;
    n_hd->free -= cut_len;
    n_hd->buf[cut_len] = '\0';
    return n_hd->buf;
}
xstr xstr_copy(xstr src)
{
    if(src == NULL) return xstr_create();
    return xstr_newlen(src,get_hdr(src)->len);
}

xstr xstr_tolower(const xstr string)
{
    if(string == NULL) return xstr_create();
    xstrhdr *hd = get_hdr(string);
    xstr tmp = xstr_newlen(string,hd->len);
    xstrhdr *t_hd = get_hdr(tmp);
    for(size_t i=0;i<hd->len;++i)
        t_hd->buf[i]=tolower((unsigned char)t_hd->buf[i]);
    return t_hd->buf;
}

xstr xstr_toupper(const xstr string)
{
    if(string == NULL) return xstr_create();
    xstrhdr *hd = get_hdr(string);
    xstr tmp = xstr_newlen(string,hd->len);
    xstrhdr *t_hd = get_hdr(tmp);
    for(size_t i=0;i<hd->len;++i)
        t_hd->buf[i]=toupper((unsigned char)t_hd->buf[i]);
    return t_hd->buf;
}

int xstr_cmp(const xstr a,const xstr b)
{
    if(a == NULL && b== NULL) return 0;
    if(a == NULL) return -1;
    if(b == NULL) return 1;
    size_t a_len=xstr_len(a),b_len=xstr_len(b);
    int res = memcmp(a,b,xmin(a_len,b_len));
    if(res!=0) return res;
    return (a_len>b_len)?(1):(-1);
}

bool xstr_empty(const xstr a)
{
    return a == NULL || xstr_len(a) == 0;
}

int xstr_find(const xstr string,const char *pat)
{
    if(string == NULL || pat == NULL) return -1;
    int slen = get_hdr(string)->len,plen = strlen(pat);
    if(plen > slen) return -1;
    int *nxt = xmalloc((slen+1)*sizeof(int));
    memset(nxt,0,sizeof(int));
    int j=0;
    for(int i=1;i<plen;++i)
    {
        while(j&&pat[i]!=pat[j]) j=nxt[j];
        if(pat[i] == pat [j]) nxt[i+1]=j+1;
        else nxt[i+1]=0;
    }
    j=0;
    for(int i=0;i<slen;++i)
    {
        while(j&&string[i]!=pat[j]) j=nxt[j];
        if(string[i] == pat[j]) j++;
        if(j == plen-1)
        {
            xfree(nxt);j=nxt[j];
            return i-plen+1;
        }
    }
    xfree(nxt);
    return -1;
}

void xstr_free(xstr string)
{
    if(string == NULL) return;
    xstrhdr *hd = get_hdr(string);
    xfree(hd);
}

xstr xstr_clean(xstr string)
{
    if(string == NULL) return NULL;
    xstrhdr *hd = get_hdr(string);
    memset(hd->buf,0,hd->len);
    hd->len = 0;
    hd->buf[0]='\0';
    return hd->buf;
}
