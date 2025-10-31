//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     klogger.cpp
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

#include "klogger.h"

#include "ntstrsafe.h"

using namespace kclass;

KLogger::PtrToKLogger KLogger::m_GlobalLogger = KLogger::PtrToKLogger (NULL);
KFastMutex            KLogger::m_InstanceSyncObject;

KLogger::KLogger ()
       : m_Level (Off)
{

} // KLogger

KLogger::KLogger (KLogLevel level)
       : m_Level (level)
{

} // KLogger

KLogger::~KLogger ()
{
DbgPrintMain(("\nKLogger::~KLogger ()\n"));
  m_Handlers.clear ();
} // ~KLogger

void KLogger::setLevel (KLogLevel level)
{
  m_Level = level;
} // setLevel

KLogLevel KLogger::getLevel () const
{
  return m_Level;
} // getLevel

bool KLogger::log (const PtrToKLogRecord& ptrRecord)
{
  if (false == IsValidSPtr (ptrRecord) || ptrRecord->getLevel () < m_Level || m_Level == Off) 
    return false;

  //
  // try2lock
  //
//  if (false == m_HandlersLocker.CompareExchange (0, 1))
//    return false;

//  synchronized (this) {
//      if (filter != null && !filter.isLoggable(record)) {
//          return;
//      }
//  }
  for (Handlers::iterator i = m_Handlers.begin (); i != m_Handlers.end (); ++i)
  {
    if (true == IsValidSPtr ((*i)))
    {
      if (false == (*i)->isDefer (ptrRecord))
        (*i)->publish (ptrRecord);
      else
        deferredPublish ((*i), ptrRecord);
    }  
  }

  //
  // unlock
  //
//  m_HandlersLocker.Exchange (0);
  return true;
} // log

bool KLogger::log (const KLogLevel level, const char* pszMessage)
{
  return log (PtrToKLogRecord (new KLogRecord (level, pszMessage)));
} // log

bool KLogger::log (const KLogLevel level, const char* pszMessage, KLogContext::PtrToKLogContext& ptrUserContext)
{
  return log (PtrToKLogRecord (new KLogRecord (level, pszMessage, ptrUserContext)));
} // log

bool KLogger::log (const KLogLevel level, size_t buffer_size, const wchar_t* format, ...)
{
    bool     result      = false;
    
    if (0 == buffer_size)
        buffer_size = wcslen (format) * 5;
        
    wchar_t* buffer      = new wchar_t[buffer_size];
    
    if (NULL != buffer)
    {
        buffer[0] = 0;
        
        va_list    va;

        va_start (va, format);
        
        NTSTATUS status = ::RtlStringCchVPrintfW (buffer, buffer_size, format, va);

        va_end (va);
        
        if (STATUS_SUCCESS == status)
            result = log (PtrToKLogRecord (new KLogRecord (level, buffer)));
        
        delete[] buffer;
    }
    
    return result;
} // log

bool KLogger::log (const KLogLevel level, const wchar_t* pszMessage)
{
  return log (PtrToKLogRecord (new KLogRecord (level, pszMessage)));
} // log

bool KLogger::log (const KLogLevel level, const wchar_t* pszMessage, KLogContext::PtrToKLogContext& ptrUserContext)
{
  return log (PtrToKLogRecord (new KLogRecord (level, pszMessage, ptrUserContext)));
} // log


bool KLogger::addHandler (PtrToKLogHandler& ptrHandler)
{
  bool bRes = false;

  if (true == IsValidSPtr (ptrHandler))
  {
    //
    // try2lock
    //
    if (false == m_HandlersLocker.CompareExchange (0, 1))
      return bRes;

    m_Handlers.remove (ptrHandler); // remove previously added element
    m_Handlers.push_back (ptrHandler);

    //
    // unlock
    //
    m_HandlersLocker.Exchange (0);

    bRes = true;
  }

  return bRes;
} // addHandler

bool KLogger::removeHandler (PtrToKLogHandler& ptrHandler)
{
  //
  // try2lock
  //
  if (false == m_HandlersLocker.CompareExchange (0, 1))
    return false;

  m_Handlers.remove (ptrHandler);

  //
  // unlock
  //
  m_HandlersLocker.Exchange (0);
  return true;
} // removeHandler

bool KLogger::removeAllHandlers ()
{
  //
  // try2lock
  //
  if (false == m_HandlersLocker.CompareExchange (0, 1))
    return false;

  m_Handlers.clear ();

  //
  // unlock
  //
  m_HandlersLocker.Exchange (0);
  return true;
} // removeAllHandlers

void KLogger::deferredPublish (PtrToKLogHandler& ptrHandler, const PtrToKLogRecord& ptrRecord)
{
  PublishWorkItem* pWorkItem = new PublishWorkItem (DeferredPublish, PtrToDeferredPublishInfo (new DeferredPublishInfo (ptrHandler, ptrRecord)));
  if (NULL != pWorkItem)
  {
    if (true != pWorkItem->queue ())
      delete pWorkItem;
  } // if (NULL != pWorkItem)
} // deferredPublish

void KLogger::DeferredPublish (PtrToDeferredPublishInfo& ptrInfo)
{
  if (true == IsValidSPtr (ptrInfo))
    ptrInfo->m_ptrHandler->publish (ptrInfo->m_ptrRecord);
} // DeferredPublish



