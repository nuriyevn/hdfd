//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     cmultilocker.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:11:58 2004
//  
// Revision History:
//  
////

#ifndef __CMULTILOCKER_H
 #define __CMULTILOCKER_H

class CMultiLocker;
class CSynchroObject;
//**************************************************************************//

#ifndef INFINITE
 #define INFINITE 0xFFFFFFFF
#endif //INFINITE

class CMultiLocker
{
   typedef void* HANDLE;
  public:
   CMultiLocker(CSynchroObject* pSynchroObjects[], int nCount, bool bInitialLock = true);
   virtual ~CMultiLocker();

   unsigned long Lock(bool bWaitForAll = false, int nTimeOut = INFINITE);
   bool     UnLock();
   bool     IsLocked(int nItem);

  protected:

  private:
   CMultiLocker(CMultiLocker&);

  private:
   CSynchroObject** m_ppSynchroObjectArray;
   int              m_nCount;
   HANDLE*          m_pHandleArray; 
   bool*            m_bLockedArray;
};

#endif //__CMULTILOCKER_H





