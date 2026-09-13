# XFMT - 类型安全的字符串格式库
    
    (注:英文版在[这里](README.md) )

    xfmt是一个用c11标准编写的,零依赖的且轻量级的简易字符串格式库.
    该库通过提供一个类似"{}"格式的占位符,实现对字符床的格式化输出.目前支持对c类型的int,unsigned int,double/float,char*/const char*和基本指针的格式化输出.(支持对整数的二进制,八进制,十六进制式输出)

## 特点
    1.自动推导{}对应的参数类型({d},{u},{f},{s},{b},{o},{x},{X},{p})
    2.支持对整数和浮点数进行宽度和精度的格式化(比如{d:5}->00042,{f:.3}->3.14)
    3.对错误的类型匹配输出"?"
    4.通过指定索引index,实现对同一参数的不同格式输出
    5.使用 {{ , }} 实现输出特定字符"{","}"
## 目录结构
    xfmt/
    ├── include/ # Public headers
    ├── src/ # Implementation
    ├── test/ # Unit tests(include example.c file)
    ├── xmake.lua # Build script
    └── README.md

## 模块说明
    xmem -> 轻量级malloc包装
    xstr -> 一个类sds风格的动态字符串库
    xfmt -> 格式化引擎库的核心,采用FSM编写
## 如何构建
    直接在终端中运行以下指令(确保系统上安装了xmake!)
    ```
    xmake
    xmake run test_xfmt
    xmake run xfmt-example
    xmake install
    ```
    这些指令会构建xfmt库并运行测试用例和示例代码,最后将xfmt安装到你的系统中.
    如果构建没有问题,你应该能直接看到测试用例和example.c的运行结果
## 怎么使用
    ###快速开始
    ```c
    #include "xfmt.h"
    #include "xstr.h"

    #include <stdio.h>
    #include <stddef.h>
    int main()
    {
        int num = 10; 
        FmtData args[]={
            ANYTYPE(42),    //This macro will auto generate FmtData type object
            ANYTYPE(3.1415926),
            ANYTYPE((void*)&num)
        };

        xstr s = xstr_create();
        if(s == NULL) return -1;

        size_t buf_len = xformat(s,"42 = {d}, PI = {f:3.2}, ptr(num) = {p}",args,3);

        if(buf_len == ((size_t)-1))
        {
            xstr_free(s);
            return 1;
        }
        printf("s = %s\n",s);

        xstr_clean(s);

        xformat(s,"{0d} = {0x} = {0b}",args,1);
        printf("s = %s\n",s);

        xstr_free(s);
        return 0;
    }
    ```
    ps:在test/example.c中提供了xfmt的最小使用样例
    
    xfmt库提供了一个核心函数 xformat(buf,fmt,args,cnt),你需要向xformat提供一个xstr类型的缓冲区对象buf(注意如果你需要使用char*类型,请使用xstr_new()手动创建一个xstr对象!),一个规定的格式模型字符串fmt,一个FmtData*型的数据对象,以及对应的对象个数.当xformat()正常执行后,会返回格式化后的字符串长度并将格式化后的字符串输出到buf中,否则会返回(size_t-1)表示出现错误.
    ###格式化模式
    xfmt采用类python形式的格式化方案,在格式字符串中,使用 {} 作为占位符,xformat会自动匹配合适的参数并填写;同时,如果你需要指定占位符的类型,可以在{}中填入对应的数据标识字符以便指定输出数据的格式方式(注意!这可能会触发xfmt的类型检查机制.请确保你提供的参数能够被相应的格式模式解析!)
    目前支持的格式字符有:

>{d} -> 有符号整型输出
>{u} -> 无符号整型输出
>{f} -> 浮点型输出
>{b},{o},{x},{X} -> 分别将整数以二进制,八进制,十六进制(区分大小写)格式输出
>{s} -> 字符串输出
>{p} -> 输出参数对应的地址

    同时,对于d,u和f,xfmt支持对其进行宽度和精度的控制化输出.
    比如对于整数42,如果你想向右x位对齐,可以使用{d:x}指定(目前只用0补充,未来会考虑添加自定义字符填充),而对于浮点数3.1415926,则可用{f:.2}限定输出为3.14.

    如果你需要对一些特定的参数进行多次不同方式格式化,xfmt提供索引机制指定格式化的参数对象,其语法为{idx type}.
    比如,对于一个整型参数42,我们想分别输出它的二进制,八进制和十六进制,我们可以使用 "num = {0b} = {0o} = {0x}"的形式进行多样化输出(索引默认从0开始)

## 许可证
    xfmt库使用[MIT License](LICENSE),这意味着你可以自由复制,修改,合并发布甚至商用xfmt中的代码,你仅需确保版权声明完整保留无需额外向版权所有者申请授权.
    关于许可证的细节,请跳转至 LICENSE 文件获取详细的细节

## 后记
    这是我第一次发布开源项目.还请谅解我的不足,也谢谢你的理解!QwQ
    
    This is my first time uploading an open-source project.
    Sorry for any inconvenience, and thanks for your understanding!QwQ






















