//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kevent.h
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

#ifndef _KERNEL_MODE_EVENT_H_
 #define _KERNEL_MODE_EVENT_H_

#include "kdispatchobject.h"

namespace kclass {

class KEvent;
//**************************************************************************//

class KEvent : public KDispatchObject
{
  public:
            KEvent ();
            KEvent (IN EVENT_TYPE Type, IN bool bSignaled);
   explicit KEvent (IN PWSTR pwszName);
            KEvent (IN PWSTR pwszName, IN EVENT_TYPE Type, IN bool bSignaled);
   virtual ~KEvent ();

   virtual NTSTATUS UnLock(IN void* pUserContext = NULL);
   virtual void*    GetSyncObject();
   virtual bool     IsSignaled();

           bool     pulse (IN KPRIORITY Increment, IN bool bWait);
           bool     Set(IN KPRIORITY Increment, IN bool bWait);
           bool     Reset();
           bool     Clear();  // For better performance, use KeClearEvent
                              // unless the caller uses the value returned by
                              // KeResetEvent to determine what to do next.
           bool     GetState();

  private:
   KEvent(const KEvent&) {};
   KEvent& operator=(const KEvent& /*right*/) { return *this; };

  private:
   HANDLE           m_hEvent;
   PKEVENT          m_pLock;
};

} // namespace kclass

#endif //_KERNEL_MODE_EVENT_H_





