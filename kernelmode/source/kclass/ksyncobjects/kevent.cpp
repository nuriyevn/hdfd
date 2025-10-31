//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kevent.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:56 2004
//  
// Revision History:
//  
////

#include "kevent.h"

using namespace kclass;

KEvent::KEvent()
: KDispatchObject()
{
    m_hEvent = NULL;
    m_pLock = new KEVENT;
    if (m_pLock != NULL)
        KeInitializeEvent((PKEVENT)m_pLock, SynchronizationEvent, FALSE);
}

/*!
    \param Type      - тип события (NotificationEvent или SynchronizationEvent).
    \param bSignaled - начальное состояние.
*/
KEvent::KEvent(IN EVENT_TYPE Type, IN bool bSignaled)
: KDispatchObject()
{
    m_hEvent = NULL;
    m_pLock = new KEVENT;
    if (m_pLock != NULL)
        KeInitializeEvent (m_pLock, Type, (bSignaled == true) ? TRUE : FALSE);
}

/*!
    \param pwszName  - имя события.
*/
KEvent::KEvent (IN PWSTR pwszName)
: KDispatchObject()
{
    m_hEvent = NULL;

    UNICODE_STRING uniName;

    RtlInitUnicodeString(&uniName, pwszName);

    m_pLock = IoCreateSynchronizationEvent(&uniName, &m_hEvent);
}

/*!
    \param pwszName  - имя события.
    \param Type      - тип события (NotificationEvent или SynchronizationEvent).
    \param bSignaled - начальное состояние.
*/
KEvent::KEvent(IN PWSTR pwszName, IN EVENT_TYPE Type, IN bool bSignaled)
: KDispatchObject()
{
    m_hEvent = NULL;

    UNICODE_STRING uniName;

    RtlInitUnicodeString(&uniName, pwszName);

    if (Type == SynchronizationEvent)
        m_pLock = IoCreateSynchronizationEvent(&uniName, &m_hEvent);
    else
        m_pLock = IoCreateNotificationEvent(&uniName, &m_hEvent);

    if (bSignaled == true)
        Lock();
}

KEvent::~KEvent()
{
    if (m_hEvent != NULL)
    {
        ZwClose(m_hEvent);
        m_pLock = NULL;
    }

    if (NULL != m_pLock)
    {
        delete m_pLock;
        m_pLock = NULL;
    }
}

NTSTATUS KEvent::UnLock(IN void* pUserContext)
{
    return STATUS_SUCCESS;
}

void* KEvent::GetSyncObject ()
{
    return m_pLock;
} // GetSyncObject

/*!
    \return true если событие находится в состоянии Signaled, иначе false.
*/
bool KEvent::IsSignaled()
{
    return GetState();
}

bool KEvent::pulse (IN KPRIORITY Increment, IN bool bWait)
{
    KIRQL  kirql = KeGetCurrentIrql();

    if (kirql > DISPATCH_LEVEL || m_pLock == NULL)
        return false;

    if (bWait == true && kirql != PASSIVE_LEVEL)
        return false;

    KePulseEvent ((PKEVENT)m_pLock, Increment, (bWait == true) ? TRUE : FALSE);

    return true;    
} // pulse

/*!
    переводит событие в состояние Signaled.

    \param Increment - см. DDK.
    \param bWait     - см. DDK.

    \return true в случае успеха, иначе false.
*/
bool KEvent::Set(IN KPRIORITY Increment, IN bool bWait)
{
    KIRQL  kirql = KeGetCurrentIrql();

    if (kirql > DISPATCH_LEVEL || m_pLock == NULL)
        return false;

    if (bWait == true && kirql != PASSIVE_LEVEL)
        return false;

    //return (KeSetEvent((PKEVENT)m_pLock, Increment, bWait) != 0);
    KeSetEvent((PKEVENT)m_pLock, Increment, (bWait == true) ? TRUE : FALSE);

    return true;
}

/*!
    переводит событие в состояние Non-Signaled.

    \return true в случае успеха, иначе false.
*/
bool KEvent::Reset()
{
    if (KeGetCurrentIrql() > DISPATCH_LEVEL || m_pLock == NULL)
        return false;

    KeResetEvent((PKEVENT)m_pLock);

    return true;
}

/*!
    переводит событие в состояние Non-Signaled.

    \return true в случае успеха, иначе false.
*/
bool KEvent::Clear()
{
    if (KeGetCurrentIrql() > DISPATCH_LEVEL || m_pLock == NULL)
        return false;

    KeClearEvent((PKEVENT)m_pLock);

    return true;
}

/*!
    \return true если событие находится в состоянии Signaled, иначе false.
*/
bool KEvent::GetState()
{
    if (KeGetCurrentIrql() > DISPATCH_LEVEL || m_pLock == NULL)
        return false;

    return (KeReadStateEvent((PKEVENT)m_pLock) != 0);
}
