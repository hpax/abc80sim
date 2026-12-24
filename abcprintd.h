#ifndef ABCPRINTD_H
#define ABCPRINTD_H

#include "compiler.h"
#include "hostfile.h"

/* abcprint instance */
struct abcprint;

typedef ssize_t (*send_func)(void *, const void *, size_t);

extern struct abcprint *abcprint_init(const char *, unsigned int,
				      send_func, void *);
extern void abcprint_reset(struct abcprint *);
extern void abcprint_recv(struct abcprint *, const void *, size_t);
extern void abcprint_shutdown(struct abcprint *);
extern const char *fileop_path, *lpr_command;
extern FILE *console_file;

/* abcprintd daemon */
extern int abcprint_run_servers(struct file_list *ports, unsigned long baud);

#endif
