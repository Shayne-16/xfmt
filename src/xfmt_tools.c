#include "xfmt_private.h"

bool check_type(char type,FmtType arg_type)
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

bool check_char(char ch)
{
    return ch == 'd' || ch == 'u' || ch == 'f' ||
    ch == 's' || ch == 'b' || ch == 'o' ||
    ch == 'x' || ch == 'X';
}

