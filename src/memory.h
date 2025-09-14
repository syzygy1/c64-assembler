#ifndef	EXEC_MEMORY_H
#define	EXEC_MEMORY_H

static UBYTE *AllocMem(size_t size, int flags)
{
    return calloc(1, size);
}

static void FreeMem(void *p, size_t size)
{
    free(p);
}

#define MEMF_PUBLIC (1L<<0)
#define MEMF_CLEAR   (1L<<16)	/* AllocMem: NULL out area before return */

#endif	/* EXEC_MEMORY_H */

