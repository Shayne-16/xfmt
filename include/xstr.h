#ifndef XSTR_H
#define XSTR_H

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
//@Notice: 除NULL外,所有返回xstr的函数都可能失败并返回NULL,调用方需要判断
xstr xstr_create(void);
xstr xstr_new(const char*);
xstr xstr_newlen(const char*,size_t);
//@Notice: substr/copy/cut/tolower/toupper 会返回一块"新"内存,
//         不会修改原串;调用方必须自己xstr_free()新串,否则原指针会泄漏
xstr xstr_substr(const xstr,size_t,size_t);

//@Notice: 串为NULL时这两个函数返回(size_t)-1,而不是0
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
