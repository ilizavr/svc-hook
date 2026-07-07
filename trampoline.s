.text
.global trampoline
trampoline:
    sub sp, sp, #80//выделяем на стеке место под структуру(9регистров*8байт) и адрес возврата 
    
    str x0, [sp,#0x00]//создаем структуру svc_info на стеке
    str x1, [sp,#0x08]
    str x2, [sp,#0x10]
    str x3, [sp,#0x18]
    str x4, [sp,#0x20]
    str x5, [sp,#0x28]
    str x6, [sp,#0x30]
    str x7, [sp,#0x38]
    str x8, [sp,#0x40]
    str x30, [sp,#0x48]//сохраняем адрес возврата на стек
    
    
    adr x8, svc_handler
	ldr x8, [x8]
	mov x0, SP//передаем 1ым аргументом svc_info *
	blr x8//вызываем svc_handler
    
    ldr x0, [sp,#0x00]//возврат регистров из структуры
    ldr x1, [sp,#0x08]
    ldr x2, [sp,#0x10]
    ldr x3, [sp,#0x18]
    ldr x4, [sp,#0x20]
    ldr x5, [sp,#0x28]
    ldr x6, [sp,#0x30]
    ldr x7, [sp,#0x38]
    ldr x8, [sp,#0x40]
    
    
    svc 0//выполняем сискал
    
    //терь делаем хендл возврата сискала
    //можем побить x8 регистр, т.к. его все равно вряд-ли будут использовать без перезаписи(нахуй проге 2 раза подряд использовать сискал нум)
    adr x8, svc_ret_handler
	ldr x8, [x8]
	blr x8
    
    
    ldr x30, [sp,#0x48]//восстанавливаем адрес возврата из стека
    
    add sp, sp, #80 //возврат стека в ориг положение
    
    adr x8, next_oppcode
	ldr x8, [x8]
	br x8//возвращаемся в код
    

padding: .word 0xdeadbeef //тут нечетное число опкод и посему пидор на плюсах адреса пишет на 4 байта позже чем надо
svc_handler: .dword 0xdeadbeefdeadbeef
svc_ret_handler: .dword 0xdeadbeefdeadbeef
next_oppcode: .dword 0xdeadbeefdeadbeef

//next_oppcode это адрес след опкоды после svc 0
//svc_handler(svc_info *)
//новый x0( будет восприниматься прогой как возврат сискала) = svc_ret_handler(x0 регистр(ориг возврат сискала))

//p.s. везде написал 0xdeadbeef т.к. похуй и спп часть это все заменит на то что нужно