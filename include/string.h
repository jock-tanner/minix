/* The <string.h> header contains prototypes for the string handling 
 * functions.
 */

#ifndef _STRING_H
#define _STRING_H

#define NULL    ((void *)0)

#ifndef _SIZE_T
#define _SIZE_T
typedef unsigned int size_t;	/* type returned by sizeof */
#endif /*_SIZE_T */

/* Function Prototypes. */
#ifndef _ANSI_H
#include <ansi.h>
#endif

_PROTOTYPE( void *memchr, (const void *_s, int _c, size_t _n)		);
_PROTOTYPE( int memcmp, (const void *_s1, const void *_s2, size_t _n)	);
_PROTOTYPE( void *memcpy, (void *_s1, const void *_s2, size_t _n)	);
_PROTOTYPE( void *memmove, (void *_s1, const void *_s2, size_t _n)	);
_PROTOTYPE( void *memset, (void *_s, int _c, size_t _n)			);
_PROTOTYPE( char *strcat, (char *_s1, const char *_s2)			);
_PROTOTYPE( char *strchr, (const char *_s, int _c)			);
_PROTOTYPE( int strncmp, (const char *_s1, const char *_s2, size_t _n)	);
_PROTOTYPE( int strcmp, (const char *_s1, const char *_s2)		);
_PROTOTYPE( int strcoll, (const char *_s1, const char *_s2)		);
_PROTOTYPE( char *strcpy, (char *_s1, const char *_s2)			);
_PROTOTYPE( size_t strcspn, (const char *_s1, const char *_s2)		);
_PROTOTYPE( char *strerror, (int _errnum)				);
_PROTOTYPE( size_t strlen, (const char *_s)				);
_PROTOTYPE( char *strncat, (char *_s1, const char *_s2, size_t _n)	);
_PROTOTYPE( char *strncpy, (char *_s1, const char *_s2, size_t _n)	);
_PROTOTYPE( char *strpbrk, (const char *_s1, const char *_s2)		);
_PROTOTYPE( char *strrchr, (const char *_s, int _c)			);
_PROTOTYPE( size_t strspn, (const char *_s1, const char *_s2)		);
_PROTOTYPE( char *strstr, (const char *_s1, const char *_s2)		);
_PROTOTYPE( char *strtok, (char *_s1, const char *_s2)			);
_PROTOTYPE( size_t strxfrm, (char *_s1, const char *_s2, size_t _n)	);

#ifdef _MINIX
/* For backward compatibility. */
_PROTOTYPE( char *index, (const char *_s, int _charwanted)		);
_PROTOTYPE( char *rindex, (const char *_s, int _charwanted)		);
_PROTOTYPE( void bcopy, (const void *_src, void *_dst, size_t _length)	);
_PROTOTYPE( int bcmp, (const void *_s1, const void *_s2, size_t _length));
_PROTOTYPE( void bzero, (void *_dst, size_t _length)			);
_PROTOTYPE( void *memccpy, (char *_dst, const char *_src, int _ucharstop,
						    size_t _size)	);
/* Misc. extra functions */
_PROTOTYPE( int strcasecmp, (const char *_s1, const char *_s2)		);
_PROTOTYPE( int strncasecmp, (const char *_s1, const char *_s2,
							size_t _len)	);
_PROTOTYPE( size_t strnlen, (const char *_s, size_t _n)			);
#endif


#ifdef __stackette
/* The twins for pointers in the stack space: one letter for each pointer
 * parameter, d for the data space and s for the stack space; cemcom calls
 * them by itself (ADDRSPACE.md).
 */
