# ARM64 SVC Hook Library

Минималистичная библиотека для хука системных вызовов (svc 0) на архитектуре ARM64. 

> ⚠️ **Текущий статус:** Перенаправление выполняется через инструкцию относительного перехода `b` (Branch). Это требует передачи адреса неиспользуемого участка памяти (`free_code_cave_in_segment`) в радиусе ±128 МБ от целевого сискала.

---

## 📋 Интерфейс API

### Структура контекста
```cpp
struct svc_info {
    long long x[0]; // Массив регистров (x0 = x[0], x8 = x[8])
};
```

### Основная функция
```cpp
extern "C" void svc_hook(
    void *svc_oppcode_address, 
    void *free_code_cave_in_segment,
    void (*svc_handler)(struct svc_info *),
    long long (*svc_ret_handler)(long long x0)
);
```

---

## 💻 Пример использования
```cpp
#include <iostream>
#include <sys/mman.h>
#include <string.h>
#include "../src/svc_hook.hpp"

char shellcode[]={
0x08, 0x08, 0x80, 0xd2, 0xe1, 0x03, 0x00, 0xaa, 0x20, 0x00, 0x80, 0xd2, 0x02, 0x03, 0x80, 0xd2, 0x01, 0x00, 0x00, 0xd4, 0xc0, 0x03, 0x5f, 0xd6};//тестовый шелкод write(1,аргумент1,24);

void svc_handler_test(struct svc_info *ss){
    ss->x[1] = (long long)"hello\n bobraaaa";//замена строки для вывода
    ss->x[2] = 5;//количество символов
}

long long svc_ret_handler_test(long long x0){
    return 7777;//меняем значение возврата
}

int main(){
    //создаём регион
    char *region = (char*)mmap(0, 1024, PROT_READ|PROT_WRITE|PROT_EXEC, MAP_PRIVATE|MAP_ANON,-1,0);
    
    memcpy(region, shellcode, sizeof(shellcode));
    
    __builtin___clear_cache(region,region+1024);
    
    int (*logg)(char *)= (decltype(logg))region;
    
    //без хука
    std::cout<<logg("AAAAAAAAAAAAAAAAAA\n")<<std::endl;//вывод AAAAAAAAAAAAAAAAAA\n24
    
    //теперь с хуком 
    svc_hook((void*)(region+16),(void*)(region+24),svc_handler_test,svc_ret_handler_test);
    
    std::cout<<logg("BBBBBBBBBBBBBBBBBB\n")<<std::endl;//вывод hello\n7777
    
    return 0;
}
```
