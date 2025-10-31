//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kheap.cpp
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

//
// ƒанный код можно использовать на IRQL <= DISPATCH_LEVEL,
//

#pragma optimize( "gt", on )
//#pragma optimize( "gs", on )

#include "kheap.h"

using namespace kclass;

#define SIZE_OF_WORD   8      //(sizeof(unsigned long)*8)
#define VALUE_OF_WORD  0xff   //(0xffffffff)


#if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
void* KHeap::operator new(size_t size_of, size_t size)
{
  return operator new(size_of, size, PagedPool);
}

void* KHeap::operator new(size_t size_of, size_t size, POOL_TYPE PoolType)
{
  KIRQL  kirql = ::KeGetCurrentIrql();

  if (kirql > DISPATCH_LEVEL)
    return NULL;

  if (
      kirql == DISPATCH_LEVEL &&
      (
       PoolType == PagedPool ||
       PoolType == PagedPoolCacheAligned
      )
     )
    return NULL;

#ifndef _KCLASS_KHEAP_USE_SYSTEM_HEAP_
  size_t heap_size = ROUND_TO_PAGES(size);
  size_t mask_size = (heap_size/KH_BLOCK_ALLOCATION_GRANULARITY/SIZE_OF_WORD);
  size = heap_size + mask_size + SIZEOF_KHEAP;
#else
  size = SIZEOF_KHEAP;
#endif // _KCLASS_KHEAP_USE_SYSTEM_HEAP_

  KHeap* pThis = static_cast <KHeap*> (::ExAllocatePool(PoolType, size));
  if (pThis != 0)
  {
#ifndef _KCLASS_KHEAP_USE_SYSTEM_HEAP_
    pThis->m_dwSize = heap_size;
    pThis->m_dwMaskSize = mask_size*SIZE_OF_WORD;
#endif // _KCLASS_KHEAP_USE_SYSTEM_HEAP_    
    pThis->m_PoolType = PoolType;
  }

  return static_cast <void*> (pThis);
}

void KHeap::operator delete(void* p, size_t size)
{
  KHeap* pThis = static_cast <KHeap*> (p);

  if (pThis != NULL)
    operator delete(p, size, (POOL_TYPE)pThis->m_PoolType);

  return;
}

void KHeap::operator delete(void* p, size_t size, POOL_TYPE)
{
  KHeap* pThis = static_cast <KHeap*> (p);
  KIRQL  kirql = ::KeGetCurrentIrql();

  if (pThis != NULL)
  {
    if (kirql > DISPATCH_LEVEL)
      return;

    if (
        kirql == DISPATCH_LEVEL &&
        (
         pThis->m_PoolType == PagedPool ||
         pThis->m_PoolType == PagedPoolCacheAligned
        )
       )
      return;
    
    ::ExFreePool(p);
  }

  return;
}
#else //_USER_MODE_
void* KHeap::operator new(size_t size_of, size_t size)
{
  size_t heap_size = ROUND_TO_PAGES(size);
  size_t mask_size = (heap_size/KH_BLOCK_ALLOCATION_GRANULARITY/SIZE_OF_WORD);
  size = heap_size + mask_size + SIZEOF_KHEAP;

  KHeap* pThis = static_cast <KHeap*> (::malloc(size));
  if (pThis != 0)
  {
    pThis->m_dwSize = heap_size;
    pThis->m_dwMaskSize = mask_size*SIZE_OF_WORD;
  }

  return static_cast <void*> (pThis);
}

void KHeap::operator delete(void* p, size_t size)
{
  if (p != NULL)
    ::free(p);
}
#endif //_USER_MODE_

KHeap::KHeap()
{
#ifndef _KCLASS_KHEAP_USE_SYSTEM_HEAP_
  m_pNextHeap = NULL;
  m_pPrevHeap = NULL;
  m_dwFreeSpace = m_dwSize - KH_BLOCK_ALLOCATION_GRANULARITY;
  m_dwStartIndexFreeSpace = 0;
//  m_dwSize;   - определено в operator new
 #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
  if (
      m_PoolType == PagedPool ||
      m_PoolType == PagedPoolCacheAligned
     )
    KeInitializeEvent(&m_EventLock, SynchronizationEvent, TRUE);
  else
    KeInitializeSpinLock(&m_SpinLock);
 #else
  InitializeCriticalSection(&m_Lock);
 #endif //_USER_MODE_
  m_pMaskArray = reinterpret_cast <unsigned char *> (this) + SIZEOF_KHEAP;
  m_pArray = m_pMaskArray + m_dwMaskSize/SIZE_OF_WORD;
  
  memset(m_pMaskArray, 0, m_dwMaskSize/SIZE_OF_WORD);
#endif //_KCLASS_KHEAP_USE_SYSTEM_HEAP_

 #ifdef _DEBUG
  m_nAllocFnCount = 0;
  m_nAllocFn2Count = 0;
  m_nAllocFn3Count = 0;
  m_nAllocFn4Count = 0;
 #endif //_DEBUG
}

