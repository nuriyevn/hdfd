//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     cevent.cpp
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

#include "CEvent.h"

CEvent::CEvent(bool bInitiallyState, bool bManualReset, char* pszName)
      : CSynchroObject()
{
  m_Lock = ::CreateEventA(NULL, (BOOL)bManualReset, (BOOL)bInitiallyState, pszName);
}

CEvent::~CEvent()
{
  if (m_Lock != NULL)
    CloseHandle(m_Lock);
  m_Lock = NULL;
}

bool CEvent::Lock(int nTimeout)
{
  if (::WaitForSingleObject(m_Lock, (DWORD)nTimeout) == WAIT_OBJECT_0)
    return true;
  return false;
}  

bool CEvent::UnLock()
{
  return true;
}

bool CEvent::Wait(int nTimeout)
{
  return Lock(nTimeout);
}

bool CEvent::Set()
{
  return (::SetEvent(m_Lock) == TRUE);
}

bool CEvent::Reset()
{
  return (::ResetEvent(m_Lock) == TRUE);
}

void* CEvent::GetSynchObject()
{
  return (void*)m_Lock;
}





