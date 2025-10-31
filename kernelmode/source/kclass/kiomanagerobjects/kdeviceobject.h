//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kdeviceobject.h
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

#ifndef _KERNEL_MODE_DEVICE_OBJECT_H_
 #define _KERNEL_MODE_DEVICE_OBJECT_H_

#include "../kbase.h"
#include "../ksmartpointer.h"
#include "../ksyncobjects/kinterlockedcounter.h"

#include "kdriverobject.h"
#include "krequesthandler.h"

#include <string>

using namespace std;

namespace kclass {

class KDeviceObject;
//******************************************************************//

class KDeviceObject : public KRequestHandler
{
  //
  // type definitions
  //
  public:

  //
  // methods
  //
  public:
                     KDeviceObject ();
   explicit          KDeviceObject (const PtrToKRequestDispatcher& dispatcher, PDEVICE_OBJECT pDeviceObject = NULL);
   explicit          KDeviceObject (const PtrToKRequestDispatcher& dispatcher, ULONG deviceExtensionSize = 0, DEVICE_TYPE deviceType = FILE_DEVICE_UNKNOWN, ULONG deviceCharacteristics = 0, bool bExclusive = false, PWSTR pwszDeviceName = NULL, PWSTR pwszSymLinkName = NULL);
                     KDeviceObject (const KDeviceObject& rKDeviceObject);
   virtual          ~KDeviceObject ();

   virtual  void*    systemObject () const; // for uniquely identifications????
   virtual  void     setSystemObject (const void* pObject); // for uniquely identifications????

            const wstring& c_getName () const { return m_strDeviceName; };
            wstring  getName () const { return m_strDeviceName; };
            void     getName (wstring& name) const { name += m_strDeviceName; };

            wstring  getLinkName () const { return m_strSymLinkName; };
            void     getLinkName (wstring& name) const { name += m_strSymLinkName; };
            
            void     swap_owning_system_object (KDeviceObject& device);

  protected:
            void     erase ();
            PDEVICE_OBJECT createDevice (ULONG deviceExtensionSize, DEVICE_TYPE deviceType, ULONG deviceCharacteristics, bool bExclusive);
            void     queryDeviceName (PDEVICE_OBJECT pDeviceObject);
                     
  private:
                     
  //
  // data
  //
  public:
  protected:
   PDEVICE_OBJECT       m_pDeviceObject;
   std::wstring         m_strDeviceName;
   std::wstring         m_strSymLinkName;
   //bool              m_bDeleteDeviceObject;
   KInterlockedCounter  m_bDeleteDeviceObject;

  private:

}; // KDeviceObject

} // namespace kclass

#endif //_KERNEL_MODE_DEVICE_OBJECT_H_



