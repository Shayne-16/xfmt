#include "xfmt_private.h"

bool check_type(char type,FmtType arg_type)
{
    switch(type)
    {
        case 'd':
            return arg_type == FMT_INT;
        case 'b':
        case 'o':
        case 'x':
        case 'X':
            return arg_type == FMT_INT || arg_type == FMT_UINT;
        case 'u':
            return arg_type == FMT_UINT;
        case 'f':
            return arg_type == FMT_DOUBLE;
        case 's':
            return arg_type == FMT_STR;
        case 'p':
        case 'P':
            return arg_type == FMT_PTR;
        default:
            return false;
    }
}

bool check_char(char ch)
{
    return
    ch == 'd' || ch == 'u' || ch == 'f' ||
    ch == 's' || ch == 'b' || ch == 'o' ||
    ch == 'x' || ch == 'X' ||
    ch == 'p' || ch == 'P';
}

