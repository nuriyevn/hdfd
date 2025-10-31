//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kinterlockedcounter.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:15:03 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_INTERLOCKED_COUNTER_H_
 #define _KERNEL_MODE_INTERLOCKED_COUNTER_H_

#include "../kbase.h"

namespace kclass {

class KInterlockedCounter;
//********************************************************************//

class KInterlockedCounter
{
  public:
   explicit                  KInterlockedCounter (LONG nStartValue = 0);
   virtual                  ~KInterlockedCounter ();

   LONG                      Value() const;

   KInterlockedCounter&      operator= (const KInterlockedCounter& right);
   KInterlockedCounter&      operator= (LONG nValue);

   KInterlockedCounter&      operator++ ();
   const KInterlockedCounter operator++ (int);
   KInterlockedCounter&      operator-- ();
   const KInterlockedCounter operator-- (int);

   bool                      operator== (const KInterlockedCounter& ValueComperand) const;
   bool                      operator== (LONG nValueComperand) const;
   bool                      operator== (int nValueComperand) const;

   bool                      operator!= (const KInterlockedCounter& ValueComperand) const;
   bool                      operator!= (LONG nValueComperand) const;
   bool                      operator!= (int nValueComperand) const;

   LONG                      Increment ();
   LONG                      Decrement ();
   LONG                      Exchange (LONG nValue);
   LONG                      ExchangeAdd (LONG nValue);
   LONG                      InterlockedAnd (LONG nValue);
   LONG                      InterlockedOr (LONG nValue);
   
   bool                      CompareExchange (LONG nValueComperand, LONG nValueExchange);

 protected:
#if (VER_PRODUCTBUILD < 2600)
   LONG InterlockedAnd (IN OUT LONG volatile *Target, LONG Set)
   {
     LONG i;
     LONG j;

     j = *Target;
     do 
     {
       i = j;
       j = InterlockedCompareExchange((PLONG) (Target), i & Set, i);
     } 
     while (i != j);

     return j;
   } // InterlockedAnd

   LONG InterlockedOr (IN OUT LONG volatile *Target, IN LONG Set)
   {
     LONG i;
     LONG j;

     j = *Target;
     do 
     {
       i = j;
       j = InterlockedCompareExchange((PLONG) (Target), i | Set, i);
     } 
     while (i != j);

     return j;
   } // InterlockedOr
#endif //#if (VER_PRODUCTBUILD < 2600)

 private:
                             KInterlockedCounter (const KInterlockedCounter& right);

 protected:
   LONG     m_nValue;
};

inline bool operator== (LONG value, const KInterlockedCounter& ValueComperand)
{
  return (ValueComperand == value);
}

inline bool operator== (int value, const KInterlockedCounter& ValueComperand)
{
  return (ValueComperand == value);
}

} // namespace kclass

#endif //_KERNEL_MODE_INTERLOCKED_COUNTER_H_





