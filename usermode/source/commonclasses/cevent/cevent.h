//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     cevent.h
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

#ifndef __CEVENT_H
 #define __CEVENT_H

#include "../CSynchroObject/CSynchroObject.h"
#include <windows.h>

class CEvent;
//**************************************************************************//

class CEvent : public CSynchroObject
{
  public:
   CEvent(bool bInitiallyState = false, bool bManualReset = false, char* pszName = NULL);
   virtual ~CEvent();

   virtual bool        Lock(int nTimeout = INFINITE);
   virtual bool        UnLock();

   virtual bool        Wait(int nTimeout = INFINITE);

   virtual void*       GetSynchObject();

           bool        Set();
           bool        Reset();


  private:
   CEvent(CEvent&);
   CEvent& operator=(const CEvent& right);

  private:
   HANDLE              m_Lock;
};

#endif //__CEVENT_H