KHeap::KHeap(KHeap *pPrevHeap)
{
#ifndef _KCLASS_KHEAP_USE_SYSTEM_HEAP_
  m_pNextHeap = NULL;
  m_pPrevHeap = pPrevHeap;
  m_dwFreeSpace = m_dwSize - KH_BLOCK_ALLOCATION_GRANULARITY;
  m_dwStartIndexFreeSpace = 0;
//  m_dwSize;   - определено в operator new
#if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
  if (
      m_PoolType == PagedPool ||
      m_PoolType == PagedPoolCacheAligned
     )
    KeInitializeEvent(&m_EventLock, SynchronizationEvent, TRUE);
  else
    KeInitializeSpinLock(&m_SpinLock);
#else
  InitializeCriticalSection(&m_Lock);
#endif //_USER_MODE_  m_pMaskArray = static_cast <unsigned char *> (this) + SIZEOF_KHEAP;
  m_pArray = m_pMaskArray + m_dwMaskSize/SIZE_OF_WORD;
  
  memset(m_pMaskArray, 0, m_dwMaskSize/SIZE_OF_WORD);
#endif //_KCLASS_KHEAP_USE_SYSTEM_HEAP_

#ifdef _DEBUG
  m_nAllocFnCount = 0;
  m_nAllocFn2Count = 0;
  m_nAllocFn3Count = 0;
  m_nAllocFn4Count = 0;
#endif //_DEBUG
}

KHeap::~KHeap()
{

}

void KHeap::Destroy()
{
#ifndef _KCLASS_KHEAP_USE_SYSTEM_HEAP_
  KHeap* pKHeapLast = this->m_pNextHeap;
  KHeap* pKHeapTmp;

  if (m_pPrevHeap == NULL)
  {
    while (pKHeapLast != NULL)
    {
      pKHeapTmp = pKHeapLast;
      pKHeapLast = pKHeapLast->m_pNextHeap;
      delete pKHeapTmp;
    }
  }
#endif // _KCLASS_KHEAP_USE_SYSTEM_HEAP_
  delete this;
}

void* KHeap::Alloc(unsigned long dwSize)
{
#ifdef _KCLASS_KHEAP_USE_SYSTEM_HEAP_
  return ::ExAllocatePool(m_PoolType, dwSize);
#else // _KCLASS_KHEAP_USE_SYSTEM_HEAP_
  
  PVOID           pArray = NULL;
  KHeap*          pKHeapNew;
  unsigned long   dwStartIndex;
  unsigned long   dwMaskSize;
  KHeap*          pCurrentKHeap;
  unsigned long   dwPrivateSize;

 #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
  KIRQL           OldIrqlForLock;
 #endif //_USER_MODE_

  if (dwSize == 0)
    return pArray;

  dwSize = KH_ROUND_TO_BLOCK_GRANULARITY(dwSize);
  dwPrivateSize = dwSize + KH_BLOCK_ALLOCATION_GRANULARITY;

 #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
  if (Lock(&OldIrqlForLock) != true)
    return pArray;
 #else
  Lock();
 #endif //_USER_MODE_

  pCurrentKHeap = this;
  dwMaskSize = (dwSize/KH_BLOCK_ALLOCATION_GRANULARITY); // into bits

  while (1)
  {
    if (pCurrentKHeap->m_dwFreeSpace >= dwPrivateSize)
    {
      //if (pCurrentKHeap->FindFreeBlock(dwMaskSize+2, dwStartIndex) == true)
      if (pCurrentKHeap->FindFreeBlockByBytes(dwMaskSize+2, dwStartIndex) == true)
      {
        if (pCurrentKHeap->m_dwStartIndexFreeSpace == dwStartIndex)
          pCurrentKHeap->m_dwStartIndexFreeSpace = dwStartIndex + 1 + dwMaskSize;
        KHeap::MarkUsedBlock(pCurrentKHeap->m_pMaskArray, dwMaskSize, ++dwStartIndex);
        pArray = pCurrentKHeap->m_pArray + dwStartIndex*KH_BLOCK_ALLOCATION_GRANULARITY;
        pCurrentKHeap->m_dwFreeSpace -= dwPrivateSize;
        break;
      }
    }
    if (pCurrentKHeap->m_pNextHeap == NULL)
      break;
    pCurrentKHeap = pCurrentKHeap->m_pNextHeap;
  }

  if (pArray == NULL)
  {                
   #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
    pKHeapNew = new((dwSize+2*KH_BLOCK_ALLOCATION_GRANULARITY) > m_dwSize ? (dwSize+2*KH_BLOCK_ALLOCATION_GRANULARITY) : m_dwSize, (POOL_TYPE)m_PoolType) KHeap();
   #else
    pKHeapNew = new((dwSize+2*KH_BLOCK_ALLOCATION_GRANULARITY) > m_dwSize ? (dwSize+2*KH_BLOCK_ALLOCATION_GRANULARITY) : m_dwSize) KHeap();
   #endif //_USER_MODE_
    if (pKHeapNew != NULL)
    {
      pCurrentKHeap->m_pNextHeap = pKHeapNew;
      pKHeapNew->m_pPrevHeap = pCurrentKHeap;
      pArray = pKHeapNew->Alloc(dwSize);
      if (pArray == NULL)
      {
        pKHeapNew->Destroy();
        pCurrentKHeap->m_pNextHeap = NULL;
      }
    }
  }

 #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
  UnLock(OldIrqlForLock);
 #else
  UnLock();
 #endif //_USER_MODE_

  return pArray;
#endif // _KCLASS_KHEAP_USE_SYSTEM_HEAP_  
}

