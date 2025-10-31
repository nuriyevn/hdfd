//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ktimer.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:57 2004
//  
// Revision History:
//  
////

#include "ktimer.h"

using namespace kclass;

KTimer::KTimer()
 : KDispatchObject()
{
  KeInitializeTimer (&m_timer);
}


KTimer::KTimer (IN TIMER_TYPE Type)
 : KDispatchObject ()
{
  KeInitializeTimerEx (&m_timer, Type);
}

KTimer::~KTimer()
{

}

NTSTATUS KTimer::UnLock (IN void* pUserContext)
{
  return STATUS_UNSUCCESSFUL;
}

void* KTimer::GetSyncObject ()
{
  return &m_timer;
} // GetSyncObject

bool KTimer::IsSignaled ()
{
  return GetState();
}

bool KTimer::GetState()
{
  if (KeGetCurrentIrql() > DISPATCH_LEVEL || m_pLock == NULL)
    return false;

  return (KeReadStateTimer((PKTIMER)m_pLock) == TRUE);
}

bool KTimer::Set(LARGE_INTEGER DueTime, PKDPC pDpc)
{
  if (KeGetCurrentIrql() > DISPATCH_LEVEL || m_pLock == NULL)
    return false;
  return (KeSetTimer((PKTIMER)m_pLock, DueTime, pDpc) == TRUE);
}

bool KTimer::SetPeriodic(LARGE_INTEGER DueTime, long nPeriodmSec, PKDPC pDpc)
{
  if (KeGetCurrentIrql() > DISPATCH_LEVEL || m_pLock == NULL)
    return false;
  return (KeSetTimerEx((PKTIMER)m_pLock, DueTime, (LONG)nPeriodmSec, pDpc) == TRUE);
}

bool KTimer::Cancel() 
{
  if (KeGetCurrentIrql() > DISPATCH_LEVEL || m_pLock == NULL)
    return false;

  return (KeCancelTimer((PKTIMER)m_pLock) == TRUE);
}





