/*
 * Copyright (c) 2026 HPMicro
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdlib.h>
#include "avp_config.h"
#include "avp_alloc.h"

#if CONFIG_CHERRYAVP_DEBUG_MEMORY
void *avp_malloc_dbg(size_t size, const char *file, const char *func, int line)
{
    (void)file;
    (void)func;
    (void)line;
    return malloc(size);
}

void *avp_calloc_dbg(size_t count, size_t size, const char *file, const char *func, int line)
{
    (void)file;
    (void)func;
    (void)line;
    return calloc(count, size);
}

void *avp_realloc_dbg(void *ptr, size_t size, const char *file, const char *func, int line)
{
    (void)file;
    (void)func;
    (void)line;
    return realloc(ptr, size);
}

void avp_free_dbg(void *ptr, const char *file, const char *func, int line)
{
    (void)file;
    (void)func;
    (void)line;
    free(ptr);
}
#else
void *avp_malloc(size_t size)
{
    return malloc(size);
}

void *avp_calloc(size_t count, size_t size)
{
    return calloc(count, size);
}

void *avp_realloc(void *ptr, size_t size)
{
    return realloc(ptr, size);
}

void avp_free(void *ptr)
{
    free(ptr);
}
#endif
