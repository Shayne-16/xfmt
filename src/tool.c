#include "tool.h"

#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

void die(const char *filename,int line,const char *str)
{
    write(STDOUT_FILENO,"\x1b[2J\x1b[H",7);
    char buf[128];
    if(snprintf(buf,sizeof(buf),"On %s at line %d:\r\n=>  %s\r\n",filename,line,str)<sizeof(buf)) perror(buf);
    else perror("Out of buffer!");
    write(STDOUT_FILENO,"\r\n",2);
    exit(1);
}

void toStr(char *buf,size_t cap,size_t num,int pad)
{
    if(buf == NULL || cap <2) return;
    char *tmp = buf+cap-1;
    *tmp = '\0';
    size_t len=0;
    do{
        tmp--;
        *tmp = (num%10)+'0';
        len++;
        num/=10;
        if(len >= cap-1) break;
    }while(num);
    if(pad>0 && (int)len < pad)
    {
        size_t cnt=pad-len;
        memmove(buf+cnt,tmp,len+1);
        memset(buf,' ',cnt);
    }
    else memmove(buf,tmp,len+1);
}
