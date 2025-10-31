//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ksyncobject.cpp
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

using namespace kclass;

KSyncObject::KSyncObject()
{

}

KSyncObject::~KSyncObject()
{

}


NTSTATUS KSyncObject::Wait(PLARGE_INTEGER pTimeout, IN void* pUserContext)
{
  return STATUS_UNSUCCESSFUL;
}





