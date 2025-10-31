//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kspin.h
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

#ifndef _KERNEL_MODE_SPIN_H_
 #define _KERNEL_MODE_SPIN_H_

#include "ksyncobject.h"

namespace kclass {

class KSpin;
//**************************************************************************//

class KSpin : public KSyncObject
{
  public:
            KSpin();
   virtual ~KSpin();

   virtual NTSTATUS    Lock(PLARGE_INTEGER pTimeout = NULL, IN void* pUserContext = NULL);
   virtual NTSTATUS    UnLock(IN void* pUserContext = NULL);

   virtual NTSTATUS    Wait(PLARGE_INTEGER pTimeout = NULL, IN void* pUserContext = NULL);
   virtual void*       GetSyncObject();

   virtual bool        IsSignaled();

  private:
   KSpin(const KSpin&) {};
   KSpin& operator=(const KSpin& /*right*/) { return *this; };

  private:
   KSPIN_LOCK          m_Lock;
   PETHREAD            m_CurrentOwner;
   KIRQL               m_OldIrql;
   ULONG               m_dwLockCount;
};

} // namespace kclass

#endif //_KERNEL_MODE_SPIN_H_





