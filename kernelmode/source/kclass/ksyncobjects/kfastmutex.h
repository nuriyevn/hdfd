//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kfastmutex.h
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

#ifndef _KERNEL_MODE_FAST_MUTEX_H_
 #define _KERNEL_MODE_FAST_MUTEX_H_

#include "ksyncobject.h"

namespace kclass {

class KFastMutex;
//**************************************************************************//

class KFastMutex : public KSyncObject
{
  public:
            KFastMutex();
   virtual ~KFastMutex();

   virtual NTSTATUS    Lock(PLARGE_INTEGER pTimeout = NULL, IN void* pUserContext = NULL);
   virtual NTSTATUS    UnLock(IN void* pUserContext = NULL);

   virtual NTSTATUS    Wait(PLARGE_INTEGER pTimeout = NULL, IN void* pUserContext = NULL);
   virtual void*       GetSyncObject();

   virtual bool        IsSignaled();

           bool        LockUnsafe();
           bool        UnLockUnsafe();
           bool        TryLock();

  private:
   KFastMutex(const KFastMutex&) {};
   KFastMutex& operator=(const KFastMutex& /*right*/) { return *this; };

  private:
   FAST_MUTEX          m_Lock;
   bool                m_bSignaled;
   PETHREAD            m_CurrentOwner;
   ULONG               m_dwLockCount;
};

} // namespace kclass

#endif //_KERNEL_MODE_FAST_MUTEX_H_