bool KHeap::Free(void* pArray)
{
#ifdef _KCLASS_KHEAP_USE_SYSTEM_HEAP_
  ::ExFreePool (pArray);
  return true;
#else // _KCLASS_KHEAP_USE_SYSTEM_HEAP_

  bool            bRes = false;

 #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
  KIRQL           OldIrqlForLock;
 #endif //_USER_MODE_
  
 #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
  if (Lock(&OldIrqlForLock) != true)
    return bRes;
 #else
  Lock();
 #endif //_USER_MODE_  

  pArray = reinterpret_cast <void*> (KH_ROUND_TO_BLOCK_GRANULARITY(static_cast <unsigned char*> (pArray) + KH_BLOCK_ALLOCATION_GRANULARITY - 1) - KH_BLOCK_ALLOCATION_GRANULARITY);
  KHeap*          pCurrentKHeap;
  pCurrentKHeap = this;

  while (pCurrentKHeap)
  {
    if (pArray >= static_cast <void*> (pCurrentKHeap->m_pArray) && pArray <= static_cast <void*> (pCurrentKHeap->m_pArray + pCurrentKHeap->m_dwSize))
    {
      unsigned long dwStartIndex = static_cast <unsigned long> ((static_cast <unsigned char*> (pArray)-pCurrentKHeap->m_pArray)/KH_BLOCK_ALLOCATION_GRANULARITY);
      unsigned long dwMaskSize;
      if (pCurrentKHeap->FindUsedBlock(dwStartIndex, dwMaskSize) == true)
      {
        KHeap::MarkFreeBlock(pCurrentKHeap->m_pMaskArray, dwMaskSize, dwStartIndex);
        pCurrentKHeap->m_dwFreeSpace += (dwMaskSize*KH_BLOCK_ALLOCATION_GRANULARITY+KH_BLOCK_ALLOCATION_GRANULARITY);
        if (pCurrentKHeap->m_dwStartIndexFreeSpace > dwStartIndex)
        {
          pCurrentKHeap->m_dwStartIndexFreeSpace = dwStartIndex;
          if (dwStartIndex > 0)
            --(pCurrentKHeap->m_dwStartIndexFreeSpace);
        }
        //else //??????????
        //{
        //  if (pCurrentKHeap->FindFreeBlock(3, pCurrentKHeap->m_dwStartIndexFreeSpace) == false)
        //    pCurrentKHeap->m_dwStartIndexFreeSpace = pCurrentKHeap->m_dwMaskSize - 1;
        //}
        
        //
        // free empty heap
        //
        if (pCurrentKHeap->m_dwFreeSpace == (pCurrentKHeap->m_dwSize - KH_BLOCK_ALLOCATION_GRANULARITY))
        {
          KHeap* pKHeapPrev = pCurrentKHeap->m_pPrevHeap;
          if (pKHeapPrev != NULL)
          {
            KHeap* pKHeapNext = pCurrentKHeap->m_pNextHeap;
            pKHeapPrev->m_pNextHeap = pKHeapNext;
            if (pKHeapNext != NULL)
              pKHeapNext->m_pPrevHeap = pKHeapPrev;
        
            pCurrentKHeap->Destroy();
          }
        }
        bRes = true;
      }
      break;
    }
    pCurrentKHeap = pCurrentKHeap->m_pNextHeap;
  }

 #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
  UnLock(OldIrqlForLock);
 #else
  UnLock();
 #endif //_USER_MODE_

  return bRes;
#endif // _KCLASS_KHEAP_USE_SYSTEM_HEAP_  
}

void* KHeap::DebugAlloc (unsigned long dwSize)
{
  unsigned char* pArray = NULL;
  
  if (0 != dwSize)
  {
    unsigned long full_size = dwSize + 2*KH_BLOCK_ALLOCATION_GRANULARITY;
    pArray = static_cast <unsigned char*> (Alloc (full_size));
    if (NULL != pArray)
    {
      *(reinterpret_cast <unsigned long*> (pArray)) = dwSize;

      unsigned char* ptr = pArray + sizeof (unsigned long);
      for (int i=0; i<(KH_BLOCK_ALLOCATION_GRANULARITY-sizeof (unsigned long)); ++i)
      {
        *ptr = 0xcc;
        ++ptr;
      }
      ptr += dwSize;
      for (int i=0; i<KH_BLOCK_ALLOCATION_GRANULARITY; ++i)
      {
        *ptr = 0xcc;
        ++ptr;
      }

      pArray = pArray + KH_BLOCK_ALLOCATION_GRANULARITY;
    }
  } // if (0 != dwSize)

  return pArray;
} // DebugAlloc

bool KHeap::DebugFree (void* p)
{
  bool bRes = false;

  if (NULL != p)
  {
    unsigned char* pArray = static_cast <unsigned char*> (p) - KH_BLOCK_ALLOCATION_GRANULARITY;
    unsigned long  dwSize = *(reinterpret_cast <unsigned long*> (pArray));

    pArray = pArray + sizeof (unsigned long);
    for (int i=0; i<(KH_BLOCK_ALLOCATION_GRANULARITY-sizeof (unsigned long)); ++i)
    {
      kassert (0xcc == *pArray);
      ++pArray;
    }
    pArray += dwSize;
    for (int i=0; i<KH_BLOCK_ALLOCATION_GRANULARITY; ++i)
    {
      kassert (0xcc == *pArray);
      ++pArray;
    }

    bRes = Free (static_cast <unsigned char*> (p) - KH_BLOCK_ALLOCATION_GRANULARITY);
  }

  return bRes;
} // DebugFree

