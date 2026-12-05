#ifndef __PLUMB_STDDEF_H
#define __PLUMB_STDDEF_H
#define _STDDEF_H 1
#define _STDDEF_H_ 1
#define _GCC_STDDEF_H 1
typedef __SIZE_TYPE__ size_t;
typedef __PTRDIFF_TYPE__ ptrdiff_t;
#ifndef __cplusplus
typedef __WCHAR_TYPE__ wchar_t;
#endif
typedef struct { long long __max_align_ll; long double __max_align_ld; } max_align_t;
#define NULL ((void *)0)
#define offsetof(type, member) ((size_t) &((type *) 0)->member)
#endif
#undef __need_size_t
#undef __need_ptrdiff_t
#undef __need_wchar_t
#undef __need_NULL
#undef __need_wint_t
#undef __need_offsetof