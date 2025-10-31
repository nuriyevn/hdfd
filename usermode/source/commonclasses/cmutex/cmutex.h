//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     cmutex.h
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

#ifndef __CMUTEX_H
 #define __CMUTEX_H

#include "../CSynchroObject/CSynchroObject.h"
#include <windows.h>

class CMutex;
//**************************************************************************//

class CMutex : public CSynchroObject
{
  public:
   CMutex(bool bInitiallyOwn, char* pszName = NULL);
   virtual ~CMutex();

   virtual bool        Lock(int nTimeout = INFINITE);
   virtual bool        UnLock();

   virtual bool        Wait(int nTimeout = INFINITE);

   virtual void*       GetSynchObject();

  private:
   CMutex(CMutex&);
   CMutex& operator=(const CMutex& right);

  private:
   HANDLE              m_Lock;
};

#endif //__CMUTEX_H