unsigned long KHeap::GetSizeSystemMemory()
{
  KHeap*          hKHeapSav = this;
  unsigned long   dwSize = 0;

#ifndef _KCLASS_KHEAP_USE_SYSTEM_HEAP_
 #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
  KIRQL           OldIrqlForLock;
 #endif //_USER_MODE_
  
 #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
  if (Lock(&OldIrqlForLock) != true)
    return dwSize;
 #else
  Lock();
 #endif //_USER_MODE_  

  while (hKHeapSav)
  {
    dwSize += hKHeapSav->m_dwSize + hKHeapSav->m_dwMaskSize + SIZEOF_KHEAP;
    hKHeapSav = hKHeapSav->m_pNextHeap;
  }

 #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
  UnLock(OldIrqlForLock);
 #else
  UnLock();
 #endif //_USER_MODE_
#endif //_KCLASS_KHEAP_USE_SYSTEM_HEAP_
  return dwSize;
}

unsigned long KHeap::GetSizeUsageMemory()
{
  unsigned long   dwSize = 0;
  KHeap*          hKHeapSav = this;

#ifndef _KCLASS_KHEAP_USE_SYSTEM_HEAP_
 #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
  KIRQL           OldIrqlForLock;
 #endif //_USER_MODE_
  
 #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
  if (Lock(&OldIrqlForLock) != true)
    return dwSize;
 #else
  Lock();
 #endif //_USER_MODE_  

  while (hKHeapSav)
  {
    dwSize += hKHeapSav->m_dwSize - hKHeapSav->m_dwFreeSpace - KH_BLOCK_ALLOCATION_GRANULARITY;
    hKHeapSav = hKHeapSav->m_pNextHeap;
  }

 #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
  UnLock(OldIrqlForLock);
 #else
  UnLock();
 #endif //_USER_MODE_
#endif // _KCLASS_KHEAP_USE_SYSTEM_HEAP_
  return dwSize;
}

unsigned long KHeap::GetMaskSize()
{
  unsigned long   dwSize = 0;
  KHeap*          hKHeapSav = this;

#ifndef _KCLASS_KHEAP_USE_SYSTEM_HEAP_
 #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
  KIRQL           OldIrqlForLock;
 #endif //_USER_MODE_
  
 #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
  if (Lock(&OldIrqlForLock) != true)
    return dwSize;
 #else
  Lock();
 #endif //_USER_MODE_  

  while (hKHeapSav)
  {
    dwSize += hKHeapSav->m_dwMaskSize;
    hKHeapSav = hKHeapSav->m_pNextHeap;
  }

 #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
  UnLock(OldIrqlForLock);
 #else
  UnLock();
 #endif //_USER_MODE_
#endif // _KCLASS_KHEAP_USE_SYSTEM_HEAP_
  return ((((unsigned long)(dwSize) + 8 - 1) & ~(8 - 1)))/8;
}

unsigned long KHeap::GetMask(void* pHeapsMap, unsigned long dwSizeMap)
{
  unsigned long   dwSize = 0;
  unsigned long   dwSizeCpy;
  KHeap*          hKHeapSav = this;

#ifndef _KCLASS_KHEAP_USE_SYSTEM_HEAP_
  if (pHeapsMap == NULL || dwSizeMap == 0)
    return dwSize;

 #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
  KIRQL           OldIrqlForLock;
 #endif //_USER_MODE_
  
 #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
  if (Lock(&OldIrqlForLock) != true)
    return dwSize;
 #else
  Lock();
 #endif //_USER_MODE_  

  while (hKHeapSav && dwSizeMap)
  {
    dwSizeCpy = dwSizeMap >= (hKHeapSav->m_dwMaskSize/8) ? (hKHeapSav->m_dwMaskSize/8) : dwSizeMap;
    memcpy(pHeapsMap, hKHeapSav->m_pMaskArray, dwSizeCpy);
    dwSizeMap -= dwSizeCpy;
    dwSize += dwSizeCpy;
    pHeapsMap = static_cast <char*> (pHeapsMap) + dwSizeCpy;
    hKHeapSav = hKHeapSav->m_pNextHeap;
  }

 #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
  UnLock(OldIrqlForLock);
 #else
  UnLock();
 #endif //_USER_MODE_
#endif // _KCLASS_KHEAP_USE_SYSTEM_HEAP_

  return dwSize;
}

//
//protected methods
//

#if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
bool KHeap::Lock(PKIRQL pOldIrql)
{
#ifndef _KCLASS_KHEAP_USE_SYSTEM_HEAP_
  KIRQL kirql = ::KeGetCurrentIrql();

  if (
      m_PoolType == PagedPool ||
      m_PoolType == PagedPoolCacheAligned
     )
  {
    //if (kirql == PASSIVE_LEVEL)
    if (kirql < DISPATCH_LEVEL)
    {
      if (KeWaitForSingleObject(&m_EventLock, Executive, KernelMode, FALSE, NULL) == STATUS_SUCCESS)
        return true;
    }
  }
  else
  {
    if (kirql <= DISPATCH_LEVEL)
    {
      KeAcquireSpinLock(&m_SpinLock, pOldIrql);
      return true;
    }
  }
#endif // _KCLASS_KHEAP_USE_SYSTEM_HEAP_
  return false;
}

bool KHeap::UnLock(KIRQL OldIrql)
{
#ifndef _KCLASS_KHEAP_USE_SYSTEM_HEAP_
  KIRQL kirql = ::KeGetCurrentIrql();

  if (
      m_PoolType == PagedPool ||
      m_PoolType == PagedPoolCacheAligned
     )
  {
    //if (kirql == PASSIVE_LEVEL)
    if (kirql < DISPATCH_LEVEL)
    {
      KeSetEvent(&m_EventLock, 0, FALSE);
      return true;
    }
  }
  else
  {
    if (kirql == DISPATCH_LEVEL)
    {
      KeReleaseSpinLock(&m_SpinLock, OldIrql);
      return true;
    }
  }
#endif // _KCLASS_KHEAP_USE_SYSTEM_HEAP_  
  return false;
}
#else //_USER_MODE_
bool KHeap::Lock()
{
  EnterCriticalSection(&m_Lock);
  return true;
}

