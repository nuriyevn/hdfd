//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     diskguard.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:13:34 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_DISK_GUARD_H_
 #define _KERNEL_MODE_DISK_GUARD_H_

#include <kclass/kbase.h>
#include <kclass/kfilterobjects.h>
#include <kclass/ksyncobjects.h>

using namespace kclass;

class DiskGuard;
//******************************************************************//

class DiskGuard : public KFilterDevice
{
  //
  // type definitions
  //
  public:
   typedef s_ptr<DiskGuard>                PtrToDiskGuard;

  protected:
  private:

  //
  // methods
  //
  public:
                     DiskGuard (const PtrToKRequestDispatcher& dispatcher, PDEVICE_OBJECT pTargetDeviceObject);
   virtual          ~DiskGuard ();
   
   virtual  bool     isReadyToDestroy () const;
            
  protected:
                     DiskGuard ();

   //
   // request handlers functions
   //

   virtual  NTSTATUS onRead (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onWrite (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);

   virtual  NTSTATUS onStartDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onDeviceControl (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   
   virtual  NTSTATUS onCompleteStartDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   virtual  NTSTATUS onCompleteRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);

  private:
            //DiskGuard (const DiskGuard& right);
            //DiskGuard& operator= (const DiskGuard& right) { return *this; };
            
            void     syncSettingFilterWithTarget (PDEVICE_OBJECT pDeviceObject, PDEVICE_OBJECT pLowerDeviceObject);
            NTSTATUS forwardIrpSynchronous (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, bool noCompletion = false);
            NTSTATUS rejectRequest (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, IN NTSTATUS status, IN ULONG info);
  //
  // data
  //
  public:
  protected:
  private:
}; // DiskGuard


#endif // _KERNEL_MODE_DISK_GUARD_H_



