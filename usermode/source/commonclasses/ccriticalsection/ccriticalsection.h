//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ccriticalsection.h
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

#ifndef __CCRITICALSECTION_H
 #define __CCRITICALSECTION_H

//#ifndef STRICT
// #define STRICT
//#endif //STRICT

#include "../CSynchroObject/CSynchroObject.h"
#include <windows.h>

class CCriticalSection;
//**************************************************************************//

class CCriticalSection : public CSynchroObject
{
  public:
   CCriticalSection();
   virtual ~CCriticalSection();

   virtual bool        Lock(int nTimeout = INFINITE);
   virtual bool        UnLock();

   virtual bool        Wait(int nTimeout = INFINITE);

   virtual void*       GetSynchObject();

  private:
   CCriticalSection(CCriticalSection&);
   CCriticalSection& operator=(const CCriticalSection& right);

  private:
   CRITICAL_SECTION    m_Lock;
   DWORD               m_dwCurrentOwner;
   DWORD               m_dwLockCount;
};

#endif //__CCRITICALSECTION_H