_PROTOTYPE( size_t strlen_s, (const __stack char *_s) );
_PROTOTYPE( __stack char * strchr_s, (const __stack char *_s, int _c) );
_PROTOTYPE( __stack char * strrchr_s, (const __stack char *_s, int _c) );
_PROTOTYPE( void __stack * memchr_s, (const __stack void *_s, int _c, size_t _n) );
_PROTOTYPE( void __stack * memset_s, (__stack void *_s, int _c, size_t _n) );
_PROTOTYPE( __stack char * strcpy_sd, (__stack char *_s1, const char *_s2) );
_PROTOTYPE( char * strcpy_ds, (char *_s1, const __stack char *_s2) );
_PROTOTYPE( __stack char * strcpy_ss, (__stack char *_s1, const __stack char *_s2) );
_PROTOTYPE( __stack char * strncpy_sd, (__stack char *_s1, const char *_s2, size_t _n) );
_PROTOTYPE( char * strncpy_ds, (char *_s1, const __stack char *_s2, size_t _n) );
_PROTOTYPE( __stack char * strncpy_ss, (__stack char *_s1, const __stack char *_s2, size_t _n) );
_PROTOTYPE( __stack char * strcat_sd, (__stack char *_s1, const char *_s2) );
_PROTOTYPE( char * strcat_ds, (char *_s1, const __stack char *_s2) );
_PROTOTYPE( __stack char * strcat_ss, (__stack char *_s1, const __stack char *_s2) );
_PROTOTYPE( __stack char * strncat_sd, (__stack char *_s1, const char *_s2, size_t _n) );
_PROTOTYPE( char * strncat_ds, (char *_s1, const __stack char *_s2, size_t _n) );
_PROTOTYPE( __stack char * strncat_ss, (__stack char *_s1, const __stack char *_s2, size_t _n) );
_PROTOTYPE( int strcmp_sd, (const __stack char *_s1, const char *_s2) );
_PROTOTYPE( int strcmp_ds, (const char *_s1, const __stack char *_s2) );
_PROTOTYPE( int strcmp_ss, (const __stack char *_s1, const __stack char *_s2) );
_PROTOTYPE( int strncmp_sd, (const __stack char *_s1, const char *_s2, size_t _n) );
_PROTOTYPE( int strncmp_ds, (const char *_s1, const __stack char *_s2, size_t _n) );
_PROTOTYPE( int strncmp_ss, (const __stack char *_s1, const __stack char *_s2, size_t _n) );
_PROTOTYPE( __stack void * memcpy_sd, (__stack void *_s1, const void *_s2, size_t _n) );
_PROTOTYPE( void * memcpy_ds, (void *_s1, const __stack void *_s2, size_t _n) );
_PROTOTYPE( __stack void * memcpy_ss, (__stack void *_s1, const __stack void *_s2, size_t _n) );
_PROTOTYPE( __stack void * memmove_sd, (__stack void *_s1, const void *_s2, size_t _n) );
_PROTOTYPE( void * memmove_ds, (void *_s1, const __stack void *_s2, size_t _n) );
_PROTOTYPE( __stack void * memmove_ss, (__stack void *_s1, const __stack void *_s2, size_t _n) );
_PROTOTYPE( int memcmp_sd, (const __stack void *_s1, const void *_s2, size_t _n) );
_PROTOTYPE( int memcmp_ds, (const void *_s1, const __stack void *_s2, size_t _n) );
_PROTOTYPE( int memcmp_ss, (const __stack void *_s1, const __stack void *_s2, size_t _n) );
_PROTOTYPE( __stack char * strstr_sd, (const __stack char *_s1, const char *_s2) );
_PROTOTYPE( char * strstr_ds, (const char *_s1, const __stack char *_s2) );
_PROTOTYPE( __stack char * strstr_ss, (const __stack char *_s1, const __stack char *_s2) );
_PROTOTYPE( __stack char * strpbrk_sd, (const __stack char *_s1, const char *_s2) );
_PROTOTYPE( char * strpbrk_ds, (const char *_s1, const __stack char *_s2) );
_PROTOTYPE( __stack char * strpbrk_ss, (const __stack char *_s1, const __stack char *_s2) );
_PROTOTYPE( size_t strspn_sd, (const __stack char *_s1, const char *_s2) );
_PROTOTYPE( size_t strspn_ds, (const char *_s1, const __stack char *_s2) );
_PROTOTYPE( size_t strspn_ss, (const __stack char *_s1, const __stack char *_s2) );
_PROTOTYPE( size_t strcspn_sd, (const __stack char *_s1, const char *_s2) );
_PROTOTYPE( size_t strcspn_ds, (const char *_s1, const __stack char *_s2) );
_PROTOTYPE( size_t strcspn_ss, (const __stack char *_s1, const __stack char *_s2) );
#endif

#endif /* _STRING_H */
