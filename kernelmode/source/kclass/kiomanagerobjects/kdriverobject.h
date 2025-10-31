//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kdriverobject.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:15:00 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_DRIVER_OBJECT_H_
 #define _KERNEL_MODE_DRIVER_OBJECT_H_

#include "../kbase.h"
#include "../kallocator.h"
#include "../ksmartpointer.h"
#include "krequestdispatcher.h"

#pragma warning(push, 3)
#include <string>
#pragma warning(pop)

using namespace std;


namespace kclass {

class KDriverObject;
//******************************************************************//

class KDriverObject : public KRequestDispatcher
{
  //
  // type definitions
  //
  public:
  //
  // methods
  //
  public:
                     KDriverObject (PDRIVER_OBJECT pDriverObject, PtrToKHandlerResolver& ptrHandlerResolver);
                     KDriverObject (const KDriverObject& rKDriverObject);

   virtual  void*    systemObject () const; // for uniquely identifications????

            const wstring& c_getName () const { return m_strDriverName; };
            wstring  getName () const { return m_strDriverName; };
            void     getName (wstring& name) const { name += m_strDriverName; };


   virtual  NTSTATUS onDriverEntry () = 0;
   virtual  void     onDriverUnload () = 0;

  protected:
                     KDriverObject ();
   virtual          ~KDriverObject ();

            void     queryDriverName (PDRIVER_OBJECT pDriverObject);

  private:

  //
  // data
  //
  public:
  protected:
   PDRIVER_OBJECT    m_pDriverObject; // into KDriverFilter used us hooked DriverObject 
   std::wstring      m_strDriverName;

  private:

}; // KDriverObject

template <>
class alloc_new<KDriverObject>
{
  public:
   static KDriverObject* create (int /*count*/) 
   {
     KDriverObject* object = NULL;
     
     //if (1 == count)
     //  object = new KDriverObject (NULL);

     return object;
   } // create

   static KDriverObject* create (int /*count*/, const KDriverObject& /*orig*/) 
   {
     KDriverObject* object = NULL;
     
     //if (1 == count)
     //  object = new KDriverObject (orig);

     return object;
   } // create

   static void destroy (KDriverObject* object)
   {
     if (NULL != object)
       object->destroy ();
   } // destroy
}; // alloc_new<KDriverObject>

} // namespace kclass

#endif //_KERNEL_MODE_DRIVER_OBJECT_H_



