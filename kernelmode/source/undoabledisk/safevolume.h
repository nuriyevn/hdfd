//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     safevolume.h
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

#ifndef _KERNEL_MODE_SAFE_VOLUME_H_
 #define _KERNEL_MODE_SAFE_VOLUME_H_

#include <kclass/kbase.h>
#include <kclass/kfilterobjects.h>
#include <kclass/ksyncobjects.h>

#include "volumesupport.h"

#pragma warning(push, 3)
#include <ntdddisk.h>
#pragma warning(pop)

using namespace kclass;

class VolumeRequestDispatcher;
class SafeVolume;
//******************************************************************//

class SafeVolume : public KFilterDevice
{
  //
  // type definitions
  //
  public:
   typedef s_ptr<VolumeRequestDispatcher>           PtrToVolumeRequestDispatcher;
   typedef s_ptr<SafeVolume>                        PtrToSafeVolume;
   typedef s_ptr<KRequestHandler>                   ptr_to_request_handler;
   
   typedef volume_support::ptr_to_partition_info_ex  ptr_to_partition_info_ex;
   typedef volume_support::ptr_to_disk_geometry_ex   ptr_to_disk_geometry_ex;
#ifdef __ADVANCED_DISK_FORMAT__
   typedef volume_support::ptr_to_alignment_descriptor ptr_to_alignment_descriptor;
#endif


  protected:
    struct tolower : public unary_function<wchar_t, wchar_t>
    {
      wchar_t operator () (wchar_t sym) 
      { 
        return static_cast <wchar_t> (::tolower (sym));
      }
    };
  
  
  private:

  //
  // methods
  //
  public:
    SafeVolume (
        const PtrToKRequestDispatcher& dispatcher, 
        PDEVICE_OBJECT pTargetDeviceObject, 
        const PtrToVolumeRequestDispatcher& volumeRqDispatcher
    );
    
    SafeVolume (
        const PtrToKRequestDispatcher& dispatcher, 
        PDEVICE_OBJECT pTargetDeviceObject, 
        const PtrToVolumeRequestDispatcher& volumeRqDispatcher, 
        const ptr_to_disk_geometry_ex& volumeGeometry, 
        const ptr_to_partition_info_ex& partitionInfo
    );
    
    SafeVolume::SafeVolume (
        const PtrToKRequestDispatcher& dispatcher, 
        KFilterDevice& source_filter, 
        const PtrToVolumeRequestDispatcher& volumeRqDispatcher, 
        const ptr_to_disk_geometry_ex& volumeGeometry, 
        const ptr_to_partition_info_ex& partitionInfo
    );

   virtual          ~SafeVolume ();
          
            bool     isOnline ();
   
   virtual  bool     isReadyToDestroy () const;
   //virtual  bool     attach ();
   
            const wstring&  getName () const;

            void     on_volume_ready ();
   
            NTSTATUS read (void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp);
            NTSTATUS write (void* buffer, ULONG& numberOfBytesToWrite, const LARGE_INTEGER& startingOffset, PIRP originalIrp);
            
            NTSTATUS continueRead (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
            NTSTATUS continueWrite (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
            NTSTATUS continueFlush (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
            
            LARGE_INTEGER getVolumeSize () const;
            ULONG    getBytesPerSector () const;

  protected:
                     SafeVolume ();

   //
   // request handlers functions
   //

   virtual  NTSTATUS onRead (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onWrite (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onDeviceControl (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onPnP (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onFlushBuffer (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   
   virtual  NTSTATUS onStartDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   
   virtual  NTSTATUS onShutdown (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   
   virtual  NTSTATUS onCompleteRead (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   virtual  NTSTATUS onCompleteWrite (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   virtual  NTSTATUS onCompleteDeviceControl (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   
   virtual  NTSTATUS onCompleteStartDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   virtual  NTSTATUS onCompleteRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   
  private:
            //SafeVolume (const SafeVolume& right);
            //SafeVolume& operator= (const SafeVolume& right) { return *this; };
            
            void     syncSettingFilterWithTarget (PDEVICE_OBJECT pDeviceObject, PDEVICE_OBJECT pLowerDeviceObject);
            NTSTATUS forwardIrpSynchronous (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
            NTSTATUS rejectRequest (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, IN NTSTATUS status, IN ULONG info);
            void     checkReady ();
   
  //
  // data
  //
  public:
  protected:
   PtrToVolumeRequestDispatcher  m_volumeRqDispatcher;
   ptr_to_disk_geometry_ex       m_volumeGeometry;
   ptr_to_partition_info_ex      m_partitionInfo;
#ifdef __ADVANCED_DISK_FORMAT__
   ptr_to_alignment_descriptor	 m_alignmentDescriptor;
#endif
   KInterlockedCounter           m_volumeReady;
  
   ptr_to_request_handler        m_guard_filter;
 
  private:
}; // SafeVolume


#endif // _KERNEL_MODE_SAFE_VOLUME_H_



