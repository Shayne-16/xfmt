#ifndef XFMT_PRIVATE_H
#define XFMT_PRIVATE_H

#include "xfmt.h"
#include "xstr.h"

#include <stdbool.h>
#include <stddef.h>
#include <limits.h>

#define TMP_BUFFER_SIZE 64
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
