//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kmemory.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:58 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_MEMORY_H_
 #define _KERNEL_MODE_MEMORY_H_

#include "kconfig.h"
 
#ifdef __cplusplus
extern "C" {
#endif

#pragma warning(push, 3)

#ifdef _KCLASS_USE_IFS_DEF_
 #undef _KCLASS_USE_BOSSE_DEF_
 #include "ntifs.h"
#else
 #include "ntddk.h"
#endif // _KCLASS_USE_IFS_DEF_

#pragma warning(pop)

#ifdef __cplusplus
} //extern "C"
#endif

//#define __PLACEMENT_NEW_INLINE

#include "kheap.h"

//namespace kclass {

#define   BASE_HEAP_SIZE          (1024*256)
//#define   BASE_HEAP_SIZE          (1024*128)
//#define   BASE_HEAP_SIZE          (1024*32)
#define   BASE_HEAP_POOL_TYPE     NonPagedPool
extern    class kclass::KHeap*    pBaseHeap;

void* __cdecl operator new (size_t size);
void* __cdecl operator new (size_t size, POOL_TYPE PoolType);
inline void* __cdecl operator new (size_t /*size*/, void* p) { return p; };
void  __cdecl operator delete (void *, void *);
void  __cdecl operator delete (void* p);
void* __cdecl operator new[] (size_t size);
void  __cdecl operator delete[] (void* p);

void * __cdecl kmalloc (size_t size);
void   __cdecl kfree (void * p);
//void * __cdecl krealloc (void * p, size_t size);
void * __cdecl kcalloc (size_t nitems, size_t size);

//} // namespace kclass

#endif  // _KERNEL_MODE_MEMORY_H_





