//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     cthread.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:11:57 2004
//  
// Revision History:
//  
////

#include "CThread.h"

CThread::CThread(THREADPROC pThreadProc, void* pUserContext)
       : CSynchroObject()
{
  m_Lock = NULL;
  m_dwThreadId = 0;
  m_pUserContext = pUserContext;
  m_pThreadProc = pThreadProc;
}

CThread::~CThread()
{
  Destroy(true, 0);
}

bool CThread::Create(DWORD dwCreateFlags, DWORD dwStackSize)
{
  bool bRes = false;

  Destroy(true, 0);

  if (m_pThreadProc != NULL)
  {
    m_Lock = (HANDLE) _beginthreadex(NULL, dwStackSize, (unsigned int (__stdcall *)(void *))ThreadProc, this, dwCreateFlags, (unsigned int *)&m_dwThreadId); 
    if (m_Lock != (HANDLE)-1 && m_Lock != (HANDLE)0)
      bRes = true;
  }

  return bRes;
}

bool CThread::Destroy(bool bTerminate, int nTimeout, DWORD dwErrorReturnCode)
{
  bool bRes;

  if (m_Lock != NULL)
  {
    if ((bRes = Wait(nTimeout)) != true && bTerminate == true)
    {
      TerminateThread(m_Lock, dwErrorReturnCode);
      bRes = true;
    }

    if (bRes == true)
    {
      m_Lock = NULL;
      m_dwThreadId = 0;
//      m_pUserContext = NULL;
//      m_pThreadProc = NULL;
    }
  }
  else
  {
    bRes = true;
  }

  return bRes;
}

bool CThread::Suspend()
{
  if (m_Lock != (HANDLE)-1 && m_Lock != (HANDLE)0)
  {
    if (SuspendThread(m_Lock) != 0xffffffff)
      return true;
  }
  return false;
}

bool CThread::Resume()
{
  if (m_Lock != (HANDLE)-1 && m_Lock != (HANDLE)0)
  {
    if (ResumeThread(m_Lock) != 0xffffffff)
      return true;
  }
  return false;
}

bool CThread::Lock(int nTimeout)
{
  bool bRes = false;

  if (m_Lock != (HANDLE)-1 && m_Lock != (HANDLE)0)
  {
    if (::WaitForSingleObject(m_Lock, (DWORD)nTimeout) == WAIT_OBJECT_0)
      bRes = true;
  }
  else
  {
    bRes = true;
  }

  return bRes;
}  

bool CThread::UnLock()
{
  return true;
}

bool CThread::Wait(int nTimeout)
{
  return Lock(nTimeout);
}

void* CThread::GetSynchObject()
{
  return (void*)m_Lock;
}

void CThread::SetUserContext(void* pUserContext)
{
  m_pUserContext = pUserContext;
}

DWORD WINAPI CThread::ThreadProc(CThread* _this)
{
  DWORD dwRet = 0;
  if (_this != NULL)
  {
    if (_this->m_pThreadProc != NULL)
      dwRet = _this->m_pThreadProc(_this->m_pUserContext);
  }

  _endthreadex(dwRet);
  return 0;
}





