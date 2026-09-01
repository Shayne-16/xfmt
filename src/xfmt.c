#include "xfmt_private.h"
#include "xfmt.h"
#include "xstr.h"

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
                else if(check_char(ch))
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
                else if(check_char(ch)) type=ch,state = STATE_TYPE;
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
