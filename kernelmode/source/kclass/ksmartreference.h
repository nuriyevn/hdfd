//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ksmartreference.h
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

#ifndef _KERNEL_MODE_SMART_REFERENCE_H_
 #define _KERNEL_MODE_SMART_REFERENCE_H_

#include "ksmartpointer.h"

namespace kclass {

namespace ksptr {

template <
          class T, 
          class allocator
         > class KSmartReference;
//******************************************************************//

//
// class KSmartReference
//

template <
          class T, 
          class allocator = alloc_new <T>
         >
class KSmartReference : public KSmartPointer <T, allocator>
{
  //
  // type definitions
  //
  public:
  protected:
   typedef KSmartPointer<T, allocator>::StoredType StoredType;    // the type of the m_pObject object
   typedef KSmartPointer<T, allocator>::StoredType PointerType;   // type returned by operator->
   typedef KSmartPointer<T, allocator>::StoredType ReferenceType; // type returned by operator*

  //
  // methods
  //
  public:
   KSmartReference () : KSmartPointer <T, allocator> ()
   {
     
   } // KSmartReference
   
   explicit KSmartReference (StoredType pObject) : KSmartPointer <T, allocator> (pObject)
   {

   } // KSmartReference

   KSmartReference (StoredType pObject, ksptr::AtomicCounter* pReferenceCount) : KSmartPointer <T, allocator> (pObject, pReferenceCount)
   {

   } // KSmartReference
                     
   KSmartReference (const KSmartReference <T, allocator>& rObject) : KSmartPointer <T, allocator> (rObject)
   {

   } // KSmartReference

   KSmartReference (const KSmartPointer <T, allocator>& rObject) : KSmartPointer <T, allocator> (rObject)
   {

   } // KSmartReference

   template <class _Other, class _other_allocator>
   KSmartReference (const KSmartReference <_Other, _other_allocator>& rObject) : KSmartPointer <_Other, _other_allocator> (rObject)
   {   // construct by assuming pointer from _Right

   } // KSmartReference

   template <class _Other, class _other_allocator>
   KSmartReference (const KSmartPointer <_Other, _other_allocator>& rObject) : KSmartPointer <_Other, _other_allocator> (rObject)
   {   // construct by assuming pointer from _Right

   } // KSmartReference

   ~KSmartReference ()
   {
   
   } // ~KSmartReference

   int hashCode () const
   {
     if (NULL != m_pObject)
       m_pObject->hashCode ();
     return 0;
   } // hashCode
   
//   ReferenceType operator*() const
//   {
//     return *m_pObject;
//   } // operator*
//   
//   PointerType operator->() const
//   {
//     return m_pObject;
//   } // operator->

   template <class _Other, class _other_allocator>
   operator KSmartReference <_Other, _other_allocator> ()
   {   // convert to compatible auto_ptr
     return (KSmartReference <_Other, _other_allocator> (*this));
   } // operator ()

   template <class _Other, class _other_allocator>
   KSmartReference <T, allocator>& operator= (const KSmartReference <_Other, _other_allocator>& rObject)
   {   // assign compatible _Right (assume pointer)
     //if (this != (static_cast <KSmartPointer<T, allocator>*>(&rObject))
     //if (m_pObject != rObject.Object ())
     if (static_cast <void*> (this) != static_cast <void*> (&rObject))
     {
       this->~KSmartReference ();
       new (this) KSmartReference (rObject);
     }
     return (*this);
   } // operator=

   template <class _Other, class _other_allocator>
   KSmartReference <T, allocator>& operator= (const KSmartPointer <_Other, _other_allocator>& rObject)
   {   // assign compatible _Right (assume pointer)
     //if (this != static_cast <KSmartPointer<T, allocator>*> (&rObject))
     //if (m_pObject != rObject.Object ())
     if (static_cast <void*> (this) != static_cast <void*> (&rObject))
     {
       this->~KSmartReference ();
       new (this) KSmartReference (rObject);
     }
     return (*this);
   } // operator=

   template<class _Other>
   KSmartReference <T, allocator>& operator= (_Other* pObject)
   {
     if (m_pObject != pObject)
     {
       this->~KSmartReference ();
       new (this) KSmartReference (pObject);
     }
     return *this;
   } // operator=

   bool operator> (const KSmartReference <T, allocator>& rObject) const
   {
     return (*m_pObject > *(rObject.m_pObject));
   } // operator>
   
   bool operator< (const KSmartReference <T, allocator>& rObject) const
   {
     return (*m_pObject < *(rObject.m_pObject));
   } // operator<
   
   bool operator>= (const KSmartReference <T, allocator>& rObject) const
   {
     return (*m_pObject >= *(rObject.m_pObject));
   } // operator>=

   bool operator<= (const KSmartReference <T, allocator>& rObject) const
   {
     return (*m_pObject <= *(rObject.m_pObject));
   } // operator<=
   
   bool operator== (const KSmartReference <T, allocator>& rObject) const
   {
     return (*m_pObject == *(rObject.m_pObject));
   } // operator==

   bool operator!= (const KSmartReference <T, allocator>& rObject) const
   {
     return (*m_pObject != *(rObject.m_pObject));
   } // operator!=

   KSmartReference <T, allocator>& operator= (const KSmartReference <T, allocator>& rObject)
   {
     if (this != &rObject)
     {
       this->~KSmartReference ();
       new (this) KSmartReference (rObject);
     }
     return *this;
   } // operator=

   KSmartReference <T, allocator>& operator= (const KSmartPointer <T, allocator>& rObject)
   {
     if (this != &rObject)
     {
       this->~KSmartReference ();
       new (this) KSmartReference (rObject);
     }
     return *this;
   } // operator=

   KSmartReference <T, allocator>& operator= (StoredType pObject)
   {
     if (m_pObject != pObject)
     {
       this->~KSmartReference ();
       new (this) KSmartReference (pObject);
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
  private:
}; // KSmartReference

} // namespace ksptr

} //namespace kclass

#endif //_KERNEL_MODE_SMART_REFERENCE_H_