bool KHeap::UnLock()
{
  LeaveCriticalSection(&m_Lock);
  return true;
}
#endif //_USER_MODE_

unsigned long _fastcall findseries(unsigned char* data, size_t size, size_t count, bool& bRes)
{
//  if(data == NULL)
//    return 0;
//  if(size == 0)
//    return 0;
//  if(count == 0)
//    return 0;

  count -= sizeof(unsigned char);

  register unsigned char* data_end_match = data + count;
  register unsigned char* data_test_match = data;
  register unsigned char* data_end_match_save = data_end_match + sizeof(unsigned char);
  register unsigned char* data_end = data + size;

  while (true)
  {
    if (*data_end_match != 0)
    {
      data_test_match = data_end_match_save;
      data_end_match = data_end_match + sizeof(unsigned char) + count;

      if (data_end_match >= data_end)
        break;

      data_end_match_save = data_end_match + sizeof(unsigned char);
    }
    else
    {
      if (data_end_match <= data_test_match)
      {
        bRes = true;
        break;
      }
      --data_end_match;
    }
  }

  return (data_end_match_save - count - sizeof(unsigned char) - data);
}

#ifndef _KCLASS_KHEAP_USE_SYSTEM_HEAP_
bool KHeap::FindFreeBlockByBytes(unsigned long dwMaskSize, unsigned long& rdwIndex)
{                                                  
  register unsigned char*  pMaskArray;
  register unsigned long   dwIndex;
  register unsigned long   dwMaxIndex;
  bool     bRes = false;

  if (m_dwStartIndexFreeSpace >= m_dwMaskSize)
    return false;

  dwMaxIndex = m_dwMaskSize/SIZE_OF_WORD;     // into bytes
  dwIndex = (m_dwStartIndexFreeSpace)/SIZE_OF_WORD;
  dwMaskSize = 1 + dwMaskSize/SIZE_OF_WORD;
/*
  if (dwMaskSize > 8 && dwMaskSize <= 16)
  {
    dwIndex = (dwIndex & ~1);
  }
  else
  {
    dwIndex = (dwIndex & ~3);
  }
*/
  pMaskArray = m_pMaskArray + dwIndex;
  
  dwIndex += findseries(pMaskArray, (dwMaxIndex-dwIndex), dwMaskSize, bRes);
  dwMaskSize = 1;
/*
  if (dwMaskSize <= 8)
  {
    dwIndex += findseries(pMaskArray, (dwMaxIndex-dwIndex), dwMaskSize, bRes);
    dwMaskSize = 1;
   #ifdef _DEBUG
    ++m_nAllocFnCount;
   #endif //_DEBUG
  }
  else
  {
    if (dwMaskSize <= 16)
    {
      dwIndex += findseries_w(pMaskArray, (dwMaxIndex-dwIndex), KH_ROUND_TO_ALIGN(dwMaskSize, 2), bRes);
      dwMaskSize = 2;
     #ifdef _DEBUG
      ++m_nAllocFn2Count;
     #endif //_DEBUG
    }
    else
    {
      dwIndex += findseries_dw(pMaskArray, (dwMaxIndex-dwIndex), KH_ROUND_TO_ALIGN(dwMaskSize, 4), bRes);
      dwMaskSize = 4;
     #ifdef _DEBUG
      ++m_nAllocFn3Count;
     #endif //_DEBUG
    }
  }
*/
  if (bRes == true)
  {
    rdwIndex = dwIndex*SIZE_OF_WORD;

    if (dwIndex >= dwMaskSize)
    {
      --dwIndex;
      pMaskArray = m_pMaskArray + dwIndex;
      dwIndex = 0;

      for (; dwMaskSize!=0; --dwMaskSize)
      {
        register unsigned char nValue = *pMaskArray--;
        for (register unsigned char i=0x01; i!=0; i=i<<1)
        {
          ++dwIndex;
          if (nValue & i)
          {
            --dwIndex;
            rdwIndex = rdwIndex - dwIndex;
            dwMaskSize = 1;
            break;
          }
        }
      }
    }
  }

  return bRes;
}

