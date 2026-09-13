#ifndef __XEDIT_UTILS_XSTR__
#define __XEDIT_UTILS_XSTR__

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#define XSTR_FREE_LIMIT 16
typedef char* xstr;
typedef struct xstr_header
{
    size_t len;
    size_t free;
    char buf[];
}xstrhdr;

#ifdef __cplusplus
extern "C"{
#endif
xstr xstr_create(void);
xstr xstr_new(const char*);
xstr xstr_newlen(const char*,size_t);
xstr xstr_substr(const xstr,size_t,size_t);

size_t xstr_len(const xstr);
size_t xstr_freespace(const xstr);

//@Warning: This function may change buffer address by using realloc!
//          When you use it,please update your xstr value,or it may visit free memory!
xstr xstr_append(xstr,const char*,size_t);
xstr xstr_insert(xstr,size_t,const char*);
xstr xstr_erase(xstr,size_t,size_t);
xstr xstr_cat(xstr,const char*);
xstr xstr_copy(xstr);
xstr xstr_cut(xstr,size_t,size_t);

xstr xstr_tolower(const xstr);
xstr xstr_toupper(const xstr);

int xstr_cmp(const xstr,const xstr);
bool xstr_empty(const xstr);
int xstr_find(const xstr,const char*);

xstr xstr_reserve(xstr,size_t);
xstr xstr_grow(xstr,size_t);
void xstr_shrink(xstr);

xstr xstr_clean(xstr);
void xstr_free(xstr);
#ifdef __cplusplus
}
#endif

#endif
