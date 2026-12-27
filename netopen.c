/*
 * netopen.c
 *
 * Open a TCP network connection to the specified hostname and port.
 * Deal with the annoying fact that socket calls on Windows return an
 * OS handle and not a file descriptor...
 */

#include "compiler.h"
#include "network.h"

#ifdef _WIN32

static WSADATA wd;

static void end_winsock(void)
{
    if (wd.wVersion) {
	WSACleanup();
	memset(&wd, 0, sizeof wd);
    }
}

void socket_init(void)
{
    if (wd.wVersion)
	return;			/* Already initialized */

    if (!WSAStartup(MAKEWORD(2,2), &wd))
	atexit(end_winsock);
}

/*
 * Careful here: this is not an idempotent operation, as it creates a
 * few filehandle. Thus, socket_to_fd(fd_to_socket(sockfd)) is roughly
 * equivalent to dup(sockfd).
 */
int socket_to_fd(SOCKET sock)
{
    int fd;

    if (sock == INVALID_SOCKET)
	return -1;

    fd = _open_osfhandle((intptr_t)sock, O_RDWR|O_BINARY);
    if (fd < 0)
	closesocket(sock);
    return fd;
}

static int socket_nonblock(SOCKET sock)
{
    unsigned long on = 1;
    return ioctlsocket(sock, FIONBIO, &on);
}

/*
 * The Windows equivalent to O_CLOEXEC is !HANDLE_FLAG_INHERIT (see
 * SetHandleInformation()) and the bInheritHandle variable of the
 * security attributes of a handle. The default is to *not* inherit,
 * so equivalent to O_CLOEXEC = 1.
 */
static int socket_cloexec(SOCKET sock)
{
    (void)sock;
    return 0;
}

#ifdef AF_INET6
# define HAVE_GETADDRINFO 1
#endif

#else

static int socket_nonblock(SOCKET sock)
{
#if !defined(SOCK_NONBLOCK) && defined(F_SETFD) && defined(O_NONBLOCK)
    int o_nonblock = O_NONBLOCK;
    return fcntl(sock, F_SETFL, &o_nonblock);
#else
    (void)sock;
    return 0;
#endif
}

static int socket_cloexec(SOCKET sock)
{
#if !defined(SOCK_CLOEXEC) && defined(F_SETFD) && defined(FD_CLOEXEC)
    int fd_cloexec = FD_CLOEXEC;
    return fcntl(sock, F_SETFD, fd_cloexec);
#else
    (void)sock;
    return 0;
#endif
}

#endif /* WIN32 */

static int setsockint(SOCKET sock, int level, int optname, int val)
{
    return setsockopt(sock, level, optname, (const void *)&val, sizeof val);
}

/*
 * Returns a malloc'd buffer in *name, free to free both name and serv.
 * Note that getaddrinfo wants NULL, not empty strings!
 */
static int split_service(const char *spec, char **name, char **serv)
{
    char *np, *sp;

    np = strdup(spec);
    if (!np)
	return -1;
    *name = np;
    *serv = "";

    sp = strrchr(np, '\0');
    while (*sp != ':') {
	if (sp == np || *sp == ']') {
	    /* No port */
	    return 0;
	}
	sp--;
    }
    *sp++ = '\0';
    *serv = sp;
    return 0;
}

static SOCKET
make_socket(const addrinfo_t *ai, struct sockset *passive, bool strict)
{
    SOCKET sock;
    struct pollfd *ps;
    int socktype = ai->ai_socktype;

    if (passive) {
#ifdef SOCK_NONBLOCK
	socktype |= SOCK_NONBLOCK;
#endif
    }
#ifdef SOCK_CLOEXEC
    socktype |= SOCK_CLOEXEC;
#endif

    sock = socket(ai->ai_family, socktype, ai->ai_protocol);
    if (sock == INVALID_SOCKET)
	return INVALID_SOCKET;

    socket_cloexec(sock);
    setsockint(sock, SOL_SOCKET, SO_KEEPALIVE, 1);
    if (ai->ai_protocol == IPPROTO_TCP)
	setsockint(sock, IPPROTO_TCP, TCP_NODELAY, 1);

    (void)strict;
#if defined(SOL_IPV6) && defined(IPV6_V6ONLY)
    if (strict && ai->ai_family == AF_INET6) {
	setsockint(sock, SOL_IPV6, IPV6_V6ONLY, 1);
    }
#endif

    if (ai->ai_addr->sa_family == AF_UNSPEC)
	ai->ai_addr->sa_family = ai->ai_family;

    if (!passive) {
	if (!connect(sock, ai->ai_addr, ai->ai_addrlen))
	    return sock;
    } else {
	socket_nonblock(sock);
	setsockint(sock, SOL_SOCKET, SO_REUSEADDR, 1);
#ifdef SO_REUSEPORT
	setsockint(sock, SOL_SOCKET, SO_REUSEPORT, 1);
#endif

	if (!bind(sock, ai->ai_addr, ai->ai_addrlen)) {
	    ps = realloc(passive->psock, sizeof(*ps)*(passive->nsock + 1));
	    if (ps && !listen(sock, 0)) {
		passive->psock = ps;
		ps += passive->nsock++;
		ps->fd = sock;	/* A SOCKET, not an fd... */
		ps->events = POLLIN; /* accept() is considered input */
		return sock;
	    }
	}
    }

    closesocket(sock);
    return INVALID_SOCKET;
}

