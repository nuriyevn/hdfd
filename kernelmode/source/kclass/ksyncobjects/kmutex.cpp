//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  Rumyantsev Serge
//  
// Module Name:
//  
//     kmutex.cpp
//  
// Abstract:
//    
// Author:
//  
//    Rumyantsev Serge (mailto: 2cb@smtp.ru) Tue Jan  6 10:16:31 2004
//  
// Revision History:
//  
////

#include "kmutex.h"

#ifndef _KCLASS_USE_IFS_DEF_
#ifdef __cplusplus
extern "C"
#endif
LONG KeReadStateMutant(IN PKMUTEX pMutext);
#endif // _KCLASS_USE_IFS_DEF_

using namespace kclass;

KMutex::KMutex ()
: KDispatchObject ()
{
    KeInitializeMutex (&m_mutex, 0);
}

KMutex::KMutex (IN ULONG nLevel)
: KDispatchObject ()
{
    KeInitializeMutex (&m_mutex, nLevel);
}

KMutex::~KMutex ()
{

}

NTSTATUS KMutex::UnLock (IN void* pUserContext)
{
    if (KeGetCurrentIrql() <= DISPATCH_LEVEL)
        return KeReleaseMutex (&m_mutex, FALSE);
    return STATUS_UNSUCCESSFUL;
}

void* KMutex::GetSyncObject ()
{
    return &m_mutex;
} // GetSyncObject

bool KMutex::IsSignaled()
{
    return GetState();
}

bool KMutex::GetState()
{
    if (KeGetCurrentIrql() > DISPATCH_LEVEL)
        return false;

    return (KeReadStateMutant (&m_mutex) != 0);
    //return (((PKMUTEX)m_pLock)->Header.SignalState == 1); 
}

NTSTATUS KMutex::release (bool wait)
{
    if (KeGetCurrentIrql() <= DISPATCH_LEVEL)
        return KeReleaseMutex (&m_mutex, (true == wait) ? TRUE : FALSE);
    return STATUS_UNSUCCESSFUL;
} // release
