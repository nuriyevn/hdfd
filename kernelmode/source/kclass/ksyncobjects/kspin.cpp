//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kspin.cpp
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

#include "kspin.h"

using namespace kclass;

KSpin::KSpin()
     : KSyncObject()
{
  m_CurrentOwner = NULL;
  m_dwLockCount = 0;
  KeInitializeSpinLock(&m_Lock);
}

KSpin::~KSpin()
{

}

NTSTATUS KSpin::Lock(PLARGE_INTEGER pTimeout, IN void* pUserContext)
{
  PETHREAD CurrentThread;
  KIRQL    OldIrql;

  if (KeGetCurrentIrql() > DISPATCH_LEVEL)
    return STATUS_UNSUCCESSFUL;

  CurrentThread = PsGetCurrentThread();

  if (m_CurrentOwner != CurrentThread)
  {
    KeAcquireSpinLock(&m_Lock, &OldIrql);
    m_OldIrql = OldIrql;
    m_CurrentOwner = CurrentThread;
    m_dwLockCount = 1;
  }
  else
  {
    if (m_dwLockCount != 0xffffffff)
      ++m_dwLockCount;
  }

  return STATUS_SUCCESS;
}  

NTSTATUS KSpin::UnLock(IN void* pUserContext)
{
  PETHREAD CurrentThread;

  if (KeGetCurrentIrql() != DISPATCH_LEVEL)
    return STATUS_UNSUCCESSFUL;

  CurrentThread = PsGetCurrentThread();

  if (m_CurrentOwner == CurrentThread)
  {
    if (m_dwLockCount > 1)
    {
      --m_dwLockCount;
    }
    else
    {
      m_CurrentOwner = NULL;
      m_dwLockCount = 0;
      KeReleaseSpinLock(&m_Lock, m_OldIrql);
    }
  }

  return STATUS_SUCCESS;
}

NTSTATUS KSpin::Wait(PLARGE_INTEGER pTimeout, IN void* pUserContext)
{
  return Lock(pTimeout, pUserContext);
}

void* KSpin::GetSyncObject()
{
  return static_cast <void*> (&m_Lock);
}

bool KSpin::IsSignaled()
{
  return (m_dwLockCount == 0);
}





