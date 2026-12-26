#include "compiler.h"
#include "modules.h"
#include "hostfile.h"
#include "abcio.h"

#ifdef ENABLE_MODULES

const char * const module_hook_name[MODULE_HOOK_COUNT] = {
    "init",
    "sim_start",
    "sim_after_setup",
    "sim_start",
    "server_start",
    "server_connect",
    "server_running",
    "server_disconnect",
    "server_stop",
    "shutdown"
};

#ifdef HAVE_DLFCN_H
/* Unix */

# include <dlfcn.h>

struct module {
    void *dlhandle;
    union {
	void *syms[MODULE_HOOK_COUNT];
	module_hook_func hook[MODULE_HOOK_COUNT];
    };
};

static struct module *modules;
static size_t nmodules;

static int load_modules(struct file_list *use_modules)
{
    char *filename;
    struct module *m;
    int errn = 0;

    m = realloc(modules,
		(nmodules + filelist_count(use_modules)) * sizeof *modules);
    if (!m) {
	fprintf(stderr, "%s: failed to allocate module memory\n", program_name);
	return -1;
    }
    modules = m;

    while ((filename = filelist_pop(use_modules, NULL))) {
	void *mod = dlopen(filename, RTLD_NOW|RTLD_LOCAL);
	if (!mod) {
	    fprintf(stderr, "%s: module %s: %s\n",
		    program_name, filename, strerror(errno));
	    free(filename);
	    errn++;
	    continue;
	}

	free(filename);
	m = modules + nmodules++;

	m->dlhandle = mod;
	for (size_t i = 0; i < MODULE_HOOK_COUNT; i++)
	    m->syms[i] = dlsym(mod, module_hook_name[i]);
    }

    return errn;
}

int modules_run_hook(enum module_hook hook, ...)
{
    int err = 0;
    va_list ap;

    for (size_t i = 0; i < nmodules; i++) {
	const struct module *m = &modules[i];
	module_hook_func func = m->hook[hook];
	if (func) {
	    va_start(ap, hook);
	    err += func(hook, ap);
	    va_end(ap);
	}
    }

    return err;
}

static void unload_modules(void)
{
    for (size_t i = 0; i < nmodules; i++)   {
	struct module *m = &modules[i];
	dlclose(m->dlhandle);
	memset(m, 0, sizeof *m);
    }
    free(modules);
    modules  = NULL;
    nmodules = 0;
}

#else

# error "Need a modules implementation here!"

#endif

#else
/* No ENABLE_MODULES */

static int load_modules(struct file_list *use_modules)
{
    (void)use_modules;
    fprintf(stderr, "%s: loadable modules not enabled in this build\n",
	    program_name);
    return 1;
}

int modules_run_hook(enum module_hook hook, ...)
{
    (void)hook;
    return 0;
}

static void unload_modules(void)
{
}

#endif

static void modules_shutdown(void)
{
    modules_run_hook(MODULE_SHUTDOWN);
    unload_modules();
}

int modules_load(struct file_list *use_modules)
{
    int err;

    if (!filelist_count(use_modules)) /* Nothing to do */
	return 0;

    atexit(modules_shutdown);
    err  = load_modules(use_modules);
    err += modules_run_hook(MODULE_INIT);
    return err;
}
