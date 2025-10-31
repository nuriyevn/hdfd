
//#include <ntddk.h>
#include <ntifs.h>
#include "kernel.h"

void *crypto_malloc(size_t size)
{
#if DBG
   return size ? ExAllocatePoolWithTag(NonPagedPool, size, ' wen') : NULL;
#else
   return size ? ExAllocatePool(NonPagedPool, size) : NULL;
#endif
}


void *crypto_calloc(size_t num, size_t size)
{
#if DBG
   return size ? ExAllocatePoolWithTag(NonPagedPool, size * num, ' wen') : NULL;
#else
   return size ? ExAllocatePool(NonPagedPool, size * num) : NULL;
#endif
}

//void* crypto_realloc(void *memblock, size_t size)
//{
//    if (NULL == memblock)
//        return crypto_malloc(size);
//
//    if (0 == size)
//    {
//        crypto_free (memblock);
//        return NULL;
//    }
//
//} // crypto_realloc

void crypto_free(void *memblock)
{
   if ( memblock ) ExFreePool(memblock);
}
