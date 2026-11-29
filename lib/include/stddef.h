#ifndef NUOCC_STDDEF_H
#define NUOCC_STDDEF_H

/*
 * The language has only signed integers. size_t therefore keeps the signed
 * type which has the same width as an address on this target.
 */
#if NUOCC_POINTER_SIZE == 2
typedef int size_t;
#elif NUOCC_POINTER_SIZE == 8
typedef long size_t;
#else
#error unsupported pointer width for size_t
#endif

/* How far apart two addresses are, measured in bytes. */
#if NUOCC_POINTER_SIZE == 2
typedef int ptrdiff_t;
#elif NUOCC_POINTER_SIZE == 8
typedef long ptrdiff_t;
#else
#error unsupported pointer width for ptrdiff_t
#endif

/* The zero which stands for either an integer or a pointer at nothing. */
#ifndef NULL
#define NULL 0
#endif

#endif  /* NUOCC_STDDEF_H */
