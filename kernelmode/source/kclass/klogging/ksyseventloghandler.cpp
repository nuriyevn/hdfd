//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ksyseventloghandler.cpp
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

#include "ksyseventloghandler.h"
#include "klogformatter.h"
#include "ksimplelogformatter.h"
#include "../kiomanagerobjects/kdriver.h"

#include "ksyseventlog.h"

#pragma warning(push, 3)
#include <string>
#pragma warning(pop)

using namespace kclass;
using namespace std;

KSysEventLogHandler::KSysEventLogHandler ()
 : KLogHandler ()
{
  setFormatter (KLogFormatter::PtrToKLogFormatter (new KSimpleLogFormatter ()));
} // KSysEventLogHandler

KSysEventLogHandler::KSysEventLogHandler (KLogLevel level)
 : KLogHandler (level)
{
  setFormatter (KLogFormatter::PtrToKLogFormatter (new KSimpleLogFormatter ()));
} // KSysEventLogHandler

KSysEventLogHandler::KSysEventLogHandler (KLogLevel level, const KLogFormatter::PtrToKLogFormatter& ptrFormatter)
 : KLogHandler (level, ptrFormatter)
{

} // KSysEventLogHandler

KSysEventLogHandler::~KSysEventLogHandler ()
{

} // ~KSysEventLogHandler

void KSysEventLogHandler::publish (const PtrToKLogRecord& ptrRecord)
{
  kassert (true == IsValidSPtr (ptrRecord));
  if (true == isLoggable (ptrRecord))
  {
    KLogFormatter::PtrToKLogFormatter ptrFormatter = getFormatter ();
    
    std::string msg;
    if (true == IsValidSPtr (ptrFormatter))
      ptrFormatter->format (msg, ptrRecord);

    if (true == msg.empty ())
      ptrRecord->appendMessage (msg);

    int msgSize      = KSEV_ROUND_TO_ALIGN (msg.size () * sizeof (char), sizeof (ULONG));
    int logEntrySize = sizeof (IO_ERROR_LOG_PACKET) + msgSize;
    
    if (ERROR_LOG_MAXIMUM_SIZE <= logEntrySize)
    {
        msgSize      = KSEV_ROUND_TO_ALIGN (ERROR_LOG_MAXIMUM_SIZE - sizeof (IO_ERROR_LOG_PACKET) - sizeof (ULONG), sizeof (ULONG));
        logEntrySize = sizeof (IO_ERROR_LOG_PACKET) + msgSize;
    }    
    
    if (false == msg.empty () && ERROR_LOG_MAXIMUM_SIZE > logEntrySize)
    {
      PIO_ERROR_LOG_PACKET logEntry;
      void*                object = (true == IsValidSPtr (KDriver::Instance ())) ? KDriver::Instance ()->systemObject () : NULL;
      logEntry = static_cast <PIO_ERROR_LOG_PACKET> (IoAllocateErrorLogEntry (object, static_cast <UCHAR> (logEntrySize)));
      if (NULL != logEntry)
      {
        memset (logEntry, 0, logEntrySize);

        logEntry->DumpDataSize   = static_cast <USHORT> (msgSize);
        logEntry->SequenceNumber = ptrRecord->getSequence ();
        logEntry->ErrorCode      = KCLASS_INFORMATION;
        memcpy (logEntry->DumpData, msg.c_str (), msgSize);

        IoWriteErrorLogEntry (logEntry);
      }
    }
  }
} // publish

bool KSysEventLogHandler::isDefer (const PtrToKLogRecord& ptrRecord)
{
  KLogFormatter::PtrToKLogFormatter ptrFormatter = getFormatter ();
  if (true == IsValidSPtr (ptrFormatter))
    return ptrFormatter->isDefer (ptrRecord);
  return false;
} // isDefer




