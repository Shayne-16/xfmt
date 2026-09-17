
#include "xfmt.h"
#include "xfmt_private.h"
#include "xstr.h"
#include <stdint.h>
#include <string.h>

//@Notice: 把 n 个 ch 分块追加到 buffer 中.
//         宽度width完全由格式串决定,是无界的量,不能再用固定长度的栈数组去承接,
//         否则 {d:1000} 这类格式串会直接写穿栈(xstr本身是可增长的,直接写它即可).
static bool append_repeat(xstr *buffer,char ch,size_t n)
{
    char tmp[TMP_BUFFER_SIZE];
    memset(tmp,ch,sizeof(tmp));
    while(n > 0)
    {
        size_t step = (n > sizeof(tmp))?(sizeof(tmp)):(n);
        if(((*buffer)=xstr_append(*buffer,tmp,step)) == NULL) return false;
        n -= step;
    }
    return true;
}

//@Notice: 浮点数三个出口共用的尾部:先按宽度补空格,再输出符号,最后输出正文
static bool append_float_tail(xstr *buffer,const char *body,int len,bool is_neg,int width)
{
    int tot_len = (int)is_neg+len;
    if(width > 0 && width > tot_len)
    {
        if(!append_repeat(buffer,' ',(size_t)(width-tot_len))) return false;
    }
    if(is_neg)
    {
        if(((*buffer)=xstr_append(*buffer,"-",1)) == NULL) return false;
    }
    return (((*buffer)=xstr_append(*buffer,body,(size_t)len)) != NULL);
}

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

    //@Notice: 符号先出,再补0,最后是数字,这样负数才能得到 -0042 而不是 00-42
    if(is_neg)
    {
        if(((*buffer)=xstr_append(*buffer,"-",1)) == NULL) return false;
    }
    if(width > 0 && width > tot_len)
    {
        if(!append_repeat(buffer,'0',(size_t)(width-tot_len))) return false;
    }
    return (((*buffer)=xstr_append(*buffer,buf,(size_t)len)) != NULL);
}

bool append_uint(xstr *buffer,unsigned int val,int width)
{
    char buf[TMP_BUFFER_SIZE];
    int len = 0;
    uint_to_str(val,10,"0123456789",buf,&len);

    if(width > 0 && width > len)
    {
        if(!append_repeat(buffer,'0',(size_t)(width-len))) return false;
    }
    return (((*buffer)=xstr_append(*buffer,buf,(size_t)len)) != NULL);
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

    char buf[DBL_BUFFER_SIZE];
    int ptr = 0;

    //@Notice: nan和inf无法用整数运算拆解,必须提前拦截,否则转换是未定义行为
    if(val != val || val > DBL_MAX)
    {
        const char *word = (val != val)?("nan"):("inf");
        while(*word) buf[ptr++] = *word++;
        return append_float_tail(buffer,buf,ptr,is_neg,width);
    }

    //@Notice: 整数部分超出unsigned long long时,double自身也已不足19位有效数字,
    //         故按1e18分块展开,有效位之外补0(与%f的精确低位可能不同)
    if(val >= XFMT_ULL_MAX)
    {
        double x = val;
        int shift = 0;
        while(x >= 1e18)
        {
            x /= 1e18;
            shift++;
        }

        unsigned long long head = (unsigned long long)x;
        unsigned long long frac = (unsigned long long)((x-(double)head)*1e18);

        char tmp[TMP_BUFFER_SIZE];
        int t = 0;
        if(head == 0) tmp[t++] = '0';
        else
        {
            while(head > 0)
            {
                tmp[t++] = (head%10)+'0';
                head/=10;
            }
        }
        while(t > 0) buf[ptr++] = tmp[--t];

        for(int i=17;i>=0;--i)
        {
            buf[ptr+i] = (char)((frac%10)+'0');
            frac/=10;
        }
        ptr += 18;
        for(int i=1;i<shift;++i)
        {
            memset(buf+ptr,'0',18);
            ptr += 18;
        }

        if(prec > 0) //val>=2^64时小数部分必为0
        {
            buf[ptr++] = '.';
            for(int i=0;i<prec;++i) buf[ptr++] = '0';
        }
        return append_float_tail(buffer,buf,ptr,is_neg,width);
    }

    unsigned long long p_pow = 1;
    for(int i=0;i<prec;++i) p_pow*=10; //prec<=15,绝不会溢出

    unsigned long long i_part = (unsigned long long)val;
    //@Notice: 缩放用long double:若用double,0.35*10 会直接被舍入成3.5,
    //         让本该舍去的位变成"恰好半值"而错误进位(printf用的是精确十进制展开)
    long double scaled = ((long double)val-(long double)i_part)*(long double)p_pow;
    unsigned long long f_part = (unsigned long long)scaled;
    long double rem = scaled-(long double)f_part;

    //@Notice: 与printf保持一致,采用"四舍六入五成双"(恰好为半值时取偶)
    unsigned long long last = (prec > 0)?(f_part):(i_part);
    if(rem > 0.5 || (rem == 0.5 && (last&1ULL))) f_part++;

    //@Notice: 小数进位会顶到整数部分,必须在这里传播,否则会打印出':'这类越界字符
    if(f_part >= p_pow)
    {
        f_part = 0;
        i_part++;
    }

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

    unsigned long long div = p_pow/10;
    for(int i=0;i<prec;++i)
    {
        int digit = (int)(f_part/div);
        buf[ptr++] = (char)(digit+'0');
        f_part%=div;
        div/=10;
    }

    return append_float_tail(buffer,buf,ptr,is_neg,width);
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