bool KHeap::FindFreeBlock(unsigned long dwMaskSize, unsigned long& rdwIndex)
{
  register unsigned char*  pMaskArray;
  register unsigned long   dwMaskRest;
  register unsigned long   dwIndex, dwMaxIndex;
  register unsigned char   nValue;
  register unsigned char   i;

  if (m_dwStartIndexFreeSpace >= m_dwMaskSize)
    return false;

  dwMaxIndex = m_dwMaskSize - m_dwStartIndexFreeSpace;             // into bits
  dwIndex = m_dwStartIndexFreeSpace;
  pMaskArray = m_pMaskArray + m_dwStartIndexFreeSpace/SIZE_OF_WORD;
  
  dwMaskRest = dwMaskSize;

  i = 0x80>>(m_dwStartIndexFreeSpace - SIZE_OF_WORD*(m_dwStartIndexFreeSpace/SIZE_OF_WORD));
  
  if (i != 0x80)
  {
    nValue = *pMaskArray;

    for (; i!=0; i=i>>1)
    {
      if (!(nValue & i))
      {
        if (dwMaskRest == dwMaskSize)
          rdwIndex = dwIndex;
    
        --dwMaskRest;
        if (dwMaskRest == 0)
          return true;
      }
      else
      {
        dwMaskRest = dwMaskSize;
      }
      ++dwIndex;
      --dwMaxIndex;
    }
    i=0x80;
    ++pMaskArray;
  }

  while (dwMaxIndex)
  {
    nValue = *pMaskArray;
    
    if (dwMaskRest >= SIZE_OF_WORD && !(nValue & VALUE_OF_WORD))
    //if (i == 0x80 && dwMaskRest >= SIZE_OF_WORD && !(nValue & VALUE_OF_WORD))
    {
      if (dwMaskRest == dwMaskSize)
        rdwIndex = dwIndex;

      dwIndex += SIZE_OF_WORD;
      dwMaxIndex -= SIZE_OF_WORD;
      dwMaskRest -= SIZE_OF_WORD;
      if (dwMaskRest == 0)
        return true;
    }
    else
    {
      for (; i!=0; i=i>>1)
      {
        if (!(nValue & i))
        {
          if (dwMaskRest == dwMaskSize)
            rdwIndex = dwIndex;
     
          --dwMaskRest;
          if (dwMaskRest == 0)
            return true;
        }
        else
        {
          dwMaskRest = dwMaskSize;
        }
        ++dwIndex;
        --dwMaxIndex;
      }
      i=0x80;
    }

    ++pMaskArray;
  }

  return false;
}

bool KHeap::FindUsedBlock(unsigned long dwStartIndex, unsigned long& rdwMaskSize)
{                                  
  register unsigned long   dwMaxIndex;          // into bits
  register unsigned char   i;

  if (dwStartIndex >= m_dwMaskSize)
    return false;

  dwMaxIndex = m_dwMaskSize - dwStartIndex;

  register unsigned char* pMaskArray = m_pMaskArray + dwStartIndex/SIZE_OF_WORD;
  register unsigned char  nValue;
  register unsigned long  dwMaskSize = 0;

  i = 0x80>>(dwStartIndex - SIZE_OF_WORD*(dwStartIndex/SIZE_OF_WORD));

  if (i != 0x80)
  {
    nValue = *pMaskArray;
    for (; i!=0; i=i>>1)
    {
      if (nValue & i)
      {
        ++dwMaskSize;
      }
      else
      {
        rdwMaskSize = dwMaskSize;
        return true;
      }
      --dwMaxIndex;
    }
    i=0x80;
    ++pMaskArray;
  }
  
  while (dwMaxIndex)
  {
    nValue = *pMaskArray;
    
    if (!(nValue ^ VALUE_OF_WORD)) // VALUE_OF_WORD = 0xff - этот код быстрее (кос€ки оптимизатора)
    //if (nValue & VALUE_OF_WORD)  // VALUE_OF_WORD = 0xff
    {
      dwMaskSize += SIZE_OF_WORD;
      dwMaxIndex -= SIZE_OF_WORD;
    }
    else
    {
      for (; i!=0; i=i>>1)
      {
        if (nValue & i)
        {
          ++dwMaskSize;
        }
        else
        {
          rdwMaskSize = dwMaskSize;
          return true;
        }
        --dwMaxIndex;
      }
      i=0x80;
    }
  
    ++pMaskArray;
  }

  return false;
}

void KHeap::MarkUsedBlock(unsigned char* pMaskArray, unsigned long dwMaskSize, unsigned long dwStartIndex)
{
  pMaskArray = pMaskArray + dwStartIndex/SIZE_OF_WORD;

  register unsigned long nStartFirstIndex = (dwStartIndex - SIZE_OF_WORD*(dwStartIndex/SIZE_OF_WORD));
  register unsigned char nValue;
//??????????????

  if ((SIZE_OF_WORD-nStartFirstIndex) < dwMaskSize)
  {
    nValue = (VALUE_OF_WORD<<nStartFirstIndex);
    nValue = nValue>>nStartFirstIndex;
    dwMaskSize -= (SIZE_OF_WORD-nStartFirstIndex);
    *pMaskArray |= nValue;
    ++pMaskArray;
    nStartFirstIndex = 0;
  }
/*
  nValue = VALUE_OF_WORD;
  while (SIZE_OF_WORD <= dwMaskSize)
  {
    *pMaskArray = nValue;
    dwMaskSize -= SIZE_OF_WORD;
    ++pMaskArray;
  }
*/
  if (SIZE_OF_WORD <= dwMaskSize)
  {
    memset(pMaskArray, VALUE_OF_WORD, dwMaskSize/SIZE_OF_WORD);
    pMaskArray = pMaskArray + dwMaskSize/SIZE_OF_WORD;
    dwMaskSize = dwMaskSize % SIZE_OF_WORD;
  }

  if (dwMaskSize != 0)
  {
    nValue = (VALUE_OF_WORD<<nStartFirstIndex);
    nValue = nValue>>nStartFirstIndex;
    nStartFirstIndex += dwMaskSize;
    nValue = (nValue>>(SIZE_OF_WORD-nStartFirstIndex));
    nValue = nValue<<(SIZE_OF_WORD-nStartFirstIndex);
    *pMaskArray |= nValue;
  }

/*
  while (dwMaskSize)
  {
    if ((SIZE_OF_WORD-nStartFirstIndex) < dwMaskSize)
    {
      nValue = (VALUE_OF_WORD<<nStartFirstIndex);
      nValue = nValue>>nStartFirstIndex;
      
      dwMaskSize -= (SIZE_OF_WORD-nStartFirstIndex);
      nStartFirstIndex = 0;
    }
    else
    {
      nValue = (VALUE_OF_WORD<<nStartFirstIndex);
      nValue = nValue>>nStartFirstIndex;
      nStartFirstIndex += dwMaskSize;
      nValue = (nValue>>(SIZE_OF_WORD-nStartFirstIndex));
      nValue = nValue<<(SIZE_OF_WORD-nStartFirstIndex);
      
      dwMaskSize = 0;
    }

    *pMaskArray |= nValue;

    ++pMaskArray;
  }
*/
}

