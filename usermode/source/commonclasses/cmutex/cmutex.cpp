//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     cmutex.cpp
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

#include "CMutex.h"

CMutex::CMutex(bool bInitiallyOwn, char* pszName)
      : CSynchroObject()
{
  m_Lock = ::CreateMutex(NULL, bInitiallyOwn, pszName);
}

CMutex::~CMutex()
{
  if (m_Lock != NULL)
    CloseHandle(m_Lock);
  m_Lock = NULL;
}

bool CMutex::Lock(int nTimeout)
{
  if (::WaitForSingleObject(m_Lock, (DWORD)nTimeout) == WAIT_OBJECT_0)
    return true;
  return false;
}  

bool CMutex::UnLock()
{
  return (bool) ::ReleaseMutex(m_Lock);
}

bool CMutex::Wait(int nTimeout)
{
  return Lock(nTimeout);
}

void* CMutex::GetSynchObject()
{
  return (void*)m_Lock;
}





