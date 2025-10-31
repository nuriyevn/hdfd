//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kheap.h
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

#ifndef _KERNEL_MODE_HEAP_MANAGER_H_
 #define _KERNEL_MODE_HEAP_MANAGER_H_

#include "kconfig.h"

//
// Данный код можно использовать на IRQL <= DISPATCH_LEVEL,
//

//#define _USER_MODE_

#if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
#ifdef __cplusplus
extern "C" {
#endif

#ifdef _KCLASS_USE_IFS_DEF_
 #undef _KCLASS_USE_BOSSE_DEF_
 #include "ntifs.h"
#else
 #include "ntddk.h"
#endif // _KCLASS_USE_IFS_DEF_

#include <stddef.h>

#ifdef __cplusplus
} // extern "C"
#endif

#include "kassert.h"

#else
 #include <windows.h>
#endif //_USER_MODE_

namespace kclass {

class KHeap;
//**********************************************************************//

//#if !defined(_X86_)
// #error _X86_ platform required
//#endif

#define KH_BLOCK_ALLOCATION_GRANULARITY        (2*sizeof(size_t))  //0x00000008 // ptrdiff_t
#define KH_ROUND_TO_BLOCK_GRANULARITY(size)    \
         (((size_t)(size) + KH_BLOCK_ALLOCATION_GRANULARITY - 1) & ~(KH_BLOCK_ALLOCATION_GRANULARITY - 1))

#define KH_ROUND_TO_ALIGN(size, align)    \
         (((size_t)(size) + align - 1) & ~(align - 1))

#define KH_BLOCK_STATE_FREE          0x00000000
#define KH_BLOCK_STATE_IN_USE        0x00000001

#ifndef PAGE_SIZE
 #define PAGE_SIZE ((size_t)0x1000)
 #define ROUND_TO_PAGES(Size)  (((size_t)(Size) + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1))
#endif //PAGE_SIZE

#define _Alloc(size)  Alloc(size)

#pragma pack(push)
#pragma pack(1)

class KHeap
{
  public:
  #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
   void*    operator new(size_t size_of, size_t size);
   void     operator delete(void* p, size_t size);
   void*    operator new(size_t size_of, size_t size, POOL_TYPE PoolType);
   void     operator delete(void* p, size_t size, POOL_TYPE PoolType);
  #else
   void*    operator new(size_t size_of, size_t size);
   void     operator delete(void* p, size_t size);
  #endif //_USER_MODE_

                     KHeap();
   explicit          KHeap(KHeap *pPrevHeap);
   void              Destroy();

   void*             Alloc(unsigned long dwSize);
   bool              Free(void* p);

   void*             DebugAlloc (unsigned long dwSize);
   bool              DebugFree (void* p);
                     
   unsigned long     GetSizeSystemMemory();
   unsigned long     GetSizeUsageMemory();

   unsigned long     GetMaskSize();
   unsigned long     GetMask(void* pHeapsMap, unsigned long dwSizeMap);


  protected:
  ~KHeap();

  #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
   bool              Lock(PKIRQL pOldIrql);
   bool              UnLock(KIRQL OldIrql);
  #else             
   bool              Lock();
   bool              UnLock();
  #endif //_USER_MODE_

#ifndef _KCLASS_KHEAP_USE_SYSTEM_HEAP_
   inline bool       FindFreeBlockByBytes(unsigned long dwMaskSize, unsigned long& rdwIndex);
   inline bool       FindFreeBlock(unsigned long dwMaskSize, unsigned long& rdwIndex);
   inline bool       FindUsedBlock(unsigned long dwStartIndex, unsigned long& rdwMaskSize);

   static inline void MarkUsedBlock(unsigned char* pMaskArray, unsigned long dwMaskSize, unsigned long dwStartIndex);
   static inline void MarkFreeBlock(unsigned char* pMaskArray, unsigned long dwMaskSize, unsigned long dwStartIndex);
#endif  // _KCLASS_KHEAP_USE_SYSTEM_HEAP_

  private:
   KHeap(const KHeap&);
   KHeap& operator=(const KHeap& right);

  public:
#ifdef _DEBUG
   unsigned long     m_nAllocFnCount;
   unsigned long     m_nAllocFn2Count;
   unsigned long     m_nAllocFn3Count;
   unsigned long     m_nAllocFn4Count;
#endif //_DEBUG

  protected:
#ifndef _KCLASS_KHEAP_USE_SYSTEM_HEAP_
   KHeap*            m_pNextHeap;        // Следующая куча
   KHeap*            m_pPrevHeap;        // Предыдущая куча
   unsigned long     m_dwMaskSize;       // размер m_pMaskArray в битах
   unsigned long     m_dwSize;           // размер кучи m_pArray
   unsigned char*    m_pMaskArray;
   unsigned char*    m_pArray;
   unsigned long     m_dwFreeSpace;
   unsigned long     m_dwStartIndexFreeSpace;
#endif // _KCLASS_KHEAP_USE_SYSTEM_HEAP_

  #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
   POOL_TYPE         m_PoolType;
#ifndef _KCLASS_KHEAP_USE_SYSTEM_HEAP_
   KSPIN_LOCK        m_SpinLock;
   KEVENT            m_EventLock;
#endif // _KCLASS_KHEAP_USE_SYSTEM_HEAP_
  #else
   CRITICAL_SECTION  m_Lock;
  #endif //_USER_MODE_
};

#define SIZEOF_KHEAP      (KH_ROUND_TO_BLOCK_GRANULARITY(sizeof(KHeap)))

#pragma pack(pop)

} // namespace kclass

#endif //_KERNEL_MODE_HEAP_MANAGER_H_






