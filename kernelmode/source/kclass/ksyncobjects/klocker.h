//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     klocker.h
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

#ifndef _KERNEL_MODE_LOCKER_H_
 #define _KERNEL_MODE_LOCKER_H_

#include "../kbase.h"

namespace kclass {

class KLocker;
class KSyncObject;
//**************************************************************************//

class KLocker
{
  public:
   KLocker(IN KSyncObject* pSyncObject, IN bool bInitialLock = true, IN PLARGE_INTEGER pTimeout = NULL, IN void* pUserContext = NULL);
   virtual ~KLocker();

   virtual NTSTATUS    Lock(IN PLARGE_INTEGER pTimeout = NULL, IN void* pUserContext = NULL);
   virtual NTSTATUS    UnLock(IN void* pUserContext = NULL);

  protected:

  private:
   KLocker(const KLocker&) {};
   KLocker& operator=(const KLocker& /*right*/) { return *this; };

  private:
   KSyncObject*   m_pSyncObject;
   bool           m_bAcquired;
};

} // namespace kclass

#endif //_KERNEL_MODE_LOCKER_H_





