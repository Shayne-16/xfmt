#ifndef XFMT_H
#define XFMT_H

#include <stddef.h>
#include "xstr.h"

#ifdef __cplusplus
extern "C"{
#endif

typedef enum{
    FMT_INT,
    FMT_UINT,
    FMT_DOUBLE,
    FMT_STR,
    FMT_PTR
}FmtType;

typedef struct{
    FmtType type;
    union{
        int   d_val;
        unsigned int u_val;
        double f_val;
        const char* s_val;
        void  *p_val;
    };
}FmtData;

static inline FmtData fmt_ptr(void *val)
{
    return (FmtData){.type = FMT_PTR,.p_val = val};
}

static inline FmtData fmt_int(int val)
{
    return (FmtData){.type = FMT_INT, .d_val = val};
}

static inline FmtData fmt_uint(unsigned int val)
{
    return (FmtData){.type = FMT_UINT,.u_val = val};
}

static inline FmtData fmt_double(double val)
{
    return (FmtData){.type = FMT_DOUBLE, .f_val = val};
}

static inline FmtData fmt_str(const char* val)
{
    return (FmtData){.type = FMT_STR, .s_val = val};
}

//@Notice: void* type should be put the latest,or it will attack const char* and char*
#define ANYTYPE(val) _Generic((val),      \
    int:            fmt_int,              \
    unsigned int:   fmt_uint,             \
    double:         fmt_double,           \
    float:          fmt_double,           \
    const char*:    fmt_str,              \
    char*:          fmt_str,              \
    void*:          fmt_ptr               \
)(val)

//      xformat(buf,fmt,args,cnt):
// @parma buf: A xstr type to receive result
// @parma fmt: Format string(Support {},{d},{f},{s},{u},{b},{o},{x},{X})
// @parma args: Promote FmtData type args for formating
// @parma cnt: FmtData args counts;
//
// @breif:
//      This module promote a function to format string by using a special approach like {},{d},{s},{d:5} and so on.
//      Actually,this module do not support sprintf like format(For more details,please read How-to-use or code examples)
// @return: 
//      if success,return your written charactors,or return (size_t)-1 for promoting error;
size_t xformat(xstr*,const char*,const FmtData*,size_t);

#ifdef __cplusplus
}
#endif

#endif
