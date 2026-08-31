#ifndef TOOL_H
#define TOOL_H

#define error_die(str) die(__FILE__,__LINE__,str)
#define CTRL_KEY(key)  ((k)&(0x1f))
#define xmax(a,b) ((a)>(b)?(a):(b))
#define xmin(a,b) ((a)>(b)?(b):(a))

#include <stddef.h>

void die(const char*,int,const char*);
void toStr(char*,size_t,size_t,int);
#endif