void KHeap::MarkFreeBlock(unsigned char* pMaskArray, unsigned long dwMaskSize, unsigned long dwStartIndex)
{
  pMaskArray = pMaskArray + dwStartIndex/SIZE_OF_WORD;

  register unsigned long nStartFirstIndex = (dwStartIndex - SIZE_OF_WORD*(dwStartIndex/SIZE_OF_WORD));
  register unsigned char nValue;
//????????????

  if ((SIZE_OF_WORD-nStartFirstIndex) < dwMaskSize)
  {
    nValue = (VALUE_OF_WORD<<nStartFirstIndex);
    nValue = nValue>>nStartFirstIndex;
    dwMaskSize -= (SIZE_OF_WORD-nStartFirstIndex);
    *pMaskArray &= ~nValue;
    ++pMaskArray;
    nStartFirstIndex = 0;
  }

/*
  while (SIZE_OF_WORD <= dwMaskSize)
  {
    *pMaskArray = 0;
    dwMaskSize -= SIZE_OF_WORD;
    ++pMaskArray;
  }
*/
  if (SIZE_OF_WORD <= dwMaskSize)
  {
    memset(pMaskArray, 0, dwMaskSize/SIZE_OF_WORD);
    pMaskArray = pMaskArray + dwMaskSize/SIZE_OF_WORD;
    dwMaskSize = dwMaskSize % SIZE_OF_WORD;
  }

  if (dwMaskSize != 0)
  {
    nValue = (VALUE_OF_WORD<<nStartFirstIndex);
    nValue = nValue>>nStartFirstIndex;
    nStartFirstIndex += dwMaskSize;
    nValue = (nValue>>(SIZE_OF_WORD-nStartFirstIndex));
    nValue = nValue<<(SIZE_OF_WORD-nStartFirstIndex);
    *pMaskArray &= ~nValue;
  }

/*
  while (dwMaskSize)
  {
    if ((SIZE_OF_WORD-nStartFirstIndex) < dwMaskSize)
    {
      nValue = (VALUE_OF_WORD<<nStartFirstIndex);
      nValue = nValue>>nStartFirstIndex;
      
      dwMaskSize -= (SIZE_OF_WORD-nStartFirstIndex);
      nStartFirstIndex = 0;
    }
    else
    {
      nValue = (VALUE_OF_WORD<<nStartFirstIndex);
      nValue = nValue>>nStartFirstIndex;
      nStartFirstIndex += dwMaskSize;
      nValue = (nValue>>(SIZE_OF_WORD-nStartFirstIndex));
      nValue = nValue<<(SIZE_OF_WORD-nStartFirstIndex);
      
      dwMaskSize = 0;
    }

    *pMaskArray &= ~nValue;

    ++pMaskArray;
  }
*/
}
#endif // _KCLASS_KHEAP_USE_SYSTEM_HEAP_

#pragma optimize( "", on )

