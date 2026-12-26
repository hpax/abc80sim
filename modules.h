#ifndef MODULES_H
#define MODULES_H 1

#include "compiler.h"
#include <stdarg.h>


enum module_hook {
    MODULE_INIT,
    MODULE_SIM_START,
    MODULE_SIM_AFTER_SETUP,
    MODULE_SIM_STOP,
    MODULE_SERVER_START,
    MODULE_SERVER_CONNECT,
    MODULE_SERVER_RUNNING,
    MODULE_SERVER_DISCONNECT,
    MODULE_SERVER_STOP,
    MODULE_SHUTDOWN,
    MODULE_HOOK_COUNT
};

typedef int (*module_hook_func)(enum module_hook hook, va_list ap);

extern const char * const module_hook_name[MODULE_HOOK_COUNT];

int modules_run_hook(enum module_hook hook, ...);

struct file_list;
int modules_load(struct file_list *use_modules);

#endif
