
#include "xfmt.h"
#include "xfmt_private.h"
#include "xstr.h"
#include <stdint.h>

void uint_to_str(unsigned int num,int base,const char *digits,char *buf,int *buf_len)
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

bool append_int(xstr *buffer,int val,int width,char type)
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
    return (((*buffer)=xstr_append(*buffer,res,ptr)) != NULL);
}

bool append_uint(xstr *buffer,unsigned int val,int width)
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

    return (((*buffer)=xstr_append(*buffer,res,ptr)) != NULL);
}

bool append_double(xstr *buffer,double val,int width,int prec)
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

    return (((*buffer)=xstr_append(*buffer,res,pos)) != NULL);
}

bool append_str(xstr *buffer,const char *str)
{
    return (((*buffer)=xstr_cat(*buffer,str)) != NULL);
}

bool append_ptr(xstr *buffer,void *ptr,char type)
{
    unsigned long long address = (unsigned long long)(uintptr_t)ptr;
    const char *digits = (type == 'P')?("0123456789ABCDEF"):("0123456789abcdef");

    char buf[TMP_BUFFER_SIZE];
    int len = 0;
    if(type == 'p')
    {
        //@Warngin: xstr_append() should notice a problem!When it trigger xstr_grow(),xstr pointer will be changed!
        //if(xstr_append(buffer,"0x",2) == NULL) return false;
        buf[len++] = '0';
        buf[len++] = 'x';
    }
    if(address == 0) buf[len++] = '0';
    else
    {
        char tmp[TMP_BUFFER_SIZE];
        int t = 0;
        while(address>0)
        {
            tmp[t++] = digits[address & 0xF];
            address>>=4;
        }
        while(t>0) buf[len++] = tmp[--t];
    }

    return (((*buffer)=xstr_append(*buffer,buf,len)) != NULL);
}

bool append_any(xstr *buffer,const FmtData *arg,char type,int width,int prec)
{
    if(type == 0)
    {
        switch(arg->type)
        {
            case FMT_INT:
                return append_int(buffer,arg->d_val,width,'d');
            case FMT_UINT:
                return append_uint(buffer,arg->u_val,width);
            case FMT_DOUBLE:
                return append_double(buffer,arg->f_val,width,prec);
            case FMT_STR:
                return append_str(buffer,arg->s_val);
            case FMT_PTR:
                return append_ptr(buffer,arg->p_val,'p');
            default:
                return ((*buffer) = xstr_append(*buffer,"?",1)) != NULL;
        }
    }
    if(!check_type(type,arg->type))
        return (((*buffer)=xstr_append(*buffer,"?",1)) != NULL);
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
        case FMT_PTR:
            return append_ptr(buffer,arg->p_val,type);
        default:
            return (((*buffer)=xstr_append(*buffer,"?",1)) != NULL);
    }
}
