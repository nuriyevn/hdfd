//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kfastmutex.cpp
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

#include "kfastmutex.h"

using namespace kclass;

KFastMutex::KFastMutex()
{
  ExInitializeFastMutex(&m_Lock);
  m_bSignaled = true;
  m_CurrentOwner = NULL;
  m_dwLockCount = 0;
}

KFastMutex::~KFastMutex()
{
  m_bSignaled = true;
}

NTSTATUS KFastMutex::Lock(PLARGE_INTEGER pTimeout, IN void* pUserContext)
{
  if (KeGetCurrentIrql() >= DISPATCH_LEVEL)
    return STATUS_UNSUCCESSFUL;

  PETHREAD CurrentThread = PsGetCurrentThread();

  if (m_CurrentOwner != CurrentThread)
  {
    ExAcquireFastMutex(&m_Lock);
    m_bSignaled = false;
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

NTSTATUS KFastMutex::UnLock(IN void* pUserContext)
{
  if (KeGetCurrentIrql() >= DISPATCH_LEVEL)
    return STATUS_UNSUCCESSFUL;

  PETHREAD CurrentThread = PsGetCurrentThread();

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
      ExReleaseFastMutex(&m_Lock);
      m_bSignaled = true;
    }
  }

  return STATUS_SUCCESS;
}

NTSTATUS KFastMutex::Wait(PLARGE_INTEGER pTimeout, IN void* pUserContext)
{
  return Lock(pTimeout, pUserContext);
}


void* KFastMutex::GetSyncObject()
{
  return &m_Lock;
}

bool KFastMutex::IsSignaled()
{
  return m_bSignaled;
}

bool KFastMutex::LockUnsafe()
{
  if (KeGetCurrentIrql() >= DISPATCH_LEVEL)
    return false;

  PETHREAD CurrentThread = PsGetCurrentThread();

  if (m_CurrentOwner != CurrentThread)
  {
    ExAcquireFastMutexUnsafe(&m_Lock);
    m_bSignaled = false;
    m_CurrentOwner = CurrentThread;
    m_dwLockCount = 1;
  }
  else
  {
    if (m_dwLockCount != 0xffffffff)
      ++m_dwLockCount;
  }

  return true;
}

bool KFastMutex::UnLockUnsafe()
{
  if (KeGetCurrentIrql() >= DISPATCH_LEVEL)
    return false;

  PETHREAD CurrentThread = PsGetCurrentThread();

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
      ExReleaseFastMutexUnsafe(&m_Lock);
      m_bSignaled = true;
    }
  }

  return true;
}

bool KFastMutex::TryLock()
{
  if (KeGetCurrentIrql() < DISPATCH_LEVEL)
  {
    PETHREAD CurrentThread = PsGetCurrentThread();

    if (m_CurrentOwner != CurrentThread)
    {
      if (ExTryToAcquireFastMutex(&m_Lock) == TRUE)
      {
        m_bSignaled = false;
        m_CurrentOwner = CurrentThread;
        m_dwLockCount = 1;
        return true;
      }
    }
    else
    {
      if (m_dwLockCount != 0xffffffff)
        ++m_dwLockCount;
    }
  }

  return false;
}