#ifndef AI_ADDRCONFIG
# define AI_ADDRCONFIG 0
#endif
#ifndef AI_V4MAPPED
# define AI_V4MAPPED 0
#endif
#ifndef AI_PASSIVE
# define AI_PASSIVE 0
#endif

#ifdef HAVE_GETADDRINFO

int open_socket(int af, const char *spec, const char *defsvc,
		unsigned int defport, struct sockset *passive)
{
    SOCKET sock = INVALID_SOCKET;
    struct addrinfo *ai, *ap;
    struct addrinfo hints;
    int err;
    char *name, *serv;
    char port_buf[sizeof defport * 3];
    int passive_found = 0;

    if (split_service(spec, &name, &serv))
	return -1;

    while (1) {
	const char *n = *name ? name : NULL;
	const char *s = *serv ? serv : (defsvc && *defsvc) ? defsvc : NULL;

	memset(&hints, 0, sizeof hints);
	hints.ai_family   = af;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags    = AI_ADDRCONFIG;
	if (passive)
	    hints.ai_flags |= AI_PASSIVE;
	else if (af == AF_INET6)
	    hints.ai_flags |= AI_V4MAPPED;

	ai = NULL;
	err = getaddrinfo(n, s, &hints, &ai);
	if (err && serv != port_buf) {
	    /* May have to fall back to the default port number */
	    snprintf(port_buf, sizeof port_buf, "%u", defport);
	    serv = port_buf;
	    continue;
	}
	break;
    }

    free(name);

    if (passive) {
	for (ap = ai; ap; ap = ap->ai_next) {
	    const sockaddr_any_t *aps = (const sockaddr_any_t *)ap->ai_addr;

	    if (af == AF_UNSPEC && ap->ai_family == AF_INET &&
		aps->sin.sin_addr.s_addr == INADDR_ANY) {
		struct sockaddr_in6 in6addr = {
		    .sin6_addr = IN6ADDR_ANY_INIT,
		    .sin6_port = aps->sin.sin_port
		};

		struct addrinfo aix = *ap;
		aix.ai_family  = AF_INET6;
		aix.ai_addr    = (struct sockaddr *)&in6addr;
		aix.ai_addrlen = sizeof in6addr;

		sock = make_socket(&aix, passive, false);
	    } else {
		sock = make_socket(ap, passive, af == AF_INET6);
	    }
	    if (sock != INVALID_SOCKET)
		passive_found++;
	}
    } else {
	for (ap = ai; ap; ap = ap->ai_next) {
	  sock = make_socket(ap, NULL, false);
	    if (sock != INVALID_SOCKET)
		break;
	}
    }

    if (ai)
	freeaddrinfo(ai);

    return passive ? passive_found : socket_to_fd(sock);
}

#else

/* Legacy IPv4-only API */

int open_socket(int af, const char *spec, unsigned int defport, bool passive)
{
    struct hostent *he;
    SOCKET sock;
    struct in_addr **haddr;
    struct in_addr iaddr;
    struct in_addr *ihaddr[2];
    struct sockaddr_in si;
    addrinfo_t ai;
    unsigned int port;
    sock_open_func what = passive ? bind : connect;
    char *name, *serv;
    int passive_found = 0;

    if (af == AF_UNSPEC)
	af = AF_INET;
    else if (af != AF_INET)
	return -1;		/* Only AF_INET supported */

    if (split_service(spec, &name, &serv))
	return -1;

    ai.ai_family   = af;
    ai.ai_socktype = SOCK_STREAM;
    ai.ai_protocol = IPPROTO_TCP;
    ai.ai_addrlen  = sizeof iaddr;

    ihaddr[0] = &iaddr;
    ihaddr[1] = NULL;
    haddr = &ihaddr[0];

    if (!*name) {
	iaddr.s_addr = passive ? htonl(INADDR_ANY) : htonl(INADDR_LOOPBACK);
    } else if (inet_aton(name, &iaddr)) {
	/* Got it... */
    } else {
	he = gethostbyname(name);
	if (!he || he->h_addrtype != ai.ai_family)
	    return -1;
	haddr = (struct in_addr **)he->h_addr_list;
	ai.ai_addrlen = he->h_length;
    }

    port = htons(defport);
    if (serv && *serv) {
	struct servent *se = getservbyname(serv, "tcp");
	if (se) {
	    port = se->s_port;
	} else {
	    char *ep;
	    unsigned long uls = htons(strtoul(serv, &ep, 10));
	    if (uls <= 0xffff && !*ep) {
		port = htons(uls);
	    }
	    /* otherwise use the default port number */
	}
    }

    free(name);

    while (*haddr) {
	ai.ai_addr = *haddr++;
	sock = make_socket(ap, passive);
	if (sock != INVALID_SOCKET) {
	    if (!passive)
		break;		/* Connection established */

	    passive_found++;
	}
    }

    return passive ? passive_found : socket_to_fd(sock);
}

