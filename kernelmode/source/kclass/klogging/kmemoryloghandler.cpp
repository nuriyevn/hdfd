//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kmemoryloghandler.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:55 2004
//  
// Revision History:
//  
////

#include "../ksyncobjects/klocker.h"
#include "kmemoryloghandler.h"

using namespace kclass;

KMemoryLogHandler::KMemoryLogHandler ()
                 : KLogHandler (), m_nMaxSize (1024), m_pNotifyEvent (NULL)
{

} // KMemoryLogHandler

KMemoryLogHandler::KMemoryLogHandler (KLogLevel level, int nMaxSize, KEvent* pNotifyEvent)
                 : KLogHandler (level), m_nMaxSize (1024), m_pNotifyEvent (pNotifyEvent)
{

} // KMemoryLogHandler

KMemoryLogHandler::~KMemoryLogHandler ()
{
  kassert (DISPATCH_LEVEL >= KeGetCurrentIrql());
  if (DISPATCH_LEVEL >= KeGetCurrentIrql())
  {
    KLocker locker (&m_SyncObject);
    m_Records.empty ();
  }
} // ~KMemoryLogHandler

void KMemoryLogHandler::publish (const PtrToKLogRecord& ptrRecord)
{
  kassert (true == IsValidSPtr (ptrRecord));
  if (true == isLoggable (ptrRecord))
    push (ptrRecord);
} // publish

bool KMemoryLogHandler::push (const PtrToKLogRecord& ptrToRecord)
{
  kassert (DISPATCH_LEVEL >= KeGetCurrentIrql());

  if (true == IsValidSPtr (ptrToRecord) && DISPATCH_LEVEL >= KeGetCurrentIrql())
  {
    KLocker locker (&m_SyncObject);
#pragma message (__WARNING__ "_fixup_ check for memoryloghandler push strategy")    
    //while (m_nMaxSize <= m_Records.size ())
    //  m_Records.pop ();
//DbgPrintMain (("\nKMemoryLogHandler::push (): m_nMaxSize = %u, m_Records.size () = %u", m_nMaxSize, m_Records.size ()));
    if (m_nMaxSize > m_Records.size ())
    {
      m_Records.push (ptrToRecord);
      if (NULL != m_pNotifyEvent)
        m_pNotifyEvent->Set (0, false);
//DbgPrintMain (("\nKMemoryLogHandler::push (): true"));
      return true;
    }
  }
DbgPrintMain (("\nKMemoryLogHandler::push (): false"));
  return false;
} // push

KMemoryLogHandler::PtrToKLogRecord KMemoryLogHandler::pop ()
{
  return get (true);
} // pop

KMemoryLogHandler::PtrToKLogRecord KMemoryLogHandler::get (bool bRemove)
{
  kassert (DISPATCH_LEVEL >= KeGetCurrentIrql());

  PtrToKLogRecord ptrToRecord;

  if (DISPATCH_LEVEL >= KeGetCurrentIrql())
  {
    KLocker locker (&m_SyncObject);
    if (false == m_Records.empty ())
    {
      ptrToRecord = m_Records.front ();
      if (true == bRemove)
        m_Records.pop ();
DbgPrintMain (("\nKMemoryLogHandler::get (): true"));
    }
  } // if (DISPATCH_LEVEL >= KeGetCurrentIrql())

  return ptrToRecord;
} // get

int KMemoryLogHandler::size ()
{
  kassert (DISPATCH_LEVEL >= KeGetCurrentIrql());
  
  int size = 0;
  
  if (DISPATCH_LEVEL >= KeGetCurrentIrql())
  {
    KLocker locker (&m_SyncObject);
    size = m_Records.size ();
  }
  
  return size;  
} // size

int KMemoryLogHandler::capacity ()
{
  return m_nMaxSize;
} // capacity




