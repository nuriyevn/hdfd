//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ksmartpointer.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:58 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_SMART_POINTER_H_
 #define _KERNEL_MODE_SMART_POINTER_H_

#include "kallocator.h"

namespace kclass {

namespace ksptr {

template <
          class T, 
          class allocator
         > class KSmartPointer;
//******************************************************************//

//
// class KSmartPointer
//

struct tag_static_cast {};

class AtomicCounter
{
  public:
   AtomicCounter ()
   {
     Exchange (0);
   } // AtomicCounter
   
   explicit AtomicCounter (LONG nStartValue)
   {
     Exchange (nStartValue);
   } // AtomicCounter
   
   LONG Increment ()
   {
     return InterlockedIncrement (&m_nValue);
   } // Increment

   LONG Decrement ()
   {
     return InterlockedDecrement (&m_nValue);
   } // Decrement

   LONG Exchange (LONG nValue)
   {
     return InterlockedExchange (&m_nValue, nValue);
   } // Exchange
   
   LONG Value ()
   {
     return m_nValue;
   } // Value
   
  private: 
   AtomicCounter (const AtomicCounter& /*right*/) {};
   AtomicCounter operator= (const AtomicCounter& /*right*/) { return *this; };
  
  public:
   LONG     m_nValue;
}; // AtomicCounter

class enable_shared_from_this
{
  public:

    template<class T, class A> 
    KSmartPointer<T, A> shared_from_this ()
    {
      KSmartPointer<T, A> p(static_cast <T*> (this), &m_referenceCount);
      //BOOST_ASSERT(p.get() == this);
      return p;
    } // shared_from_this

    template<class T, class A> 
    KSmartPointer<T const, A> shared_from_this () const
    {
      KSmartPointer<T const, A> p(static_cast <T*> (this), &m_referenceCount);
      //BOOST_ASSERT(p.get() == this);
      return p;
    } // shared_from_this

  protected:

    enable_shared_from_this ()
    {
    }

    enable_shared_from_this (enable_shared_from_this const &)
    {
    }

    enable_shared_from_this & operator= (enable_shared_from_this const &)
    {
      return *this;
    }

    ~enable_shared_from_this ()
    {
    }

  public:
   ksptr::AtomicCounter    m_referenceCount;
}; // enable_shared_from_this

//template<class T> 
//inline ksptr::AtomicCounter* sp_enable_shared_from_this_counter (enable_shared_from_this* pe, T*)
//{
//  if (NULL != pe)
//    return &(pe->m_referenceCount);
//  return NULL;
//} // sp_enable_shared_from_this
//
//inline ksptr::AtomicCounter* sp_enable_shared_from_this_counter (void const volatile *, void const volatile *)
//{
//  return NULL;
//} // sp_enable_shared_from_this
//
//template<class T> 
//inline void sp_enable_shared_from_this_counter_free (enable_shared_from_this* pe, T*, ksptr::AtomicCounter*)
//{
//} // sp_enable_shared_from_this
//
//inline void sp_enable_shared_from_this_counter_free (void const volatile *, void const volatile *, ksptr::AtomicCounter* pCounter)
//{
//  if (NULL != pCounter)
//    delete pCounter;
//} // sp_enable_shared_from_this

inline ksptr::AtomicCounter* sp_enable_shared_from_this_counter (enable_shared_from_this* pe)
{
  if (NULL != pe)
    return &(pe->m_referenceCount);
  return NULL;
} // sp_enable_shared_from_this_counter

inline ksptr::AtomicCounter* sp_enable_shared_from_this_counter (void const volatile *)
{
  return new ksptr::AtomicCounter (0);
} // sp_enable_shared_from_this_counter

inline void sp_enable_shared_from_this_counter_free (enable_shared_from_this* /*pe*/, ksptr::AtomicCounter*)
{
} // sp_enable_shared_from_this_counter_free

inline void sp_enable_shared_from_this_counter_free (void const volatile *, ksptr::AtomicCounter* pCounter)
{
  if (NULL != pCounter)
    delete pCounter;
} // sp_enable_shared_from_this_counter_free


template <
          class T, 
          class allocator = alloc_new <T>
         >
class KSmartPointer
{
  //
  // type definitions
  //
  public:
  protected:
   typedef T* StoredType;    // the type of the m_pObject object
   typedef T* PointerType;   // type returned by operator->
   typedef T& ReferenceType; // type returned by operator*
   
