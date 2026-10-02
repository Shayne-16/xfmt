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
    //@Notice: 防止 sizeof(xstrhdr)+e_cap+1 回绕
    if(e_cap > SIZE_MAX-sizeof(xstrhdr)-1) return NULL;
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
    //@Notice: 按两倍申请,这里要防止 used*2 以及 sizeof(xstrhdr)+new_cap+1 回绕
    size_t used = hd->len+need;
    if(used > (SIZE_MAX-sizeof(xstrhdr)-1)/2) return NULL;
    size_t new_cap = used*2;
    size_t tot = sizeof(xstrhdr)+new_cap+1;
    xstrhdr *tmp = xrealloc(hd,tot);
    if(tmp == NULL) return NULL;
    tmp->free = new_cap-tmp->len;
    return tmp->buf;
}

xstr xstr_shrink(xstr string)
{
    if(string == NULL) return NULL;
    xstrhdr *hd = get_hdr(string);
    if(hd->free == 0) return hd->buf;
    size_t tot = sizeof(xstrhdr)+hd->len+1;
    xstrhdr *tmp = xrealloc(hd,tot);
    if(tmp == NULL) return NULL;
    tmp->free = 0;
    return tmp->buf;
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
    if(string == NULL) return (size_t)-1;
    return get_hdr(string)->len;
}

size_t xstr_freespace(const xstr string)
{
    if(string == NULL) return (size_t)-1;
    return get_hdr(string)->free;
}

xstr xstr_append(xstr string,const char *src,size_t len)
{
    //@Notice: src为空指针时memcpy会直接段错误,必须在这里拦截
    if(src == NULL && len > 0) return NULL;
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
    //@Notice: 用减法代替加法比较,避免 pos+d_len 回绕(比如 d_len=SIZE_MAX)
    size_t left = hd->len-pos;
    if(d_len > left) d_len = left;
    memmove(string+pos,string+pos+d_len,hd->len-pos-d_len);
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
    if(tmp == NULL) return NULL;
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
    if(tmp == NULL) return NULL;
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
    //@Notice: 之前漏了长度相等的情况,导致两个完全相同的串返回-1
    if(a_len == b_len) return 0;
    return (a_len>b_len)?(1):(-1);
}

bool xstr_empty(const xstr a)
{
    return a == NULL || xstr_len(a) == 0;
}

int xstr_find(const xstr string,const char *pat)
{
    if(string == NULL || pat == NULL) return -1;
    size_t slen = get_hdr(string)->len,plen = strlen(pat);
    if(plen == 0) return 0;
    if(plen > slen) return -1;

    //@Notice: 失效函数表按plen申请.原来是按slen申请且只清零4字节,表中全是脏值;
    //         而j==plen-1的判断也差了一位,导致匹配位置整体前移一格
    size_t *nxt = xmalloc((plen+1)*sizeof(size_t));
    if(nxt == NULL) return -1;

    nxt[0]=0;
    for(size_t i=1,j=0;i<plen;++i)
    {
        while(j>0 && pat[i]!=pat[j]) j=nxt[j-1];
        if(pat[i] == pat[j]) j++;
        nxt[i]=j;
    }

    for(size_t i=0,j=0;i<slen;++i)
    {
        while(j>0 && string[i]!=pat[j]) j=nxt[j-1];
        if(string[i] == pat[j]) j++;
        if(j == plen)
        {
            //@Notice: 原来是在free之后才读nxt[j],属于释放后使用
            size_t pos = i-plen+1;
            xfree(nxt);
            return (int)pos;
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
