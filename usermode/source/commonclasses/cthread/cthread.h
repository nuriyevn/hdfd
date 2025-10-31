//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     cthread.h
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

#ifndef __CTHREAD_H
 #define __CTHREAD_H

#include "../CSynchroObject/CSynchroObject.h"
#include <windows.h>
#include <process.h>

class CThread;
//**************************************************************************//

typedef unsigned long (WINAPI *THREADPROC)(void*);

class CThread : public CSynchroObject
{
  public:
   CThread(THREADPROC pThreadProc, void* pUserContext = NULL);
   virtual ~CThread();

           bool        Create(DWORD dwCreateFlags = 0, DWORD dwStackSize = 0);
           bool        Destroy(bool bTerminate = false, int nTimeout = INFINITE, DWORD dwErrorReturnCode = -1);

           bool        Suspend();
           bool        Resume();

   virtual bool        Lock(int nTimeout = INFINITE);
   virtual bool        UnLock();

   virtual bool        Wait(int nTimeout = INFINITE);

   virtual void*       GetSynchObject();

           void        SetUserContext(void* pUserContext = NULL);

  private:
   CThread(CThread&);
   CThread& operator=(const CThread& right);

   static  DWORD WINAPI ThreadProc(CThread* _this);

  private:
   HANDLE              m_Lock;
   DWORD               m_dwThreadId;
   void*               m_pUserContext;
   THREADPROC          m_pThreadProc;
};

#endif //__CTHREAD_H