/*
Re[2]: поиск в массиве         ќценить     
ќт:   одт   
ƒата:  12.03.02 18:10:03 
ќценка: 10 (1) 

«дравствуйте Willi, ¬ы писали: 

C>>ищетс€ максимально быстрый алгоритм поиска в массиве m-байт последовательность n-байт. 
C>>искома€ последовательность состоит из одного и того же символа. например 

C>>исходный массив 

C>>10 ae 81 55 aa 00 00 00 00 12 34 00 bf 00 

C>>ищем 3 подр€д сто€щих 00 

template <typename DATA, typename MATCH>
int findseries(DATA data, int size, MATCH match, int count)
{
  if(!data)
    return -1;
  if(size <= 0)
    return -1;
  if(count <= 0)
    return -1;

  int start, tested, finish, index;

  start = 0;
  test = 0;
  finish = count;
  index = finish - 1;

  // инвариант цикла:
  // data[start..tested) содержат match
  // data(index..finish) содержат match
  // data[0..start) не содержит искомой цепочки

  while(true)
  {
    if(data[index] != match)
    {
      start = index + 1;
      tested = finish;
      finish = start + count;

      if(finish > size)
        return -1;

      index = finish - 1;
    }
    else if(index > tested)
      --index;
    else
      return start;
  }
  return -1;
}

 

јлгоритм "прыгает" через count элементов (как бы нареза€ исходный массив на фрагменты), до тех пор, пока не наткнетс€ на совпадение. 
ќчевидно, что если data[s] != match и data[f-1] != match, то нет смысла провер€ть весь диапазон [s,f). 

»де€ алгоритма такова: 

ѕусть диапазон [0, s) не содержит искомой цепочки. 

ѕроверим, заполнен ли диапазон [s,f) искомым значением. 
xxxxxxxxxx..........
s        if

x - данные, подлежащие проверке
. - еще не проверенные данные

s - старта
f - финиш
i - индекс сканируемого элемента

 

Ќачнем с его хвоста 
xxxxxxxYYY.........
s     i   f

Y - совпадение

 

≈сли мы наткнулись на несовпадение, то сканировать далее нет смысла. 
ѕередвинем диапазон поиска вперед: 
------NYYYxxxxxxx...
       s  t     if

- - исключенные из рассмотрени€ данные
N - несовпадение

s - начало нового диапазона
t - конец ранее проверенных данных
f - конец нового диапазона
i - индекс сканируемого элемента

 

“о есть, будем провер€ть диапазон [t, f) 
поскольку [s, t) заведомо содержит искомое значение. 

ѕоиск заканчиваетс€ удачей, если i == t, 
то есть, [s, t) и [t, f) заполнены искомым. 
-------YYYYYYYYYY...
       s  t      f
          i

 

≈сли конец диапазона выходит за пределы массива - поиск завершен неудачей. 
-------YYYxxx
       s  t      f

template <typename DATA, typename MATCH>
unsigned long findseries(DATA data, unsigned long size, MATCH match, unsigned long count, bool& bRes)
{
  if(data == NULL)
    return 0;
  if(size == 0)
    return 0;
  if(count == 0)
    return 0;

  register unsigned long start, tested, finish, index;

  start = 0;
  tested = 0;
  finish = count;
  index = finish - 1;

  // инвариант цикла:
  // data[start..tested) содержат match
  // data(index..finish) содержат match
  // data[0..start) не содержит искомой цепочки

  while (true)
  {
    if (data[index] != match)
    {
      start = index + 1;
      tested = finish;
      finish = start + count;

      if (finish > size)
        break;

      index = finish - 1;
    }
    else 
    {
      if (index > tested)
      {
        --index;
      }
      else
      {
        bRes = true;
        break;
      }
    }
  }

  return start;
}

template <typename DATA>
unsigned long findseries(DATA* data, unsigned long size, DATA match, unsigned long count, bool& bRes)
{
  if(data == NULL)
    return 0;
  if(size == 0)
    return 0;
  if(count == 0)
    return 0;

  --count;

  register DATA* data_end_match = data + count;
  register DATA* data_test_match = data;
  register DATA* data_end_match_save = data_end_match + 1;
  register DATA* data_end = data + size;

  while (true)
  {
    if (*data_end_match != match)
    {
      data_test_match = data_end_match_save;
      data_end_match = data_end_match + 1 + count;

      if (data_end_match >= data_end)
        break;

      data_end_match_save = data_end_match + 1;
    }
    else
    {
      if (data_end_match == data_test_match)
      {
        bRes = true;
        break;
      }
      --data_end_match;
    }
  }

  return (data_end_match_save - count - 1 - data);
}


//================================================================// 

  
{$A+,B-,D+,E-,F-,G+,I+,L+,N+,O-,P-,Q+,R+,S+,T-,V-,X+}
{$M 16384,0,655360}
program BouerMur;
type
 Tstr=record
       l:byte;
       s:array[0..255] of char;
      end;
var
 s:string;
 s1:tstr absolute s;
 p:string;
 p1:tstr absolute p;
 d:array['A'..'Z'] of integer;
 i,j,k,m:integer;
 ch:char;
begin
 {Input}
 writeln('Enter String');
 readln(s);
 writeln('Enter SubString');
 readln(p);
 {Transform to UpCase}
 for i:=0 to s1.l do s1.s[i]:=UpCase(s1.s[i]);
 for i:=0 to p1.l do p1.s[i]:=UpCase(p1.s[i]);
 for ch:='A' to 'Z' do d[ch]:=p1.l;
 {Calculate Shifts}
 for i:=0 to p1.l-1 do
  d[p1.s[i]]:=p1.l-i;
 i:=p1.l;
 j:=p1.l;
 {Search}
 while (j>0)and(i<s1.l) do
  begin
   j:=p1.l;
   k:=i;
   while (j>0)and(s1.s[k-1]=p1.s[j-1]) do
    begin
     dec(k);
     dec(j);
    end;
   if j=0 then
    begin
     for m:=0 to p1.l-1 do
      writeln(' s= ',s1.s[k+m],' p= ',p1.s[m]);
     write(k);
    end;
   i:=i+d[s1.s[i-1]]
  end;
end.


{$A-,B-,D+,E-,F-,G+,I+,L+,N+,O-,P-,Q+,R+,S+,T-,V-,X+}
{$M 16384,0,655360}
program KMP;
type
 Tstr=record
       l:byte;
       s:array[0..254] of char;
      end;
var
 s:string;
 s1:tstr absolute s;
 p:string;
 p1:tstr absolute p;
 d:array[0..255] of integer;
 i,j,k:integer;
 ch:char;
begin
 writeln('Enter String');
 readln(s);
 writeln('Enter SubString');
 readln(p);
 {Transform to UpCase}
 for i:=0 to s1.l do s1.s[i]:=UpCase(s1.s[i]);
 for i:=0 to p1.l do p1.s[i]:=UpCase(p1.s[i]);
 j:=0;
 k:=-1;
 d[0]:=-1;
 while j<p1.l-1 do
  begin
   while (k>=0)and(p1.s[j]<>p1.s[k]) do k:=d[k];
   inc(j);
   inc(k);
   if p[j]=p[k] then d[j]:=d[k]
                else d[j]:=k;

  end;
 i:=0;
 j:=0;
 k:=0;
 while (j<p1.l)and(i<s1.l) do
  begin
   while(j>=0)and(s1.s[i]<>p1.s[j]) do
    j:=d[j];
   inc(i);
   inc(j);
  end;
 if j=p1.l then writeln('!',i-j+1);
 for k:=i-j to i-1 do
  writeln(' s= ',s1.s[k],' p= ',p1.s[k-i+j]);
end.
 
*/





