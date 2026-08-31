#include "xfmt.h"
#include "xstr.h"

#include <string.h>
#include <stdbool.h>
#include <limits.h>

#define TMP_BUFFER_SIZE 64
#define XFMT_ERROR ((size_t)-1)
static void uint_to_str(unsigned int num,int base,const char *digits,char *buf,int *buf_len)
{
    if(num == 0)
    {
        buf[(*buf_len)++] = '0';
        return;
    }
    char tmp[32];
    int t = 0;
    while(num > 0)
    {
        tmp[t++] = digits[num%base];
        num/=base;
    }
    while(t > 0) buf[(*buf_len)++] = tmp[--t];
}

static bool append_int(xstr buffer,int val,int width,char type)
{
    unsigned int num;
    int base = 10;
    const char *digits = "0123456789abcdef";
    bool is_neg = false;

    if(type == 'd')
    {
        if(val < 0)
        {
            is_neg = true;
            num = (unsigned int)(-(long long)val);
        }
        else num = (unsigned int)val;
    }
    else num = (unsigned int)val;

    switch (type) 
    {
        case 'b':
            base = 2;
            break;
        case 'o':
            base = 8;
            break;
        case 'x':
            base = 16;
            break;
        case 'X':
            base = 16;
            digits = "0123456789ABCDEF";
            break;
        default:
            base = 10;
            break;
    }

    char buf[TMP_BUFFER_SIZE];
    int len = 0;
    uint_to_str(num,base,digits,buf,&len);

    int tot_len = is_neg+len;

    char res[TMP_BUFFER_SIZE];
    int ptr = 0;

    if(width > 0 && width > tot_len)
    {
        int pad = width-tot_len;
        if(is_neg) res[ptr++] = '-';
        for(int i=0;i<pad;++i) res[ptr++] = '0';
        for(int i=0;i<len;++i) res[ptr++] = buf[i];
    }
    else {
        if(is_neg) res[ptr++] = '-';
        for(int i=0;i<len;++i) res[ptr++] = buf[i];
    }
    return (xstr_append(buffer,res,ptr) != NULL);
}

static bool append_uint(xstr buffer,unsigned int val,int width)
{
    char buf[TMP_BUFFER_SIZE];
    int len = 0;
    uint_to_str(val,10,"0123456789",buf,&len);

    char res[TMP_BUFFER_SIZE];
    int ptr = 0;
    if(width > 0 && width > len)
    {
        int pad = width-len;
        for(int i=0;i<pad;++i) res[ptr++] = '0';
    }
    for(int i=0;i<len;++i) res[ptr++] = buf[i];

    return (xstr_append(buffer,res,ptr) != NULL);
}

static bool append_double(xstr buffer,double val,int width,int prec)
{
    if(prec < 0) prec = 6;
    bool is_neg = false;
    if(val < 0)
    {
        is_neg = true;
        val=-val;
    }

    if(prec > 15) prec=15; //Avoid p_pow leak
    unsigned long long p_pow = 1;
    for(int i=0;i<prec;++i)
    {
        if(p_pow > ULLONG_MAX/10)
        {
            p_pow = ULONG_MAX;
            break;
        }
        p_pow*=10;
    }

    unsigned int i_part = (unsigned int)val;
    unsigned int f_part = (unsigned int)((val-i_part)*p_pow+0.5);

    char buf[TMP_BUFFER_SIZE<<1];
    int ptr = 0;

    char tmp[TMP_BUFFER_SIZE];
    int t = 0;
    if(i_part == 0) tmp[t++] = '0';
    else
    {
        while(i_part > 0)
        {
            tmp[t++] = (i_part%10)+'0';
            i_part/=10;
        }
    }
    while(t > 0) buf[ptr++] = tmp[--t];

    if(prec > 0) buf[ptr++] = '.';
    
    unsigned int div = (unsigned int)(p_pow/10);
    for(int i=0;i<prec;++i)
    {
        int digit = (div>0)?(f_part/div):0;
        buf[ptr++] = digit+'0';
        if(div > 0)
        {
            f_part%=div;
            div/=10;
        }
    }

    int tot_len = is_neg+ptr;
    
    char res[TMP_BUFFER_SIZE<<2];
    int pos = 0;

    if(width > 0 && width > tot_len)
    {
        int pad = width-tot_len;
        for(int i=0;i<pad;++i) res[pos++]=' ';
    }
    if(is_neg) res[pos++] = '-';
    for(int i=0;i<ptr;++i) res[pos++] = buf[i];

    return (xstr_append(buffer,res,pos) != NULL);
}

static bool append_str(xstr buffer,const char *str)
{
    return (xstr_cat(buffer,str) != NULL);
}

