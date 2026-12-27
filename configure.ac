dnl Process this file with autoconf 2.71 or later to produce
dnl a configure script.
AC_PREREQ([2.71])

AC_CONFIG_MACRO_DIR(autoconf)
AC_CONFIG_MACRO_DIRS(autoconf)

AC_INIT
AC_CONFIG_SRCDIR([abc80.c])
AC_CONFIG_HEADERS(config/config.h)

AC_CONFIG_AUX_DIR(autoconf/helpers)
AC_CONFIG_LIBOBJ_DIR([clib])

AC_PREFIX_PROGRAM(abc80)

dnl What to build
TARGETS='abc80$(X)'
AC_SUBST(TARGETS)

dnl Get canonical build and host (runtime) names
dnl Note that "target" in GNU terminology means the target of a compiler,
dnl which is not applicable here.
dnl
dnl This must be run before the first compiler check.
PA_CROSS_COMPILE

dnl Checks for programs.
AC_USE_SYSTEM_EXTENSIONS
AC_PROG_CC
PA_CC_AUTODEPS
AC_PROG_LN_S
AC_PROG_MAKE_SET
AC_PROG_INSTALL
AC_CHECK_TOOL([AR], [ar])
AC_CHECK_TOOL([RANLIB], [ranlib], [:])

AC_LANG(C)

dnl Some environments abuse __STRICT_ANSI__ to disable some
dnl function declarations
PA_ADD_CPPFLAGS([-U__STRICT_ANSI__])

