#include "xmem.h"
#include <stdlib.h>

void* xmalloc(size_t len)
{
    return malloc(len);
}

void* xcalloc(size_t len,size_t off)
{
    return calloc(len,off);
}

void* xrealloc(void *ret,size_t nlen)
{
    return realloc(ret,nlen);
}

void xfree(void* ret)
{
    free(ret);
}
