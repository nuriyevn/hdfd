//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kinterlockedcounter.cpp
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

#include "kinterlockedcounter.h"

using namespace kclass;

KInterlockedCounter::KInterlockedCounter (LONG nStartValue)
{
  Exchange (nStartValue);
} // KInterlockedCounter

KInterlockedCounter::KInterlockedCounter (const KInterlockedCounter& right)
{
  new (this) KInterlockedCounter (right.m_nValue);
} // KInterlockedCounter

KInterlockedCounter::~KInterlockedCounter ()
{

} // ~KInterlockedCounter

LONG KInterlockedCounter::Value () const
{
  return m_nValue;
} // Value

KInterlockedCounter& KInterlockedCounter::operator= (const KInterlockedCounter& right)
{
  //if (this != &right)
  //{
  //  this->~KInterlockedCounter ();
  //  new (this) KInterlockedCounter (right.m_nValue);
  //}
  
  Exchange (right.m_nValue);
  
  return *this;
} // operator=

KInterlockedCounter& KInterlockedCounter::operator= (LONG nValue)
{
  //this->~KInterlockedCounter ();
  //new (this) KInterlockedCounter(nValue);
  Exchange (nValue);
  return *this;
} // operator=

KInterlockedCounter& KInterlockedCounter::operator++ ()
{
  Increment ();
  return *this;
} // operator++

KInterlockedCounter& KInterlockedCounter::operator-- ()
{
  Decrement ();
  return *this;
} // operator--

const KInterlockedCounter KInterlockedCounter::operator++ (int)
{
  KInterlockedCounter Old = *this;
  ++(*this);
  return Old;
} // operator++

const KInterlockedCounter KInterlockedCounter::operator-- (int)
{
  KInterlockedCounter Old = *this;
  --(*this);
  return Old;
} // operator--

bool KInterlockedCounter::operator== (const KInterlockedCounter& ValueComperand) const
{
  return (Value () == ValueComperand.Value ());
} // operator==

bool KInterlockedCounter::operator== (LONG nValueComperand) const
{
  return (Value () == nValueComperand);
} // operator==

bool KInterlockedCounter::operator== (int nValueComperand) const
{
  return operator== ((LONG) (nValueComperand));
} // operator==

bool KInterlockedCounter::operator!= (const KInterlockedCounter& ValueComperand) const
{
  return (Value () != ValueComperand.Value ());
} // operator!=

bool KInterlockedCounter::operator!= (LONG nValueComperand) const
{
  return (Value () !=  nValueComperand);
} // operator!=

bool KInterlockedCounter::operator!= (int nValueComperand) const
{
  return operator!= ((LONG) (nValueComperand));
} // operator==

LONG KInterlockedCounter::Increment ()
{
  return InterlockedIncrement (&m_nValue);
} // Increment

LONG KInterlockedCounter::Decrement ()
{
  return InterlockedDecrement (&m_nValue);
} // Decrement

LONG KInterlockedCounter::Exchange (LONG nValue)
{
  return InterlockedExchange (&m_nValue, nValue);
} // Exchange

LONG KInterlockedCounter::ExchangeAdd (LONG nValue)
{
  return InterlockedExchangeAdd (&m_nValue, nValue);
} // ExchangeAdd

LONG KInterlockedCounter::InterlockedAnd (LONG nValue)
{
#if (VER_PRODUCTBUILD >= 2600)
  return ::InterlockedAnd (&m_nValue, nValue);
#else
  return InterlockedAnd (static_cast <LONG volatile *> (&m_nValue), nValue);
#endif // #else (VER_PRODUCTBUILD < 2600)  
} // InterlockedAnd

LONG KInterlockedCounter::InterlockedOr (LONG nValue)
{
#if (VER_PRODUCTBUILD >= 2600)
  return ::InterlockedOr (&m_nValue, nValue);
#else
  return InterlockedOr (static_cast <LONG volatile *> (&m_nValue), nValue);
#endif // #else (VER_PRODUCTBUILD < 2600)  
} // InterlockedOr

bool KInterlockedCounter::CompareExchange (LONG nValueComperand, LONG nValueExchange)
{     
 #if (VER_PRODUCTBUILD <= 1381)
  if (InterlockedCompareExchange(static_cast <PVOID*> (&m_nValue), static_cast <PVOID> (nValueExchange), static_cast <PVOID> (nValueComperand)) == (PVOID)nValueComperand)
    return true;
 #endif // (VER_PRODUCTBUILD <= 1381)

 #if (VER_PRODUCTBUILD > 1381)
  if (InterlockedCompareExchange(&m_nValue, nValueExchange, nValueComperand) == nValueComperand)
    return true;
 #endif // (VER_PRODUCTBUILD > 1381)
  return false;
} // CompareExchange