dnl Add -O3 unless disabled or we are debugging; seems to help this
dnl program quite a bit. If we are debugging, get verbose debug info.
PA_OPTION_DEBUG([],
[PA_ARG_DISABLED([O3], [don't compile with -O3 optimization], [],
 [PA_ADD_LANGFLAGS([-O3])])])

dnl Checks for typedefs, structures, and compiler characteristics.
AC_C_CONST
AC_C_INLINE
AC_C_RESTRICT
AC_TYPE_SIZE_T

AC_HEADER_STDBOOL
AC_CHECK_HEADERS_ONCE(inttypes.h)
AC_CHECK_HEADERS_ONCE(stdnoreturn.h)
AC_CHECK_HEADERS_ONCE(stdatomic.h)
AC_CHECK_HEADERS_ONCE(endian.h)
AC_CHECK_HEADERS_ONCE(sys/endian.h)
AC_CHECK_HEADERS_ONCE(machine/endian.h)

dnl Allow overriding the source of ROM files
AC_ARG_WITH(roms, [alternate source of ROM files])
AS_IF([test -d "$with_roms"],
[ROMDIR=`cd "$with_roms" && pwd`],
[ROMDIR='${top_srcdir}/roms'])
AC_SUBST(ROMDIR)

dnl Force gcc and gcc-compatible compilers treat signed integers
dnl as 2's complement
PA_ADD_CFLAGS([-fwrapv])

dnl Can we be selective about libraries?
PA_ADD_LDFLAGS([-Wl,--as-needed])

dnl Don't put things in common if we can avoid it.  We don't want to
dnl assume all compilers support common, and this will help find those
dnl problems.  This also works around an OSX linker problem.
PA_ADD_CFLAGS([-fno-common])

dnl gcc stack protector; also needed for MinGW to build dirent.h correctly...
PA_ADD_CFLAGS([-fstack-protector])

dnl SDL3
PKG_PROG_PKG_CONFIG
PKG_CHECK_MODULES([SDL3], [sdl3])
CPPFLAGS="$CPPFLAGS $SDL3_CFLAGS"
LIBS="$LIBS $SDL3_LIBS"

dnl Hack: on windows, build as a console app but create abc80win.exe
pa_libs_win="`echo "$LIBS" | sed -e 's/-mwindows//'`"
AS_IF([test x"$LIBS" != x"$pa_libs_win"],
      [LIBS="$pa_libs_win"
       TARGETS="$TARGETS abc80win\$(X)"
      ])

dnl SDL headers
AC_CHECK_HEADERS(SDL3/SDL.h)
AC_CHECK_HEADERS(png.h)

dnl
dnl Loadable module support
dnl
AC_CHECK_HEADERS_ONCE(dlfcn.h)
PA_ARG_ENABLED([modules],
[dynamic module loading (Unix only for now)],
[AC_CHECK_FUNCS(dlopen)
AS_IF([test "x$ac_cv_header_dlfcn_h$ac_cv_func_dlopen" = xyesyes],
[PA_ADD_CFLAGS(-rdynamic)
PA_ADD_CFLAGS(-fvisibility=default)
pa_enable_modules=yes
])])

AS_IF([test "x$pa_enable_modules" = xyes],
[AC_DEFINE([ENABLE_MODULES], [1],
[Define to 1 to enable loadable modules support.])],
[
dnl Don't make symbols visible, there is no point and it just
dnl makes the code slower.
PA_ADD_CFLAGS([-fvisibility=hidden])
])

dnl Bitwise operations
PA_ADD_HEADERS(stdbit.h)
PA_HAVE_FUNC(stdc_count_ones, (0U))
PA_HAVE_FUNC(__builtin_parity, (0U))
PA_HAVE_FUNC(__builtin_popcount, (0U))
PA_HAVE_FUNC(__popcnt, (0U))

dnl x86 compiler intrinsics
PA_ADD_CPPFLAGS(-mrdrnd)
PA_ADD_CPPFLAGS(-mrdseed)

PA_ADD_HEADERS(intrin.h)
PA_ADD_HEADERS(immintrin.h)
PA_ADD_HEADERS(cpuid.h)
PA_HAVE_FUNC(__builtin_expect, (1,1))
PA_HAVE_FUNC(__builtin_constant_p, (0))
PA_HAVE_FUNC(__rdtsc, ())
PA_HAVE_FUNC(__readeflags, ())
PA_HAVE_FUNC(__writeeflags, (0))
PA_HAVE_FUNC(__cpuidex, (NULL,0,0))
PA_HAVE_FUNC(_rdrand32_step, (NULL))
PA_HAVE_FUNC(_rdrand64_step, (NULL))
PA_HAVE_FUNC(_rdseed32_step, (NULL))
PA_HAVE_FUNC(_rdseed64_step, (NULL))
PA_HAVE_FUNC(__pause, ())
PA_HAVE_FUNC(_mm_pause, ())
PA_HAVE_FUNC(__builtin_ia32_pause, ())
PA_HAVE_FUNC(__builtin_parity, (0))
PA_HAVE_FUNC(__builtin_popcnt, (0))

PA_HAVE_FUNC(_bittest, (NULL, 0))
PA_HAVE_FUNC(_bittestandset, (NULL, 0))
PA_HAVE_FUNC(_bittestandreset, (NULL, 0))

dnl Bit operation intrinsics - the naming here is insanely redundant
PA_HAVE_FUNC(stdc_leading_zeros, (1U))
PA_HAVE_FUNC(stdc_first_leading_one, (1U))
PA_HAVE_FUNC(__lzcnt32, (1))
PA_HAVE_FUNC(__lzcnt, (1))
PA_HAVE_FUNC(_lzcnt_u32, (1))
PA_HAVE_FUNC(__lzcnt_u32, (1))
PA_HAVE_FUNC(__builtin_clz, (1))
PA_HAVE_FUNC(_BitScanForward, (1))

PA_HAVE_FUNC(__lzcnt64, (1))
PA_HAVE_FUNC(_lzcnt_u64, (1))
PA_HAVE_FUNC(__lzcnt_u64, (1))
PA_HAVE_FUNC(__builtin_clzl, (1))
PA_HAVE_FUNC(__builtin_clzll, (1))
PA_HAVE_FUNC(_BitScanForward64, (1))

PA_HAVE_FUNC(__tzcnt32, (1))
PA_HAVE_FUNC(__tzcnt, (1))
PA_HAVE_FUNC(_tzcnt_u32, (1))
PA_HAVE_FUNC(__tzcnt_u32, (1))
PA_HAVE_FUNC(__builtin_ctz, (1))
PA_HAVE_FUNC(_BitScanReverse, (1))

PA_HAVE_FUNC(__tzcnt64, (1))
PA_HAVE_FUNC(_tzcnt_u64, (1))
PA_HAVE_FUNC(__tzcnt_u64, (1))
PA_HAVE_FUNC(__builtin_ctzl, (1))
PA_HAVE_FUNC(__builtin_ctzll, (1))
PA_HAVE_FUNC(_BitScanReverse64, (1))

dnl System headers
PA_ADD_HEADERS(windows.h)

AC_CHECK_HEADERS_ONCE(dirent.h)
AC_CHECK_HEADERS_ONCE(sys/types.h)
AC_CHECK_HEADERS_ONCE(sys/stat.h)
AC_CHECK_HEADERS_ONCE(sys/file.h)
AC_CHECK_HEADERS_ONCE(sys/time.h)
AC_CHECK_HEADERS_ONCE(sys/ioctl.h)
AC_CHECK_HEADERS_ONCE(unistd.h)
AC_CHECK_HEADERS_ONCE(fcntl.h)
AC_CHECK_HEADERS_ONCE(paths.h)

AC_CHECK_HEADERS_ONCE(io.h)
AC_CHECK_HEADERS_ONCE(direct.h)
AC_CHECK_HEADERS_ONCE(synchapi.h)
AC_CHECK_HEADERS_ONCE(mmsystem.h)
AC_CHECK_HEADERS_ONCE(timeapi.h)
AC_CHECK_HEADERS_ONCE(process.h)
AC_CHECK_HEADERS_ONCE(share.h)

AC_CHECK_TYPES(ssize_t)
AC_CHECK_TYPES(ptrdiff_t)

dnl Sockets
PA_ADD_HEADERS(netdb.h)
PA_ADD_HEADERS(winsock2.h)
PA_ADD_HEADERS(sys/socket.h)
PA_ADD_HEADERS(ws2tcpip.h)
PA_ADD_HEADERS(netinet/in.h)
PA_ADD_HEADERS(netinet/ip.h)
PA_ADD_HEADERS(netinet/tcp.h)
PA_ADD_HEADERS(arpa/inet.h)
PA_ADD_HEADERS(afunix.h)
PA_ADD_HEADERS(sys/un.h)
PA_ADD_HEADERS(net/ethernet.h)
PA_ADD_HEADERS(linux/if_packet.h)
PA_ADD_HEADERS(linux/netlink.h)
AC_CHECK_TYPES(socklen_t)
AC_CHECK_TYPES(sa_family_t)
AC_CHECK_TYPES(struct sockaddr_in)
AC_CHECK_TYPES(struct sockaddr_in6)
AC_CHECK_TYPES(struct sockaddr_un)
AC_CHECK_TYPES(struct sockaddr_ll)
AC_CHECK_TYPES(struct sockaddr_nl)
AC_CHECK_TYPES(struct sockaddr_storage)
AC_CHECK_TYPES(struct addrinfo)
AC_CHECK_FUNCS(getaddrinfo)
AC_CHECK_FUNCS(accept4)

dnl termios and speed_t
PA_ADD_HEADERS(termios.h)
AC_CHECK_TYPES(speed_t)

dnl Useful functions which we may lack
AC_CHECK_FUNCS([mempcpy])
AC_REPLACE_FUNCS(asprintf)

dnl Windows stat functions are a bit different, sigh...
AC_CHECK_TYPES([struct _stat64])
AC_CHECK_TYPES([struct stat])
AC_CHECK_FUNCS([stat _stat64])
AC_CHECK_FUNCS([fstat _fstat64])

dnl Other things different in Windows...
PA_ADD_HEADERS(time.h)
AC_SEARCH_LIBS([strcpy_s], [ssp])
AC_SEARCH_LIBS([__strcpy_chk], [ssp])
AC_REPLACE_FUNCS(localtime_r)
PA_HAVE_FUNC([localtime_s], [(NULL, NULL)])

dnl POSIX file handling
AC_CHECK_TYPES(mode_t)
AC_CHECK_FUNCS(flock)

dnl Windows file/directory handling
AC_CHECK_FUNCS(_mkdir)
AC_CHECK_FUNCS([_findfirst _findfirst64])
AC_CHECK_FUNCS(_sopen)
AC_CHECK_FUNCS([_setmode])

dnl Temporary file functions
AC_CHECK_FUNCS([mkstemp tempnam])

dnl How to set file size
AC_CHECK_FUNCS([ftruncate _chsize_s _chsize])

dnl Memory mapping
PA_ADD_HEADERS(sys/mman.h)
AC_CHECK_FUNCS([sysconf])
AC_CHECK_FUNCS([getpagesize])
AC_CHECK_FUNCS([mmap])
AC_CHECK_FUNCS([msync])

dnl Timekeeping...
AC_CHECK_FUNCS(clock_gettime)
AC_CHECK_FUNCS(clock_nanosleep)
AC_CHECK_FUNCS(nanosleep)
AC_CHECK_FUNCS(gettimeofday)

dnl fnmatch()
AC_FUNC_FNMATCH
AS_IF([test $ac_cv_func_fnmatch_works = no], [AC_LIBOBJ(fnmatch)])

dnl Process and console handling
AC_FUNC_FORK
AC_CHECK_FUNCS([getpid _getpid GetCurrentProcessId])
AC_CHECK_FUNCS(setsid)
PA_HAVE_FUNC(AllocConsole, ())

dnl Checks for library functions.
AC_SEARCH_LIBS([scalbn], [m])
AC_SEARCH_LIBS([deflate], [z])
AC_SEARCH_LIBS([png_write_png], [png])
AC_SEARCH_LIBS([clock_gettime], [rt])
AC_SEARCH_LIBS([timeBeginPeriod], [winmm])
AC_SEARCH_LIBS([WSAStartup], [ws2_32])

dnl
dnl Some rather useful gcc extensions...
dnl
PA_HAVE_FUNC(__builtin_constant_p, (0))
PA_HAVE_FUNC(__builtin_choose_expr, (0,1,2))

dnl
dnl Check for supported gcc attributes; some compilers (e.g. Sun CC)
dnl support these, but don't define __GNUC__ as they don't support
dnl some other features of gcc.
dnl
PA_COMMON_ATTRIBUTES

dnl
dnl Support function sections (if available)
dnl Would be nice to know how to do this on other compilers...
dnl
PA_OPTION_GC

dnl
dnl support LTO
dnl
PA_OPTION_LTO

dnl
dnl support sanitizers (if available)
dnl
PA_OPTION_SANITIZER

dnl If we have gcc, add appropriate code cleanliness options
PA_ADD_CPPFLAGS([-W])
PA_ADD_CPPFLAGS([-Wall])
dnl LLVM doesn't error out on invalid -W options unless this option is
dnl specified first.  Enable this so this script can actually discover
dnl which -W options are possible for this compiler.
PA_ADD_CPPFLAGS([-Werror=unknown-warning-option])
dnl Suppress warning for unknown pragmas
PA_ADD_CPPFLAGS([-Wunknown-pragmas],[-Wno-unknown-pragmas])
dnl Suppress format warning on Windows targets due to their <inttypes.h>
PA_ADD_CPPFLAGS([-Wpedantic-ms-format],[-Wno-pedantic-ms-format])
dnl This is needed because we intentionally expect strncpy() to fill
dnl in a zero-padded (not zero-terminated) buffer in several backends
PA_ADD_CPPFLAGS([-Wstringop-truncation],[-Wno-stringop-truncation])
dnl PA_ADD_CPPFLAGS([-Wwrite-strings])

dnl Various warnings...
PA_ADD_CPPFLAGS([-Wimplicit])
PA_ADD_CPPFLAGS([-Wmissing-braces])
PA_ADD_CPPFLAGS([-Wreturn-type])
PA_ADD_CPPFLAGS([-Wtrigraphs])
PA_ADD_CPPFLAGS([-Wpointer-arith])
PA_ADD_CPPFLAGS([-Wstrict-prototypes])
PA_ADD_CPPFLAGS([-Wmissing-prototypes])
PA_ADD_CPPFLAGS([-Wmissing-declarations])
PA_ADD_CPPFLAGS([-Wcomment])
PA_ADD_CPPFLAGS([-Wvla])
PA_ARG_ENABLED([werror],
 [compile with -Werror to error out on any warning],
 [PA_ADD_CPPFLAGS([-Werror])],
)

dnl Warnings that are probabilistic based on the compiler version, and
dnl only should be used specifically when looking for opportunities to
dnl address or optimize these cases.
PA_ARG_ENABLED([suggestions],
 [compile with compiler suggestion warnings enabled],
 [PA_ADD_CFLAGS([-Wsuggest-attribute=pure])
  PA_ADD_CFLAGS([-Wsuggest-attribute=const])
  PA_ADD_CFLAGS([-Wsuggest-attribute=noreturn])
  PA_ADD_CFLAGS([-Wsuggest-attribute=format])
  PA_ADD_CFLAGS([-Wsuggest-attribute=cold])
  PA_ADD_CFLAGS([-Wsuggest-attribute=malloc])])

dnl
dnl On some versions of gcc, -Werror=missing-prototypes causes problems
dnl with C99-style external inlines.  Test this *after* adding the -Werror
dnl options.
dnl
PA_CHECK_BAD_STDC_INLINE
PA_C_TYPEOF

AC_CONFIG_FILES([Makefile roms/Makefile roms/src/Makefile common.mk])
AC_OUTPUT