#endif

#ifndef POLLRDHUP
# define POLLRDHUP 0
#endif

static int sock_accept(SOCKET sock, char **peername)
{
    SOCKET as;
    char *portname = NULL;

#if defined(HAVE_ACCEPT4) && defined(SOCK_CLOEXEC)
    as = accept4(sock, NULL, NULL, SOCK_CLOEXEC);
    if (as == INVALID_SOCKET)
	return -1;
#else
    as = accept(sock, NULL, NULL);
    if (as == INVALID_SOCKET)
	return -1;
    socket_cloexec(as);
#endif

    if (peername) {
	const uint16_t *portp;
	const void *addrp;
	sockaddr_any_t sa;
	socklen_t slen = sizeof(sa);
	socklen_t buflen;

	if (getpeername(as, &sa.sa, &slen)) {
	    /* This should not happen */
	    closesocket(as);
	    return -1;
	}

	switch (sa.sa.sa_family) {
	case AF_INET:
	    buflen = INET_ADDRSTRLEN + 6;
	    addrp = &sa.sin.sin_addr;
	    portp = &sa.sin.sin_port;
	    goto ipvx;
	case AF_INET6:
	    buflen = INET6_ADDRSTRLEN + 6;
	    addrp = &sa.sin6.sin6_addr;
	    portp = &sa.sin6.sin6_port;
	    goto ipvx;

	ipvx:
	{
	    char *p;

	    portname = malloc(buflen);
	    if (!portname)
		goto fail;

	    if (!inet_ntop(sa.sa.sa_family, addrp, portname, buflen))
		goto fail;

	    p = strchr(portname, '\0');
	    snprintf(p, 7, ":%u", ntohs(*portp));
	    break;
	}
#if defined(AF_UNIX) && defined(HAVE_STRUCT_SOCKADDR_UN)
	case AF_UNIX:
	{
	    sockaddr_any_t me;
	    socklen_t me_len = sizeof(me);
	    const char *path = "";
	    if (!getsockname(as, &me.sa, &me_len) &&
		me_len > offsetof(struct sockaddr_un, sun_path) &&
		me.sun.sun_path[0])
		path = me.sun.sun_path;

#ifdef SO_PEERCRED
	    {
		struct ucred ucred;
		socklen_t uclen = sizeof ucred;
		memset(&ucred, 0, sizeof ucred);
		if (!getsockopt(as, SOL_SOCKET, SO_PEERCRED, &ucred, &uclen) &&
		    uclen >= sizeof ucred) {
		    asprintf(&portname, "unix:%s:<pid %d>", path, ucred.pid);
		}
	    }
#endif
	    if (!portname)
		asprintf(&portname, "unix:%s", path);
	    break;
	}
#endif
	default:
	    asprintf(&portname, "socket:<af %u>", sa.sa.sa_family);
	    break;
	}

	if (!portname)
	    goto fail;

	*peername = portname;
    }
    return socket_to_fd(as);

fail:
    closesocket(as);
    if (portname)
	free(portname);
    return -1;
}

/*
 * Listen for a connection to a set of listening sockets.
 * Returns a file descriptor, even on Windows, or a negative error value.
 */
#ifdef _WIN32
#define poll WSAPoll
#define poll_retry() (0)
#else
# define poll_retry() (errno == EAGAIN || errno == EINTR)
#endif

int sockset_accept(struct sockset *set, char **peername)
{
    while (set->nsock) {
	int pv = poll(set->psock, set->nsock, -1);
	if (pv < 0) {
	    if (poll_retry())
		continue;
	    return -sock_errno();
	}

	if (pv == 0)
	    return -socke(EWOULDBLOCK);

	for (unsigned int i = 0; i < set->nsock; i++) {
	    struct pollfd *ps = &set->psock[i];
	    if (ps->revents & POLLIN) {
		int fd = sock_accept(ps->fd, peername);
		if (fd >= 0)
		    return fd;
	    } else if (ps->revents & POLLNVAL) {
		ps->fd = INVALID_SOCKET;
	    } else if (ps->revents & POLLERR) {
		closesocket(ps->fd);
		ps->fd = INVALID_SOCKET;
	    }
	}
    }

    return -socke(EINVAL);	/* Empty list of sockets */
}
