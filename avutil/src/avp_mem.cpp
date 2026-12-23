/* SPDX-License-Identifier: Apache-2.0 */
#include <cstdlib>
#include <new>
#include "avp_common.h"

void *operator new(size_t size)
{
    void *ptr = avp_malloc((size == 0) ? 1 : size);
    if (ptr == nullptr) {
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS) || defined(_CPPUNWIND)
        throw std::bad_alloc();
#else
        std::abort();
#endif
    }
    return ptr;
}

void *operator new[](size_t size)
{
    return ::operator new(size);
}

void operator delete(void *ptr) noexcept
{
    if (ptr != nullptr) {
        avp_free(ptr);
    }
}

void operator delete[](void *ptr) noexcept
{
    ::operator delete(ptr);
}

#if defined(__cpp_sized_deallocation)
void operator delete(void *ptr, size_t) noexcept
{
    ::operator delete(ptr);
}

void operator delete[](void *ptr, size_t) noexcept
{
    ::operator delete(ptr);
}
#endif
