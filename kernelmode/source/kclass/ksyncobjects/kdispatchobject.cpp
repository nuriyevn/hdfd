//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kdispatchobject.cpp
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

using namespace kclass;

KDispatchObject::KDispatchObject ()
 : KSyncObject ()
{

}

KDispatchObject::~KDispatchObject ()
{

}

NTSTATUS KDispatchObject::Lock (PLARGE_INTEGER pTimeout, IN void* pUserContext)
{
  NTSTATUS                   NtStatus;
  void*                      pLock      = GetSyncObject ();
  PWAIT_DISPATCH_OBJECT_ONFO pWaitInfo  = (PWAIT_DISPATCH_OBJECT_ONFO) pUserContext;
  KIRQL                      kirql      = KeGetCurrentIrql();
  KWAIT_REASON               WaitReason = Executive; 
  KPROCESSOR_MODE            WaitMode   = KernelMode;
  BOOLEAN                    bAlertable = FALSE;

  if (kirql > DISPATCH_LEVEL || pLock == NULL)
    return STATUS_UNSUCCESSFUL;

  if (kirql != PASSIVE_LEVEL && pTimeout != NULL)
  {
    NtStatus = STATUS_UNSUCCESSFUL;
  }
  else
  {
    if (pWaitInfo != NULL)
    {
      WaitReason = pWaitInfo->m_WaitReason;
      WaitMode   = pWaitInfo->m_WaitMode;  
      bAlertable = (BOOLEAN)pWaitInfo->m_bAlertable;
    }

    NtStatus = KeWaitForSingleObject(pLock, WaitReason, WaitMode, bAlertable, pTimeout);
  }

  return NtStatus;
} // Lock

NTSTATUS KDispatchObject::Wait (PLARGE_INTEGER pTimeout, IN void* pUserContext)
{
  return Lock(pTimeout, pUserContext);
} // Wait
