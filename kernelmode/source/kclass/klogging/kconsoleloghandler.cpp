//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kconsoleloghandler.cpp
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

#include "kconsoleloghandler.h"
#include "klogformatter.h"
#include "ksimplelogformatter.h"

#include <string>

using namespace kclass;
using namespace std;

KConsoleLogHandler::KConsoleLogHandler ()
                  : KLogHandler ()
{
  setFormatter (KLogFormatter::PtrToKLogFormatter (new KSimpleLogFormatter ()));
} // KConsoleLogHandler

KConsoleLogHandler::KConsoleLogHandler (KLogLevel level)
                  : KLogHandler (level)
{
  setFormatter (KLogFormatter::PtrToKLogFormatter (new KSimpleLogFormatter ()));
} // KConsoleLogHandler

KConsoleLogHandler::KConsoleLogHandler (KLogLevel level, const KLogFormatter::PtrToKLogFormatter& ptrFormatter)
                  : KLogHandler (level, ptrFormatter)
{

} // KConsoleLogHandler

KConsoleLogHandler::~KConsoleLogHandler ()
{

} // ~KConsoleLogHandler

void KConsoleLogHandler::publish (const PtrToKLogRecord& ptrRecord)
{
  kassert (true == IsValidSPtr (ptrRecord));
  if (true == isLoggable (ptrRecord))
  {
    KLogFormatter::PtrToKLogFormatter ptrFormatter = getFormatter ();
    
    std::string msg;
    if (true == IsValidSPtr (ptrFormatter))
      ptrFormatter->format (msg, ptrRecord);

    if (true == msg.empty ())
      DbgPrint ("%s", ptrRecord->getCStrMessage ());
    else
      DbgPrint ("%s", msg.c_str ());
  }
} // publish

bool KConsoleLogHandler::isDefer (const PtrToKLogRecord& ptrRecord)
{
  KLogFormatter::PtrToKLogFormatter ptrFormatter = getFormatter ();
  if (true == IsValidSPtr (ptrFormatter))
    return ptrFormatter->isDefer (ptrRecord);
  return false;
} // isDefer




