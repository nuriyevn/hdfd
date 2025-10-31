//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     clocker.h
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

#ifndef __LOCKER_H
 #define __LOCKER_H

class CLocker;
class CSynchroObject;
//**************************************************************************//

#ifndef INFINITE
 #define INFINITE 0xFFFFFFFF
#endif //INFINITE

class CLocker
{
  public:
   CLocker(CSynchroObject* pSynchroObject, bool bInitialLock = true);
   virtual ~CLocker();

   bool     Lock(int nTimeout = INFINITE);
   bool     UnLock();

  protected:

  private:
   CLocker(CLocker&);

  private:
   CSynchroObject* m_pSynchroObject;
   bool            m_bAcquired;
};

#endif //__LOCKER_H





