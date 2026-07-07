#include "svc_hook.hpp"
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>


int gen_b_oppcode(int offset){
    return 0x14000000 | ((offset>>2) & 0x03FFFFFF);
}//генерация B опкоды по смещению

#define align_to_page(addr) (void *)((uint64_t)(addr)&(~((uint64_t)sysconf(_SC_PAGESIZE) - 1)))
//получаем адрес страницы для mprotectа

//делаем регион доступным для rwx
void enable_rwx(void* addr) {
    size_t length = sysconf(_SC_PAGESIZE)*2;

    mprotect(align_to_page(addr), length, PROT_READ | PROT_WRITE | PROT_EXEC);
}

char shell_tr[]={
    0xff, 0x43, 0x01, 0xd1, 0xe0, 0x03, 0x00, 0xf9, 0xe1, 0x07, 0x00, 0xf9, 0xe2, 0x0b, 0x00, 0xf9, 0xe3, 0x0f, 0x00, 0xf9, 0xe4, 0x13, 0x00, 0xf9, 0xe5, 0x17, 0x00, 0xf9, 0xe6, 0x1b, 0x00, 0xf9, 0xe7, 0x1f, 0x00, 0xf9, 0xe8, 0x23, 0x00, 0xf9, 0xfe, 0x27, 0x00, 0xf9, 0xe8, 0x02, 0x00, 0x10, 0x08, 0x01, 0x40, 0xf9, 0xe0, 0x03, 0x00, 0x91, 0x00, 0x01, 0x3f, 0xd6, 0xe0, 0x03, 0x40, 0xf9, 0xe1, 0x07, 0x40, 0xf9, 0xe2, 0x0b, 0x40, 0xf9, 0xe3, 0x0f, 0x40, 0xf9, 0xe4, 0x13, 0x40, 0xf9, 0xe5, 0x17, 0x40, 0xf9, 0xe6, 0x1b, 0x40, 0xf9, 0xe7, 0x1f, 0x40, 0xf9, 0xe8, 0x23, 0x40, 0xf9, 0x01, 0x00, 0x00, 0xd4, 0x68, 0x01, 0x00, 0x10, 0x08, 0x01, 0x40, 0xf9, 0x00, 0x01, 0x3f, 0xd6, 0xfe, 0x27, 0x40, 0xf9, 0xff, 0x43, 0x01, 0x91, 0x08, 0x01, 0x00, 0x10, 0x08, 0x01, 0x40, 0xf9, 0x00, 0x01, 0x1f, 0xd6, 0xef, 0xbe, 0xad, 0xde
};//из файла trampoline.s


struct __attribute__((packed)) trampoline
{
    char shell[sizeof(shell_tr)];//асемблерный код
    
    void (*svc_handler)(struct svc_info *);
    long long (*svc_ret_handler)(long long x0);
    uint64_t next_oppcode;//параметры, обрабатываемые асемблерным кодом
    
    trampoline(void *svc_oppcode_address,void (*svc_handler)(struct svc_info *),long long (*svc_ret_handler)(long long x0)):svc_handler(svc_handler),svc_ret_handler(svc_ret_handler){ //конструктор(чуть-чуть говнокод)
        next_oppcode = (long long)svc_oppcode_address+4;
        memcpy(shell, shell_tr, sizeof(shell_tr));
    }
};//структура трамплина


extern "C" void svc_hook(void *svc_oppcode_address, void *free_code_cave_in_segment,void (*svc_handler)(struct svc_info *),long long (*svc_ret_handler)(long long x0))
{
    enable_rwx(free_code_cave_in_segment);//разрешаем доступ
    memcpy(free_code_cave_in_segment, new trampoline(svc_oppcode_address,svc_handler,svc_ret_handler), sizeof(trampoline));//создаем и копируем трамплин в кодкейв
    __builtin___clear_cache((char*)free_code_cave_in_segment,(char*)free_code_cave_in_segment+sizeof(trampoline));//очищаем кеш опкод в регионе
    
    uint64_t offset = (uint64_t)free_code_cave_in_segment-(uint64_t)svc_oppcode_address;//вычисляем смещение от код кейва до целевой опкоды svc
    enable_rwx(svc_oppcode_address);//разрешаем доступ
    *(int *)svc_oppcode_address=gen_b_oppcode(offset);//меняем svc 0 на b к нашему трамплину
    __builtin___clear_cache((char*)svc_oppcode_address,(char*)svc_oppcode_address+8);//очищаем кеш опкод в регионе
}