struct svc_info{
    long long x[0];
};

extern "C" void svc_hook(void *svc_oppcode_address, void *free_code_cave_in_segment,void (*svc_handler)(struct svc_info *),long long (*svc_ret_handler)(long long x0));