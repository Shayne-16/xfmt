#ifndef XFMT_PRIVATE_H
#define XFMT_PRIVATE_H

#include "xfmt.h"
#include "xstr.h"

#include <stdbool.h>
#include <stddef.h>
#include <limits.h>
#include <float.h>

#define TMP_BUFFER_SIZE 64
//@Notice: 浮点缓冲要装下 double 最大整数部分的展开(~309位)+小数点+最大精度15位
#define DBL_BUFFER_SIZE 384
//@Notice: 整数部分达到这个量级,就无法再用 unsigned long long 拆解
#define XFMT_ULL_MAX ((double)ULLONG_MAX)
#define XFMT_ERROR  ((size_t)-1)

void uint_to_str(unsigned int,int,const char*,char*,int*);
bool append_int(xstr*,int,int,char);
bool append_uint(xstr*,unsigned,int);
bool append_double(xstr*,double,int,int);
bool append_str(xstr*,const char*);
bool append_ptr(xstr*,void*,char);
bool append_any(xstr*,const FmtData*,char,int,int);

bool check_type(char,FmtType);
bool check_char(char);

#endif