  //
  // methods
  //
  public:
   KSmartPointer () 
    : m_pObject (NULL), m_pReferenceCount (NULL)
   {
     
   } // KSmartPointer
   
   explicit KSmartPointer (StoredType pObject) 
    : m_pObject (pObject), m_pReferenceCount (NULL)
   {
     if (NULL != pObject)
     {
       m_pReferenceCount = sp_enable_shared_from_this_counter (pObject);
       m_pReferenceCount->Increment ();  
       //sp_enable_shared_from_this (pObject, m_pReferenceCount);
     }  
   } // KSmartPointer

   template <class _Other, class _other_allocator>
   explicit KSmartPointer (_Other *pObject) 
    : m_pObject (pObject), m_pReferenceCount (NULL)
   {
     if (NULL != pObject)
     {
       m_pReferenceCount = sp_enable_shared_from_this_counter (pObject);
       m_pReferenceCount->Increment ();    
       //sp_enable_shared_from_this (pObject, m_pReferenceCount);
     }  
   } // KSmartPointer

   KSmartPointer (StoredType pObject, ksptr::AtomicCounter* pReferenceCount) 
    : m_pObject (pObject), m_pReferenceCount (pReferenceCount)
   {
     if (NULL == pObject)
       m_pReferenceCount = NULL;
       
     if (NULL != m_pReferenceCount)
       m_pReferenceCount->Increment ();
   } // KSmartPointer
                     
   KSmartPointer (const KSmartPointer <T, allocator>& rObject) 
    : m_pObject (rObject.Object ()), m_pReferenceCount (rObject.Counter ())
   {
     if (NULL != m_pReferenceCount)
       m_pReferenceCount->Increment ();
   } // KSmartPointer

   template <class _Other, class _other_allocator>
   KSmartPointer (const KSmartPointer <_Other, _other_allocator>& rObject) 
    : m_pObject (rObject.Object ()), m_pReferenceCount (rObject.Counter ())
   {   // construct by assuming pointer from _Right
     if (NULL != m_pReferenceCount)
       m_pReferenceCount->Increment ();
   } // KSmartPointer

   template <class _Other, class _other_allocator>
   KSmartPointer (const KSmartPointer <_Other, _other_allocator>& rObject, ksptr::tag_static_cast) 
    : m_pObject (static_cast <StoredType> (rObject.Object ())), m_pReferenceCount (rObject.Counter ())
   {   // construct by assuming pointer from _Right
     if (NULL != m_pReferenceCount)
       m_pReferenceCount->Increment ();
   } // KSmartPointer

   ~KSmartPointer ()
   {
     if (NULL != m_pReferenceCount)
     {
       if (0 == m_pReferenceCount->Decrement ())
       {
         if (NULL != m_pObject)
           allocator::destroy (m_pObject);
         //delete m_pReferenceCount;  
         sp_enable_shared_from_this_counter_free (m_pObject, m_pReferenceCount);
       }
     } // if (NULL != m_pReferenceCount)
     else
     {
       if (NULL != m_pObject)
         allocator::destroy (m_pObject);
     } // else if (NULL != m_pReferenceCount)
     
     m_pObject = NULL;
     m_pReferenceCount = NULL;
   } // ~KSmartPointer

   int hashCode () const
   {
     return ((UINT_PTR)(m_pObject) >> 3);
   } // hashCode
   
   bool IsValid () const
   {
     return (NULL != m_pObject);
   } // IsValid
   
   PointerType Object () const
   {
     return m_pObject;
   } // Object

   PointerType get () const
   {
     return m_pObject;
   } // get
   
   ksptr::AtomicCounter* Counter () const
   {
     return m_pReferenceCount;
   } // Counter
   
   void ReferenceObject () 
   {
     if (NULL != m_pReferenceCount)
       m_pReferenceCount->Increment ();
   } // ReferenceObject
   
