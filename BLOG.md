## 2026.9.1
    When xstr_append() trigger xstr_grow(),it will **change xstr(char*) pointer address**!
    This means if you use xstr_append() when it has triggered xstr_grow(),you may get SIGEGA single.
    Unless you know what you are doing,you need to use less often xstr_append().We recommend you append characters at once by using xstr_append(),or update xstr pointer when you find it has changed.
