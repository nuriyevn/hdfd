//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kloghandler.cpp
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

#include "kloghandler.h"

using namespace kclass;

KLogHandler::KLogHandler ()
           : m_Level (All)
{

} // KLogHandler

KLogHandler::KLogHandler (KLogLevel level)
           : m_Level (level)
{

} // KLogHandler

KLogHandler::KLogHandler (KLogLevel level, const KLogFormatter::PtrToKLogFormatter& ptrFormatter)
           : m_Level (level), m_Formatter (ptrFormatter)
{

} // KLogHandler

KLogHandler::~KLogHandler ()
{
DbgPrintMain(("\nKLogHandler::~KLogHandler ()\n"));
} // ~KLogHandler

void KLogHandler::setLevel (const KLogLevel level)
{
  m_Level = level;
} // setLevel

KLogLevel KLogHandler::getLevel () const
{
  return m_Level;
} // getLevel

bool KLogHandler::setFormatter (const KLogFormatter::PtrToKLogFormatter& ptrFormatter)
{
  //
  // try2lock
  //
  if (false == m_Locker.CompareExchange (0, 1))
    return false;

  m_Formatter = ptrFormatter;
  
  //
  // unlock
  //
  m_Locker.Exchange (0);
  return true;
} // setFormatter

KLogFormatter::PtrToKLogFormatter KLogHandler::getFormatter () const
{
  return m_Formatter;
} // getFormatter

bool KLogHandler::isLoggable (const PtrToKLogRecord& ptrRecord) 
{
  KLogLevel level = getLevel ();
  if (false == IsValidSPtr (ptrRecord) || ptrRecord->getLevel () < level || level == Off) 
    return false;

//  Filter filter = getFilter();
//  if (filter == null) 
//    return true;
//
//  return filter.isLoggable(record);
  return true;
} // isLoggable




