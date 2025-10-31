//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ksyncnull.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:15:03 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_SYNC_NULL_H_
 #define _KERNEL_MODE_SYNC_NULL_H_

#include "ksyncobject.h"

namespace kclass {

class KSyncNull;
//**************************************************************************//

class KSyncNull : public KSyncObject
{
  public:
            KSyncNull();
   virtual ~KSyncNull();

   virtual NTSTATUS    Lock(PLARGE_INTEGER pTimeout = NULL, IN void* pUserContext = NULL);
   virtual NTSTATUS    UnLock(IN void* pUserContext = NULL);

   virtual NTSTATUS    Wait(PLARGE_INTEGER pTimeout = NULL, IN void* pUserContext = NULL);
   virtual void*       GetSyncObject();

   virtual bool        IsSignaled();

  private:
   KSyncNull(const KSyncNull&) {};
   KSyncNull& operator=(const KSyncNull& /*right*/) { return *this; };

  private:
};

} // namespace kclass

#endif //_KERNEL_MODE_SYNC_NULL_H_





