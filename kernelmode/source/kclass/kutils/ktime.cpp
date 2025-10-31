//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ktime.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:57 2004
//  
// Revision History:
//  
////

#include "ktime.h"
#include "../ksyncobjects/klocker.h"

using namespace kclass;

KTime::KTime()
{
  KeQuerySystemTime(&m_SystemTime);
  m_nOffsetToLocalTime = 0;
}

KTime::KTime(const LARGE_INTEGER& rSystemTime)
{
  m_SystemTime.QuadPart = rSystemTime.QuadPart;
  m_nOffsetToLocalTime = 0;
}

KTime::KTime(const KTime& orig)
{
  m_SystemTime.QuadPart = orig.m_SystemTime.QuadPart;
  m_nOffsetToLocalTime = orig.m_nOffsetToLocalTime;
}

KTime::~KTime()
{

}

unsigned __int64 KTime::getSystemTime ()
{
  LARGE_INTEGER systemTime;
  KeQuerySystemTime (&systemTime);

  return systemTime.QuadPart;
} // getSystemTime

void KTime::setSystemTime(const LARGE_INTEGER& rSystemTime)
{
  KLocker locker(&m_SyncObject);

  m_SystemTime.QuadPart = rSystemTime.QuadPart;
}

void KTime::getSystemTime(LARGE_INTEGER& rSystemTime)
{
  KLocker locker(&m_SyncObject);

  rSystemTime.QuadPart = m_SystemTime.QuadPart;
}

void KTime::getUTCTime(int& nHour, int& nMin, int& nMSec)
{
  KLocker locker(&m_SyncObject);

  getTime(m_SystemTime.QuadPart, nHour, nMin, nMSec);
}

void KTime::getLocalTime(int& nHour, int& nMin, int& nMSec)
{
  KLocker locker(&m_SyncObject);

  getTime(m_SystemTime.QuadPart + m_nOffsetToLocalTime, nHour, nMin, nMSec);
}

void KTime::getUTCDate(int& nYear, int& nMonth, int& nDay)
{
  KLocker locker(&m_SyncObject);

  getDate(m_SystemTime.QuadPart, nYear, nMonth, nDay);
}

void KTime::getLocalDate(int& nYear, int& nMonth, int& nDay)
{
  KLocker locker(&m_SyncObject);

  getDate(m_SystemTime.QuadPart + m_nOffsetToLocalTime, nYear, nMonth, nDay);
}

void KTime::getTime(__int64 nSystemTime, int& nHour, int& nMin, int& nMSec)
{
  __int64 nTmp;

  nSystemTime = nSystemTime / 10 / 1000; // nTime into msec
  nSystemTime = nSystemTime % DAY;       // 
  nTmp = (nSystemTime / HOUR);
  nHour = (int) nTmp;
  nTmp = (nSystemTime % HOUR) / MINUTE;
  nMin = (int) nTmp;
  nTmp = (nSystemTime % HOUR) % MINUTE;
  nMSec = (int) nTmp;
}

void KTime::getDate(__int64 nSystemTime, int& nYear, int& nMonth, int& nDay)
{
  int     i;
  __int64 nDays;
  int     nDaysOfMonth[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

  nSystemTime = nSystemTime / 10 / 1000; // nTime into msec
  nDays = 1 + (nSystemTime / DAY);       // 

  for (i=1601; ; ++i)
  {
    if (isLeapYear(i))
    {
      if (nDays>366)
        nDays -= 366;
      else
        break;
    }
    else
    {
      if (nDays>365)
        nDays -= 365;
      else
        break;
    }
  }

  nYear = i;

  if (isLeapYear(nYear))
    nDaysOfMonth[1]++;    

  for (i=0; i<12; ++i)
  {
    if (nDays <= nDaysOfMonth[i])
      break;
    nDays -= nDaysOfMonth[i];
  }

  nMonth = i+1;
  nDay = (int)nDays;
}

bool KTime::setOffsetToLocalTime(int nMSec)
{
  if (nMSec > DAY || nMSec < -DAY)
    return false;

  __int64 nOffsetToLocalTime = nMSec;

  nOffsetToLocalTime = (nOffsetToLocalTime * 10 * 1000);

  setOffsetToLocalTimeInside(nOffsetToLocalTime);

  return true;
}

bool KTime::setOffsetToLocalTime(int nHour, int nMin, int nMSec)
{
  __int64 nOffsetToLocalTime = 0;
  __int64 nTmp;

  if (
      (nHour > 12 || nHour < -12) ||
      (nMin > 60 || nMin < -60) ||
      (nMSec > MINUTE || nMSec < -MINUTE)
     )
    return false;

  nTmp = nMSec;
  nOffsetToLocalTime = nOffsetToLocalTime + (nMSec * 10 * 1000);
  nTmp = nMin;
  nOffsetToLocalTime = nOffsetToLocalTime + (MINUTE * nTmp * 10 * 1000);
  nTmp = nHour;
  nOffsetToLocalTime = nOffsetToLocalTime + (HOUR * nTmp * 10 * 1000);

  setOffsetToLocalTimeInside(nOffsetToLocalTime);

  return true;
}

void KTime::setOffsetToLocalTimeInside(__int64 nOffsetToLocalTime)
{
  KLocker locker(&m_SyncObject);

  m_nOffsetToLocalTime = nOffsetToLocalTime;
}

void KTime::getOffsetToLocalTime(int& nHour, int& nMin, int& nMSec)
{
  __int64 nSystemTime = getOffsetToLocalTime();

  nSystemTime = nSystemTime / 10 / 1000; // nTime into msec
  nHour = (int) (nSystemTime / HOUR);
  nMin = (int) ((nSystemTime % HOUR) / MINUTE);
  nMSec = (int) ((nSystemTime % HOUR) % MINUTE);
}

__int64 KTime::getOffsetToLocalTime()
{
  return m_nOffsetToLocalTime;
}

bool KTime::isLeapYear(int nYear)
{
  return nYear >= GREGORIAN_CUTOVER_YEAR ?
                  ((nYear%4 == 0) && ((nYear%100 != 0) || (nYear%400 == 0))) : // Gregorian
                  (nYear%4 == 0);                                              // Julian
}





