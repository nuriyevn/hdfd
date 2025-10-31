//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kmemory.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:54 2004
//  
// Revision History:
//  
////

#include "kheap.h"
#include "kmemory.h"

using namespace kclass;

KHeap*    pBaseHeap = NULL;

void* __cdecl operator new (size_t size)
{
  return kmalloc (size);
} // operator new

void* __cdecl operator new (size_t size, POOL_TYPE PoolType)
{
  return kmalloc (size);
} // operator new

//void* __cdecl operator new (size_t size, void* p)
//{
//  return ((p) ? p : new unsigned char[size]);
//} // operator new

void __cdecl operator delete (void *, void *)
{
  return;
} // operator delete

void __cdecl operator delete (void* p)
{
  kfree (p);
} // operator delete

void* __cdecl operator new[](size_t size)
{
  return kmalloc (size);
} // operator new[]

void __cdecl operator delete[](void* p)
{
  kfree (p);
} // operator delete[]

void * __cdecl kmalloc (size_t size)
{
  if (NULL != pBaseHeap)
#if DBG
    return pBaseHeap->DebugAlloc(size);
#else
    return pBaseHeap->_Alloc(size);
#endif // DBG
  return NULL;
}

void __cdecl kfree (void * p)
{
  if (NULL != pBaseHeap)
#if DBG
    pBaseHeap->DebugFree (p);
#else
    pBaseHeap->Free(p);
#endif // DBG
} // free

//
//      (1) realloc(NULL, newsize) is equivalent to malloc(newsize)
//
//      (2) realloc(pblock, 0) is equivalent to free(pblock) (except that
//          NULL is returned)
//
//      (3) if the realloc() fails, the object pointed to by pblock is left
//          unchanged
//
//extern "C" void * __cdecl realloc (void * p, size_t size)
//{
//  if (NULL != p)
//  {
//    void* p_new = NULL;
//    if (0 == size)
//    {
//      free (p);
//    }
//    else
//    {
//      p_new = malloc (size);
//      if (NULL != p_new)
//      {
//      //  memcpy (p_new, p, old_size); ???????
//        free (p);
//      }
//    }
//    return p_new;
//  }
//  
//  // 'p' is 0, and HeapReAlloc doesn't act like realloc() here
//  return malloc (size);
//} // realloc

void * __cdecl kcalloc (size_t nitems, size_t size)
{
  void* p = kmalloc (nitems * size);
  if (NULL != p)
    memset (p, 0, nitems * size);
  return p;
} // calloc

#ifdef __cplusplus
extern "C" {
#endif

void * __cdecl malloc (size_t size)
{
  return kmalloc (size);
} // malloc

void __cdecl free (void * p)
{
  kfree (p);
} // free

void * __cdecl calloc (size_t nitems, size_t size)
{
  return kcalloc (nitems, size);
} // calloc

void   __cdecl exit (int)
{

} // exit

#ifdef __cplusplus
} //extern "C"
#endif




