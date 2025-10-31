//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kobject.h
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

#ifndef _KERNEL_MODE_OBJECT_H_
 #define _KERNEL_MODE_OBJECT_H_

#include "kallocator.h"
#include "ksyncobjects/kinterlockedcounter.h"
#include "ksyncobjects/kspin.h"

namespace kclass {

class KObject;
//**********************************************************************//

class KObject
{
  public:
   KObject ();
   KObject (const KObject& rKObject);

           unsigned long GetReferenceCount ();
   virtual void          ReferenceObject ();
   virtual void          DereferenceObject ();

           NTSTATUS      Lock ();
           NTSTATUS      UnLock ();

   virtual int           hashCode () const;
   
           KObject&      operator=(const KObject& rKObject);

  protected:
   virtual ~KObject ();

  protected:
   KInterlockedCounter  m_ReferenceCount;
   mutable KSpin        m_SyncObject;
};

template <>
class alloc_new<KObject>
{
  public:
   static KObject* create (int count) 
   {
     KObject* object = NULL;
     
     if (1 == count)
       object = new KObject ();

     return object;
   } // create

   static KObject* create (int count, const KObject& orig) 
   {
     KObject* object = NULL;
     
     if (1 == count)
       object = new KObject (orig);

     return object;
   } // create

   static void destroy (KObject* object)
   {
     if (NULL != object)
       object->DereferenceObject ();
   } // destroy
}; // alloc_new<KObject>

} //namespace kclass

#endif //_KERNEL_MODE_OBJECT_H_