static bool check_type(char type,FmtType arg_type)
{
    switch(type)
    {
        case 'd':
        case 'b':
        case 'o':
        case 'x':
        case 'X':
            return arg_type == FMT_INT;
        case 'u':
            return arg_type == FMT_UINT;
        case 'f':
            return arg_type == FMT_DOUBLE;
        case 's':
            return arg_type == FMT_STR;
        default:
            return false;
    }
}

static bool append_any(xstr buffer,const FmtData *arg,char type,int width,int prec)
{
    if(!check_type(type,arg->type))
        return (xstr_append(buffer,"?",1) != NULL);

    switch(arg->type)
    {
        case FMT_INT:
            return append_int(buffer,arg->d_val,width,type);
        case FMT_UINT:
            if(type == 'u')
                return append_uint(buffer,arg->u_val,width);
            else
                return append_int(buffer,(int)arg->u_val,width,type);
        case FMT_DOUBLE:
            return append_double(buffer,arg->f_val,width,prec);
        case FMT_STR:
            return append_str(buffer,arg->s_val);
        default:
            return (xstr_append(buffer,"?",1) != NULL);
    }
}

static bool check(char ch)
{
    return ch == 'd' || ch == 'u' || ch == 'f' ||
        ch == 's' || ch == 'b' || ch == 'o' ||
        ch == 'x' || ch == 'X';
}

