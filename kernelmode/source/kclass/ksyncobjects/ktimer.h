//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ktimer.h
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

#ifndef _KERNEL_MODE_TIMER_H_
 #define _KERNEL_MODE_TIMER_H_

#include "kdispatchobject.h"

namespace kclass {

class KTimer;
//**************************************************************************//

class KTimer : public KDispatchObject
{
  public:
            KTimer();
   explicit KTimer(IN TIMER_TYPE Type);
   virtual ~KTimer();

   virtual  NTSTATUS UnLock(IN void* pUserContext = NULL);
   virtual  void*    GetSyncObject();
   virtual  bool     IsSignaled();

            bool     GetState();
   

            bool     Set(LARGE_INTEGER DueTime, PKDPC pDpc = NULL);
            bool     SetPeriodic(LARGE_INTEGER DueTime, long nPeriodmSec, PKDPC pDpc = NULL);
            bool     Cancel();

  private:
   KTimer(const KTimer&) {};
   KTimer& operator=(const KTimer& /*right*/) { return *this; };

  private:
   KTIMER   m_timer;
};

} // namespace kclass

#endif //_KERNEL_MODE_TIMER_H_





