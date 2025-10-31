//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     klogrecord.cpp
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

#include "klogrecord.h"

using namespace kclass;

LONG KLogRecord::m_nGlobalSequenceNumber = 0;

KLogRecord::KLogRecord ()
 : m_Level (Off)
{
  m_nSequenceNumber = InterlockedIncrement (&m_nGlobalSequenceNumber);
  KeQuerySystemTime (&m_SystemTime);
} // KLogRecord

KLogRecord::KLogRecord (KLogLevel level)
 : m_Level (level)
{
  m_nSequenceNumber = InterlockedIncrement (&m_nGlobalSequenceNumber);
  KeQuerySystemTime (&m_SystemTime);
} // KLogRecord

KLogRecord::KLogRecord (KLogLevel level, const std::string& message, const KLogContext::PtrToKLogContext& ptrUserContext)
 : m_Level (level), 
   m_Message (message), 
   m_ptrUserContext (ptrUserContext)
{
  m_nSequenceNumber = InterlockedIncrement (&m_nGlobalSequenceNumber);
  KeQuerySystemTime (&m_SystemTime);
} // KLogRecord

KLogRecord::KLogRecord (KLogLevel level, const char* pszMessage, const KLogContext::PtrToKLogContext& ptrUserContext)
 : m_Level (level), 
   m_Message (pszMessage), 
   m_ptrUserContext (ptrUserContext)
{
  m_nSequenceNumber = InterlockedIncrement (&m_nGlobalSequenceNumber);
  KeQuerySystemTime (&m_SystemTime);
} // KLogRecord

KLogRecord::KLogRecord (KLogLevel level, const wchar_t* pszMessage, const KLogContext::PtrToKLogContext& ptrUserContext)
 : m_Level (level), 
   m_ptrUserContext (ptrUserContext)
{
  m_nSequenceNumber = InterlockedIncrement (&m_nGlobalSequenceNumber);
  KeQuerySystemTime (&m_SystemTime);

  if (NULL != pszMessage)
  {
    for (int i=0; 0 != pszMessage[i]; ++i)
      m_Message += static_cast <char> (pszMessage[i]);
  }
} // KLogRecord


KLogRecord::KLogRecord (const KLogRecord& right)
 : m_Level (right.m_Level), 
   m_nSequenceNumber (right.m_nSequenceNumber), 
   m_Message (right.m_Message), 
   m_SystemTime (right.m_SystemTime), 
   m_ptrUserContext (right.m_ptrUserContext)
{

} // KLogRecord

KLogRecord::~KLogRecord ()
{

} // ~KLogRecord

KLogRecord& KLogRecord::operator= (const KLogRecord& right)
{
  if (this != &right)
  {
    this->~KLogRecord ();
    new (this) KLogRecord (right);
  }
  return *this;
} // operator=

KLogLevel KLogRecord::getLevel () const
{
  return m_Level;
} // getLevel

std::string KLogRecord::getMessage () const
{
  return m_Message;
} // getMessage

void KLogRecord::appendMessage (std::string& message) const
{
  if (false == m_Message.empty ())
    message += m_Message;
} // appendMessage

const char* KLogRecord::getCStrMessage () const
{
  return m_Message.c_str ();
} // getCStrMessage

LARGE_INTEGER KLogRecord::getTime () const
{
  return m_SystemTime;
} // getTime

long KLogRecord::getSequence () const
{
  return m_nSequenceNumber;
} // getSequence

KLogContext::PtrToKLogContext KLogRecord::getUserContext () const
{
  return m_ptrUserContext;
} // getUserContext