size_t xformat(xstr buffer,const char *fmt,const FmtData *args,size_t cnt)
{
    if(buffer == NULL || fmt == NULL) return (size_t)-1;
    if(args == NULL && cnt > 0) return (size_t)-1;

    size_t old_len = xstr_len(buffer);
    //@Notice: xstr_len return -1 when str == NULL,and -1 equel SIZE_MAX under size_t type!
    if(old_len == (size_t)-1) return (size_t)-1;

    enum {STATE_NORMAL,STATE_ANALYSE,STATE_INDEX,STATE_TYPE,STATE_SPEC}
    state = STATE_NORMAL;

    int width = 0,prec = -1,is_prec = 0;
    size_t seq = 0,arg_idx = (size_t)-1;
    char type = 0;
    const char *p = fmt;

    while(*p)
    {
        char ch = *p;

        switch(state)
        {
            case STATE_NORMAL:
                if(ch == '{')
                {
                    state = STATE_ANALYSE;
                    arg_idx = ((size_t)-1);
                    type = 0;
                    width = 0;
                    prec = -1;
                    is_prec = 0;
                }
                else if(ch == '}')
                {
                    if(*(p+1) == '}')
                    {
                        if(xstr_append(buffer,"}",1) == NULL) return XFMT_ERROR;
                        p++;
                    }
                    else 
                    {
                        if(xstr_append(buffer,"}",1) == NULL) return XFMT_ERROR;
                    }
                }
                else if(xstr_append(buffer,&ch,1) == NULL) return XFMT_ERROR;
                break;
            case STATE_ANALYSE:
                if(ch >= '0' && ch <= '9')
                {
                    arg_idx = ch - '0';
                    state = STATE_INDEX;
                }
                else if(check(ch))
                {
                    type = ch;
                    state = STATE_TYPE;
                }
                else if(ch == '{')
                {
                    if(xstr_append(buffer,"{",1) == NULL) return XFMT_ERROR;
                    state = STATE_NORMAL;
                }
                else if(ch == '}')
                {
                    if(seq < cnt)
                    {
                        const FmtData *arg = &args[seq];
                        switch(arg->type)
                        {
                            case FMT_INT:
                                if(!append_int(buffer,arg->d_val,0,'d')) return XFMT_ERROR;
                                break;
                            case FMT_UINT:
                                if(!append_uint(buffer,arg->u_val,0)) return XFMT_ERROR;
                                break;
                            case FMT_DOUBLE:
                                if(!append_double(buffer,arg->f_val,0,-1)) return XFMT_ERROR;
                                break;
                            case FMT_STR:
                                if(!append_str(buffer,arg->s_val)) return XFMT_ERROR;
                                break;
                            default:
                                if(xstr_append(buffer,"?",1) == NULL) return XFMT_ERROR;
                                break;
                        }
                        seq++;
                    }
                    else if(xstr_append(buffer,"?",1) == NULL) return XFMT_ERROR;
                    state = STATE_NORMAL;
                }
                else
                {
                    if(xstr_append(buffer,"{",1) == NULL) return XFMT_ERROR;
                    if(xstr_append(buffer,&ch,1) == NULL) return XFMT_ERROR;
                    state = STATE_NORMAL;
                }
                break;
            case STATE_INDEX:
                if(ch >= '0' && ch <= '9')
                    arg_idx = arg_idx*10+(ch-'0');
                else if(check(ch)) type=ch,state = STATE_TYPE;
                else if(ch == '}')
                {
                    if(arg_idx != ((size_t)-1) && arg_idx < cnt)
                    {
                        const FmtData *arg = &args[arg_idx];
                        switch(arg->type)
                        {
                            case FMT_INT:
                                if(!append_int(buffer,arg->d_val,0,'d')) return XFMT_ERROR;
                                break;
                            case FMT_UINT:
                                if(!append_uint(buffer,arg->u_val,0)) return XFMT_ERROR;
                                break;
                            case FMT_DOUBLE:
                                if(!append_double(buffer,arg->f_val,0,-1)) return XFMT_ERROR;
                                break;
                            case FMT_STR:
                                if(!append_str(buffer,arg->s_val)) return XFMT_ERROR;
                                break;
                            default:
                                if(xstr_append(buffer,"?",1) == NULL) return XFMT_ERROR;
                        }
                    }
                    else if(xstr_append(buffer,"?",1) == NULL) return XFMT_ERROR;
                    state = STATE_NORMAL;
                }
                else if(ch == ':')
                {
                    if(xstr_append(buffer,"{?",2) == NULL) return XFMT_ERROR;
                    state = STATE_NORMAL;
                }
                else 
                {
                    if(xstr_append(buffer,"{?",2) == NULL) return XFMT_ERROR;
                    state = STATE_NORMAL;
                }
                break;
            case STATE_TYPE:
                if(ch == ':')
                {
                    state = STATE_SPEC;
                    width = 0,prec = -1,is_prec = 0;
                }
                else if(ch == '}')
                {
                    int idx = (arg_idx != ((size_t)-1))?(arg_idx):((int)seq);
                    if(arg_idx == ((size_t)-1)) seq++;
                    if(idx>=0 && idx<cnt)
                    {
                        if(!append_any(buffer,&args[idx],type,width,prec)) return XFMT_ERROR;
                    }
                    else
                    {
                        if(xstr_append(buffer,"?",1) == NULL) return XFMT_ERROR;
                    }
                    state = STATE_NORMAL;
                }
                else 
                {
                    if(xstr_append(buffer,"{",1) == NULL) return XFMT_ERROR;
                    if(xstr_append(buffer,&type,1) == NULL) return XFMT_ERROR;
                    if(xstr_append(buffer,&ch,1) == NULL) return XFMT_ERROR;
                    state = STATE_NORMAL;
                }
                break;
            case STATE_SPEC:
                if(ch >= '0' && ch <= '9')
                {
                    if(is_prec)
                    {
                        if(prec == -1) prec = 0;
                        prec = prec*10+(ch-'0');
                    }
                    else width = width*10+(ch-'0');
                }
                else if(ch == '.')
                {
                    is_prec = 1;
                    prec = 0;
                }
                else if(ch == '}')
                {
                    int idx = (arg_idx != ((size_t)-1))?(arg_idx):((int)seq);
                    if(arg_idx == ((size_t)-1)) seq++;
                    //@Notice: 注意else的配对对象,尽量用{}明确作用域!
                    if(idx>=0 && idx < cnt)
                    {
                        if(!append_any(buffer,&args[idx],type,width,prec)) return XFMT_ERROR;
                    }
                    else 
                    {
                         if(xstr_append(buffer,"?",1) == NULL) return XFMT_ERROR;
                    }
                    state = STATE_NORMAL;
                }
                else 
                {
                    if(xstr_append(buffer,"{",1) == NULL) return XFMT_ERROR;
                    if(xstr_append(buffer,&type,1) == NULL) return XFMT_ERROR;
                    if(xstr_append(buffer,":",1) == NULL) return XFMT_ERROR;
                    state = STATE_NORMAL;
                }
                break;
        }
        p++;
    }

    if(state == STATE_ANALYSE || state == STATE_INDEX)
    {
        if(xstr_append(buffer,"{",1) == NULL) return XFMT_ERROR;
    }
    else if(state == STATE_TYPE)
    {
        if(xstr_append(buffer,"{",1) == NULL) return XFMT_ERROR;
        if(xstr_append(buffer,&type,1) == NULL) return XFMT_ERROR;
    }
    else if(state == STATE_SPEC)
    {
        if(xstr_append(buffer,"{",1) == NULL) return XFMT_ERROR;
        if(xstr_append(buffer,&type,1) == NULL) return XFMT_ERROR;
        if(xstr_append(buffer,":",1) == NULL) return XFMT_ERROR;
    }
    
    size_t new_len = xstr_len(buffer);
    if(new_len == (size_t)-1) return (size_t)-1;
    return new_len-old_len;
}
