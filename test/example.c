#include "xfmt.h"
#include "xstr.h"

#include <stdio.h>
#include <stddef.h>
int main()
{
    int num = 10; 
    FmtData args[]={
        ANYTYPE(42),
        ANYTYPE(3.1415926),
        ANYTYPE((void*)&num)
    };

    xstr s = xstr_create();
    if(s == NULL) return -1;

    size_t buf_len = xformat(&s,"42 = {d}, PI = {f:3.2}, ptr(num) = {p}",args,3);

    if(buf_len == ((size_t)-1))
    {
        xstr_free(s);
        return 1;
    }
    printf("s = %s\n",s);

    xstr_clean(s);

    xformat(&s,"{0d} = {0x} = {0b}",args,1);
    printf("s = %s\n",s);

    xstr_free(s);
    return 0;
}
