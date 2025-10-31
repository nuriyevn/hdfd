//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     clocker.cpp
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
#include "CLocker.h"
#include <string.h>

CLocker::CLocker(CSynchroObject* pSynchroObject, bool bInitialLock)
{
  m_bAcquired = false;
  m_pSynchroObject = pSynchroObject;

  if (bInitialLock == true)
    Lock();
}

CLocker::~CLocker()
{
  UnLock();
}

bool CLocker::Lock(int nTimeout)
{
  if (m_pSynchroObject != NULL)
    m_bAcquired = m_pSynchroObject->Lock(nTimeout);
  return m_bAcquired;
}

bool CLocker::UnLock()
{
  if (m_pSynchroObject != NULL)
    m_bAcquired = !m_pSynchroObject->UnLock();
  return !m_bAcquired;
}





