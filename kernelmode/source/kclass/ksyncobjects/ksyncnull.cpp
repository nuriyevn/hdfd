//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ksyncnull.cpp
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

#include "ksyncnull.h"

using namespace kclass;

KSyncNull::KSyncNull()
         : KSyncObject()
{

}

KSyncNull::~KSyncNull()
{

}

NTSTATUS KSyncNull::Lock(PLARGE_INTEGER pTimeout, IN void* pUserContext)
{
  return STATUS_SUCCESS;
}  

NTSTATUS KSyncNull::UnLock(IN void* pUserContext)
{
  return STATUS_SUCCESS;
}

NTSTATUS KSyncNull::Wait(PLARGE_INTEGER pTimeout, IN void* pUserContext)
{
  return Lock(pTimeout, pUserContext);
}

void* KSyncNull::GetSyncObject()
{
  return NULL;
}

bool KSyncNull::IsSignaled()
{
  return true;
}





