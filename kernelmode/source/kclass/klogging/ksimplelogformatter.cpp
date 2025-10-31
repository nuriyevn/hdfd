//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ksimplelogformatter.cpp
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

#include "ksimplelogformatter.h"
#include "../kutils/ktime.h"

using namespace kclass;

KSimpleLogFormatter::KSimpleLogFormatter ()
                   : KLogFormatter ()
{

} // KSimpleLogFormatter

KSimpleLogFormatter::KSimpleLogFormatter (const KSimpleLogFormatter& right)
                   : KLogFormatter (right)
{

} // KSimpleLogFormatter

KSimpleLogFormatter::~KSimpleLogFormatter ()
{
DbgPrintMain(("\nKSimpleLogFormatter::~KSimpleLogFormatter ()\n"));
} // ~KSimpleLogFormatter

KSimpleLogFormatter& KSimpleLogFormatter::operator= (const KSimpleLogFormatter& right)
{
  if (this != &right)
  {
    this->~KSimpleLogFormatter ();
    new (this) KSimpleLogFormatter (right);
  }
  return *this;
} // operator=

void KSimpleLogFormatter::format (std::string& message, const PtrToKLogRecord& ptrRecord)
{
  kassert (PASSIVE_LEVEL >= KeGetCurrentIrql() && true == IsValidSPtr (ptrRecord));
  if (PASSIVE_LEVEL >= KeGetCurrentIrql() && true == IsValidSPtr (ptrRecord))
  {
    long        nSequence = ptrRecord->getSequence ();
    KTime       time (ptrRecord->getTime ());
    char        buf [128];
    int         nHour, nMin, nMSec;
    int         nYear, nMonth, nDay;

    time.getLocalTime (nHour, nMin, nMSec);
    time.getLocalDate (nYear, nMonth, nDay);
    
    sprintf (
             buf, 
             "\n[%u] %02u.%02u.%04u %02u:%02u:%05u : ", 
             (int) nSequence, 
             nDay, nMonth, nYear, 
             nHour, nMin, nMSec
            );
    message += buf;
    ptrRecord->appendMessage (message);

    if (true == IsValidSPtr (ptrRecord->getUserContext ()))
      ptrRecord->getUserContext ()->toString (message);
  } // if (PASSIVE_LEVEL >= KeGetCurrentIrql())
} // format

bool KSimpleLogFormatter::isDefer (const PtrToKLogRecord& /*ptrRecord*/)
{
  return (PASSIVE_LEVEL < KeGetCurrentIrql());
} // isDefer



