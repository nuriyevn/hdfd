//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ktime.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:15:04 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_TIME_
 #define _KERNEL_MODE_TIME_

#include "../kbase.h"
#include "../ksyncobjects/kspin.h"

namespace kclass {

class KTime;
//******************************************************************//
/*
  ост. от дел на 4 = 0 и ост от дел на 100 не 0 или ост от дел на 400 = 0

  System time is a count of 100-nanosecond intervals since January 1, 1601.

  mksec = (nanosec/100) / 1000;
  msec  = (nanosec/100) / 1000 / 1000;
  sec   = (nanosec/100) / 1000 / 1000 / 1000;

  min   = 60000     msec
  hour  = 3600000   msec
  day   = 86400000  msec
*/
 
class KTime 
{
  #define MINUTE                   60000     //msec
  #define HOUR                     3600000   //msec
  #define DAY                      86400000  //msec
  #define GREGORIAN_CUTOVER_YEAR   1582

  public:
            KTime();
   explicit KTime(const LARGE_INTEGER& rSystemTime);
            KTime(const KTime& orig);
   virtual ~KTime();

            void    setSystemTime(const LARGE_INTEGER& rSystemTime);
            void    getSystemTime(LARGE_INTEGER& rSystemTime);
            void    getUTCTime(int& nHour, int& nMin, int& nMSec);
            void    getLocalTime(int& nHour, int& nMin, int& nMSec);
            void    getUTCDate(int& nYear, int& nMonth, int& nDay);
            void    getLocalDate(int& nYear, int& nMonth, int& nDay);
                   
            bool    setOffsetToLocalTime(int nMSec);
            bool    setOffsetToLocalTime(int nHour, int nMin, int nMSec);
            void    getOffsetToLocalTime(int& nHour, int& nMin, int& nMSec);

    static  unsigned __int64 getSystemTime ();
   protected:      
            void    setOffsetToLocalTimeInside(__int64 nOffsetToLocalTime);
            __int64 getOffsetToLocalTime();

            void    getTime(__int64 nSystemTime, int& nHour, int& nMin, int& nMSec);
            void    getDate(__int64 nSystemTime, int& nYear, int& nMonth, int& nDay);

            bool    isLeapYear(int nYear);

  private:

  protected:
   __int64          m_nOffsetToLocalTime; // 100*nanosec intervals
   LARGE_INTEGER    m_SystemTime;         // 100*nanosec intervals
   KSpin            m_SyncObject;
}; // KTime

} // kclass
#endif //_KERNEL_MODE_TIME_





