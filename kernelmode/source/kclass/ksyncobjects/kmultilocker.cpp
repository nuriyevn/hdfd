//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kmultilocker.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:56 2004
//  
// Revision History:
//  
////

#include "kdispatchobject.h"
#include "kmultilocker.h"

using namespace kclass;

KMultiLocker::KMultiLocker(KDispatchObject* pSyncObjects[], ULONG nCount, bool bInitialLock)
{
  m_nCount = 0;
  m_ppSyncObjectArray = NULL;
  m_pObjectsArray = NULL;
  m_bLockedArray = NULL;
  m_pWaitBlockArray = NULL;
  m_bOpen = false;

  if (pSyncObjects == NULL || nCount == 0)
    return;

  m_ppSyncObjectArray = pSyncObjects;
  m_nCount = nCount;

  m_pObjectsArray = new void*[m_nCount];
  if (m_pObjectsArray == NULL)
  {
    m_nCount = 0;
    m_ppSyncObjectArray = NULL;
    return;
  }

  m_bLockedArray = new bool[m_nCount];
  if (m_bLockedArray == NULL)
  {
    m_nCount = 0;
    m_ppSyncObjectArray = NULL;
    delete[] m_pObjectsArray;
    m_pObjectsArray = NULL;
    return;
  }

  m_bOpen = true;
  for (ULONG i=0; i<m_nCount; ++i)
  {
    if (pSyncObjects[i] != NULL)
    {
      m_pObjectsArray[i] = static_cast <void*> (pSyncObjects[i]->GetSyncObject());
    }
    else
    {
      m_pObjectsArray[i] = NULL;
      m_bOpen = false;
    }
    m_bLockedArray[i] = false;

    DbgPrintMain(("\nm_pObjectsArray[i] = %08x\n", m_pObjectsArray[i]));
  }

  m_pWaitBlockArray = new KWAIT_BLOCK[m_nCount];
  if (m_pWaitBlockArray != NULL)
    memset(m_pWaitBlockArray, 0, m_nCount*sizeof(KWAIT_BLOCK));
  else
    m_bOpen = false;

  if (bInitialLock == true)
    Lock();
}

KMultiLocker::~KMultiLocker()
{
  UnLock();
  if (m_pObjectsArray != NULL)
    delete[] m_pObjectsArray;
  m_pObjectsArray = NULL;
  if (m_bLockedArray != NULL)
    delete[] m_bLockedArray;
  m_bLockedArray = NULL;
  if (m_pWaitBlockArray != NULL)
    delete[] m_pWaitBlockArray;
  m_pWaitBlockArray = NULL;
  m_bOpen = false;
}

NTSTATUS KMultiLocker::Lock(IN bool bWaitForAll, IN PLARGE_INTEGER pTimeout, IN PWAIT_DISPATCH_OBJECT_ONFO pWaitInfo)
{
  NTSTATUS         NtStatus = STATUS_UNSUCCESSFUL;
  KWAIT_REASON     WaitReason = Executive; 
  KPROCESSOR_MODE  WaitMode   = KernelMode;
  BOOLEAN          bAlertable = FALSE;
  KIRQL            kirql = KeGetCurrentIrql();

  if (
      kirql > DISPATCH_LEVEL ||
      m_bOpen == false
     )
    return STATUS_UNSUCCESSFUL;

  if (pWaitInfo != NULL)
  {
    WaitReason = pWaitInfo->m_WaitReason; 
    WaitMode   = pWaitInfo->m_WaitMode;   
    bAlertable = (BOOLEAN)pWaitInfo->m_bAlertable;
  }

  if (kirql != PASSIVE_LEVEL && pTimeout != NULL)
  {
    NtStatus = STATUS_UNSUCCESSFUL;
  }
  else
  {
    DbgPrintMain(("\nKeWaitForMultipleObjects(%08x, %08x, ..., %08x, %08x)\n", m_nCount, m_pObjectsArray, pTimeout, m_pWaitBlockArray));

    NtStatus = ::KeWaitForMultipleObjects(m_nCount,
                                          m_pObjectsArray,
                                          (bWaitForAll == true) ? WaitAll : WaitAny,
                                          WaitReason,
                                          WaitMode,
                                          bAlertable,
                                          pTimeout,
                                          m_pWaitBlockArray);
    
    if (NT_SUCCESS(NtStatus) == TRUE)
    {
      if (bWaitForAll)
      {
        for (ULONG i = 0; i < m_nCount; ++i)
          m_bLockedArray[i] = true;
      }
      else
      {
        m_bLockedArray[(ULONG)NtStatus] = true;
      }
    }
  }

  return NtStatus;
}

NTSTATUS KMultiLocker::UnLock(IN void* pUserContext)
{
  NTSTATUS NtStatus = STATUS_UNSUCCESSFUL;

  if (m_bLockedArray != NULL)
  {
    NtStatus = STATUS_SUCCESS;
    for (ULONG i=0; i < m_nCount; ++i)
    {
      if (m_bLockedArray[i] == true && m_ppSyncObjectArray[i] != NULL)
        m_bLockedArray[i] = (NT_SUCCESS(m_ppSyncObjectArray[i]->UnLock(NULL)) == TRUE);
    }
  }

  return NtStatus;
}

bool KMultiLocker::IsLocked(ULONG nItem)
{
  bool bRes = false;

  if (m_bLockedArray != NULL && nItem <= m_nCount)
    bRes = m_bLockedArray[nItem];

  return bRes;
}





