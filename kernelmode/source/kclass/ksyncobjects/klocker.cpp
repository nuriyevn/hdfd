//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     klocker.cpp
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

#include "ksyncobject.h"
#include "klocker.h"

using namespace kclass;

KLocker::KLocker(IN KSyncObject* pSyncObject, IN bool bInitialLock, IN PLARGE_INTEGER pTimeout, IN void* pUserContext)
{
  m_bAcquired = false;
  m_pSyncObject = pSyncObject;
  if (bInitialLock == true)
    Lock(pTimeout, pUserContext);
}

KLocker::~KLocker()
{
  UnLock();
}


NTSTATUS KLocker::Lock(IN PLARGE_INTEGER pTimeout, IN void* pUserContext)
{
  NTSTATUS NtStatus = STATUS_UNSUCCESSFUL;

  if (m_pSyncObject != NULL)
    NtStatus = m_pSyncObject->Lock(pTimeout, pUserContext);

  m_bAcquired = (NT_SUCCESS(NtStatus) == TRUE);

  return NtStatus;

}

NTSTATUS KLocker::UnLock(IN void* pUserContext)
{
  NTSTATUS NtStatus = STATUS_UNSUCCESSFUL;

  if (m_pSyncObject != NULL)
    NtStatus = m_pSyncObject->UnLock(pUserContext);

  m_bAcquired = !(NT_SUCCESS(NtStatus) == TRUE);

  return NtStatus;
}





