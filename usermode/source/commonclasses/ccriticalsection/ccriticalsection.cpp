//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ccriticalsection.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:11:57 2004
//  
// Revision History:
//  
////

#include "CCriticalSection.h"

CCriticalSection::CCriticalSection()
                : CSynchroObject()
{
  m_dwCurrentOwner = -1;
  m_dwLockCount = 0;
  InitializeCriticalSection(&m_Lock);
}

CCriticalSection::~CCriticalSection()
{
  DeleteCriticalSection(&m_Lock);
}

bool CCriticalSection::Lock(int nTimeout)
{
  DWORD dwCurrentThread = GetCurrentThreadId();

  if (m_dwCurrentOwner != dwCurrentThread)
  {
    EnterCriticalSection(&m_Lock);
    m_dwCurrentOwner = dwCurrentThread;
    m_dwLockCount = 1;
  }
  else
  {
    if (m_dwLockCount != 0xffffffff)
      ++m_dwLockCount;
  }
  
  return true;
}  

bool CCriticalSection::Wait(int nTimeout)
{
  return Lock(nTimeout);
}

bool CCriticalSection::UnLock()
{
  DWORD dwCurrentThread = GetCurrentThreadId();

  if (m_dwCurrentOwner == dwCurrentThread)
  {
    if (m_dwLockCount > 1)
    {
      --m_dwLockCount;
    }
    else
    {
      m_dwCurrentOwner = (DWORD)-1;
      m_dwLockCount = 0;
      LeaveCriticalSection(&m_Lock);
    }
  }

  return true;
}

void* CCriticalSection::GetSynchObject()
{
  return (void*)&m_Lock;
}