   void DereferenceObject () 
   {
     if (NULL != m_pReferenceCount)
     {
       if (0 == m_pReferenceCount->Decrement ())
       {
         if (NULL != m_pObject)
           allocator::destroy (m_pObject);
         //delete m_pReferenceCount;  
         sp_enable_shared_from_this_counter_free (m_pObject, m_pReferenceCount);
         m_pObject = NULL;  
         m_pReferenceCount = NULL;
       }
     } // if (NULL != m_pReferenceCount)
     else
     {
       if (NULL != m_pObject)
         allocator::destroy (m_pObject);
       m_pObject = NULL;  
     } // else if (NULL != m_pReferenceCount)
   } // DereferenceObject
   
//   void SetObject (T* pObject)
//   {
//     if (NULL != m_pObject)
//       m_pObject->DereferenceObject ();
//     if (NULL != pObject)
//       pObject->ReferenceObject ();  
//     m_pObject = pObject;
//   } // SetObject
//   
//   void ResetObject (T* pObject)
//   {
//     SetObject (NULL);
//   } // ResetObject

   PointerType Release ()
   {
     if (NULL != m_pReferenceCount)
     {
       if (0 == m_pReferenceCount->Decrement ())
         //delete m_pReferenceCount;  
         sp_enable_shared_from_this_counter_free (m_pObject, m_pReferenceCount);
     } // if (NULL != m_pReferenceCount)
     
     PointerType pObject = m_pObject;

     m_pObject = NULL;
     m_pReferenceCount = NULL;

     return pObject;
   } // Release
   
   unsigned long GetReferenceCount ()
   {
     if (NULL != m_pReferenceCount)
       return m_pReferenceCount->Value ();
     return 0;  
   } // GetReferenceCount

   ReferenceType operator*() const
   {
     return *m_pObject;
   } // operator*
   
   PointerType operator->() const
   {
     return m_pObject;
   } // operator->

   template <class _Other, class _other_allocator>
   operator KSmartPointer <_Other, _other_allocator> () const
   {   // convert to compatible auto_ptr
     return (KSmartPointer <_Other, _other_allocator> (*this));
   } // operator ()

   template<class _Other, class _other_allocator>
   KSmartPointer <T, allocator>& operator= (const KSmartPointer <_Other, _other_allocator>& rObject) 
   {   // assign compatible _Right (assume pointer)
     //if (this != (static_cast <KSmartPointer<T, allocator>*>(&rObject))
     //if (m_pObject != rObject.Object ())
     if (static_cast <void*> (this) != static_cast <void*> (&rObject))
     {
       this->~KSmartPointer ();
       new (this) KSmartPointer (rObject);
     }
     return (*this);
   } // operator=

   template<class _Other>
   KSmartPointer <T, allocator>& operator= (_Other* pObject)
   {
     if (m_pObject != pObject)
     {
       this->~KSmartPointer ();
       new (this) KSmartPointer (pObject);
     }
     return *this;
   } // operator=

   bool operator> (const KSmartPointer <T, allocator>& rObject) const
   {
     return (m_pObject > rObject.m_pObject);
   } // operator>
   
   bool operator< (const KSmartPointer <T, allocator>& rObject) const
   {
     return (m_pObject < rObject.m_pObject);
   } // operator<
   
   bool operator>= (const KSmartPointer <T, allocator>& rObject) const
   {
     return (m_pObject >= rObject.m_pObject);
   } // operator>=

   bool operator<= (const KSmartPointer <T, allocator>& rObject) const
   {
     return (m_pObject <= rObject.m_pObject);
   } // operator<=
   
   bool operator== (const KSmartPointer <T, allocator>& rObject) const
   {
     return (m_pObject == rObject.m_pObject);
   } // operator==

   bool operator!= (const KSmartPointer <T, allocator>& rObject) const
   {
     return (m_pObject != rObject.m_pObject);
   } // operator!=

   KSmartPointer <T, allocator>& operator= (const KSmartPointer <T, allocator>& rObject)
   {
     if (this != &rObject)
     {
       this->~KSmartPointer ();
       new (this) KSmartPointer (rObject);
       //SetObject (rObject.m_pObject);
     }
     return *this;
   } // operator=

   KSmartPointer <T, allocator>& operator= (StoredType pObject)
   {
     if (m_pObject != pObject)
     {
       this->~KSmartPointer ();
       new (this) KSmartPointer (pObject);
       //SetObject (rObject.m_pObject);
     }
     return *this;
   } // operator=

  protected:
  private:

  //
  // data
  //
  public:
  protected:
   StoredType            m_pObject;
   ksptr::AtomicCounter* m_pReferenceCount;

  private:
}; // KSmartPointer

} // namespace ksptr

} // namespace kclass

#endif //_KERNEL_MODE_SMART_POINTER_H_




