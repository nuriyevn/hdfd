//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     cmultilocker.cpp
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

#include "../CSynchroObject/CSynchroObject.h"
#include "CMultiLocker.h"
#include <string.h>
#include <windows.h>

CMultiLocker::CMultiLocker(CSynchroObject* pSynchroObjects[], int nCount, bool bInitialLock)
{
  m_nCount = 0;
  m_ppSynchroObjectArray = NULL;
  m_pHandleArray = NULL;
  m_bLockedArray = NULL;

  if (pSynchroObjects == NULL || nCount <= 0)
    return;

  m_ppSynchroObjectArray = pSynchroObjects;
  m_nCount = nCount;

  m_pHandleArray = new HANDLE[m_nCount];
  if (m_pHandleArray == NULL)
  {
    m_nCount = 0;
    m_ppSynchroObjectArray = NULL;
    return;
  }

  m_bLockedArray = new bool[m_nCount];
  if (m_bLockedArray == NULL)
  {
    m_nCount = 0;
    m_ppSynchroObjectArray = NULL;
    delete[] m_pHandleArray;
    m_pHandleArray = NULL;
    return;
  }

  for (int i=0; i<m_nCount; ++i)
  {
    if (pSynchroObjects[i] != NULL)
      m_pHandleArray[i] = (HANDLE) pSynchroObjects[i]->GetSynchObject();
    else
      m_pHandleArray[i] = NULL;
    m_bLockedArray[i] = false;
  }

  if (bInitialLock == true)
    Lock();
}

CMultiLocker::~CMultiLocker()
{
  UnLock();
  if (m_pHandleArray != NULL)
    delete[] m_pHandleArray;
  m_pHandleArray = NULL;
  if (m_bLockedArray != NULL)
    delete[] m_bLockedArray;
  m_bLockedArray = NULL;
}

unsigned long CMultiLocker::Lock(bool bWaitForAll, int nTimeOut)
{
  DWORD dwResult = WAIT_FAILED;

  if (m_pHandleArray != NULL && m_bLockedArray != NULL)
  {
    dwResult = ::WaitForMultipleObjects(m_nCount, m_pHandleArray, (BOOL) bWaitForAll, (DWORD)nTimeOut);

    if (dwResult >= WAIT_OBJECT_0 && dwResult < (WAIT_OBJECT_0 + m_nCount))
    {
      if (bWaitForAll)
      {
        for (int i = 0; i < m_nCount; ++i)
           m_bLockedArray[i] = true;
      }
      else
      {
        if ((dwResult - WAIT_OBJECT_0) >= 0)
          m_bLockedArray[dwResult - WAIT_OBJECT_0] = true;
      }
    }
  }

  return dwResult;
}

bool CMultiLocker::UnLock()
{
  if (m_bLockedArray != NULL)
  {
    for (int i=0; i < m_nCount; ++i)
    {
      if (m_bLockedArray[i] == true && m_ppSynchroObjectArray[i] != NULL)
        m_bLockedArray[i] = !m_ppSynchroObjectArray[i]->UnLock();
    }
  }

  return true;
}

bool CMultiLocker::IsLocked(int nItem)
{
  bool bRes = false;

  if (m_bLockedArray != NULL && nItem <= m_nCount)
    bRes = m_bLockedArray[nItem];

  return bRes;
}





