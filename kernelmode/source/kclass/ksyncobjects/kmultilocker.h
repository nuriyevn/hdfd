//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kmultilocker.h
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

#ifndef _KERNEL_MODE_MULTI_LOCKER_H_
 #define _KERNEL_MODE_MULTI_LOCKER_H_

#include "../kbase.h"

namespace kclass {

class KMultiLocker;
class KDispatchObject;
//**************************************************************************//

class KMultiLocker
{
  public:
   KMultiLocker(KDispatchObject* pSyncObjects[], ULONG nCount, bool bInitialLock = false);
   virtual ~KMultiLocker();

   NTSTATUS Lock(IN bool bWaitForAll = false, IN PLARGE_INTEGER pTimeout = NULL, IN PWAIT_DISPATCH_OBJECT_ONFO pWaitInfo = NULL);
   NTSTATUS UnLock(IN void* pUserContext = NULL);
   bool     IsLocked(ULONG nItem);

  protected:

  private:
   KMultiLocker(KMultiLocker&) {};

  private:
   KDispatchObject** m_ppSyncObjectArray;
   ULONG            m_nCount;
   void**           m_pObjectsArray; 
   bool*            m_bLockedArray;
   KWAIT_BLOCK*     m_pWaitBlockArray;
   bool             m_bOpen;
};

} // namespace kclass

#endif //_KERNEL_MODE_MULTI_LOCKER_H_





