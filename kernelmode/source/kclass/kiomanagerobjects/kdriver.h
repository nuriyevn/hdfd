//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kdriver.h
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

#ifndef _KERNEL_MODE_DRIVER_H_
 #define _KERNEL_MODE_DRIVER_H_

#include "../kbase.h"

#include "kdriverobject.h"
#include "kdeviceresolver.h"
#include "khandlercontext.h"

#include "../ksyncobjects/kspin.h"
#include "../ksyncobjects/kfastmutex.h"
#include "../ksyncobjects/klocker.h"

#pragma warning(push, 3)
#include <string>
#pragma warning(pop)

using namespace std;

namespace kclass {

class KDriver;
//******************************************************************//

class KDriver : public KDriverObject
{
  //
  // type definitions
  //
  public:
   typedef s_ptr<KDriver>                        PtrToKDriver;
   typedef s_ptr<KDeviceResolver>                PtrToKDeviceResolver;
   typedef KRequestHandler::IRP_COMPLETION_INFO  IRP_COMPLETION_INFO, *PIRP_COMPLETION_INFO;
   typedef s_ptr<KHandlerContext>                PtrToKHandlerContext;

  //
  // methods
  //
  public:
   template <class T> static   
   PtrToKDriver Instance (PDRIVER_OBJECT pDriverObject, PUNICODE_STRING RegistryPath, PtrToKHandlerResolver& ptrHandlerResolver = KRequestDispatcher::PtrToKHandlerResolver (new KDeviceResolver ()))
   {
     if (false == IsValidSPtr (m_Driver))
     {
       kassert (PASSIVE_LEVEL >= KeGetCurrentIrql());
       if (PASSIVE_LEVEL >= KeGetCurrentIrql())
       {
         KLocker locker (&m_InstanceSyncObject);
         if (false == IsValidSPtr (m_Driver))
           m_Driver = KDriver::PtrToKDriver (new T (pDriverObject, RegistryPath, ptrHandlerResolver));
       }  
     } // if (false == IsValidSPtr (m_Driver))
     return m_Driver;
   } // Instance
   static PtrToKDriver Instance () 
   { 
     kassert (true == IsValidSPtr (m_Driver));
     return m_Driver; 
   } // Instance
   
   virtual  bool     destroy ();
   
   virtual  bool     setIrpCompletion (PIRP pIrp, PtrToKHandlerContext& handlerContext, UCHAR invokeControl = SL_INVOKE_ON_SUCCESS | SL_INVOKE_ON_ERROR | SL_INVOKE_ON_CANCEL);

   virtual  bool     setCancelRoutine (PIRP pIrp, bool bOwnQueue);
   virtual  bool     resetCancelRoutine (PIRP pIrp, bool bOwnQueue);

   virtual  NTSTATUS onDriverEntry ();
   virtual  void     onDriverUnload ();
   
   virtual  void     onRemoveDevice (IN PDEVICE_OBJECT FilterDeviceObject, IN PDEVICE_OBJECT PhysicalDeviceObject);

            void     setAddDevice ();
            void     resetAddDevice (); 
   
  protected:
                     KDriver (PDRIVER_OBJECT pDriverObject, PUNICODE_STRING RegistryPath, PtrToKHandlerResolver& ptrHandlerResolver);
                     KDriver ();
   virtual          ~KDriver ();

            PtrToKRequestHandler getHandler (PDEVICE_OBJECT pDeviceObject, PIRP pIrp = NULL);

   virtual  NTSTATUS onAddDevice (IN PDRIVER_OBJECT DriverObject, IN PDEVICE_OBJECT PhysicalDeviceObject);

   virtual  NTSTATUS onIrpDispatch (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onIrpCompletion (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, void* pUserContext);
   
   virtual  void     onIrpCancellation (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);

   virtual  BOOLEAN  onFastIoCheckIfPossible (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN BOOLEAN CheckForReadOperation, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, OUT PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoQueryBasicInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_BASIC_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoQueryStandardInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_STANDARD_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoLock (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, BOOLEAN FailImmediately, BOOLEAN ExclusiveLock, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoUnlockSingle (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoUnlockAll (IN PFILE_OBJECT FileObject, PEPROCESS ProcessId, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoUnlockAllByKey (IN PFILE_OBJECT FileObject, PVOID ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoDeviceControl (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, IN PVOID InputBuffer OPTIONAL, IN ULONG InputBufferLength, OUT PVOID OutputBuffer OPTIONAL, IN ULONG OutputBufferLength, IN ULONG IoControlCode, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  void     onFastIoAcquireFileForNtCreateSection (IN PFILE_OBJECT FileObject);
   virtual  void     onFastIoReleaseFileForNtCreateSection (IN PFILE_OBJECT FileObject);
   virtual  void     onFastIoDetachDevice (IN PDEVICE_OBJECT SourceDevice, IN PDEVICE_OBJECT TargetDevice);
   virtual  BOOLEAN  onFastIoQueryNetworkOpenInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_NETWORK_OPEN_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  NTSTATUS onFastIoAcquireForModWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER EndingOffset, OUT PERESOURCE *ResourceToRelease, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoMdlRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoMdlReadComplete (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoPrepareMdlWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoMdlWriteComplete (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoReadCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, OUT struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoWriteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, IN PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoMdlReadCompleteCompressed (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoMdlWriteCompleteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoQueryOpen (IN PIRP Irp, OUT PFILE_NETWORK_OPEN_INFORMATION NetworkInformation, IN PDEVICE_OBJECT DeviceObject);
   virtual  NTSTATUS onFastIoReleaseForModWrite (IN PFILE_OBJECT FileObject, IN PERESOURCE ResourceToRelease, IN PDEVICE_OBJECT DeviceObject);
   virtual  NTSTATUS onFastIoAcquireForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject);
   virtual  NTSTATUS onFastIoReleaseForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject);

  private:
                     KDriver (const KDriver& rKDriver);
            KDriver& operator= (const KDriver& /*right*/) { return *this; };

   static   void     DriverUnload (IN PDRIVER_OBJECT pDriverObject);
   static   NTSTATUS AddDevice (IN PDRIVER_OBJECT DriverObject, IN PDEVICE_OBJECT PhysicalDeviceObject);

   
   static   NTSTATUS IrpDispatch (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   static   NTSTATUS IrpCompletion (IN PDEVICE_OBJECT DeviceObject, IN PIRP Irp, IN PVOID Context);

   static   void     IrpCancellation (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   
   static   BOOLEAN  FastIoCheckIfPossible (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN BOOLEAN CheckForReadOperation, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, OUT PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoQueryBasicInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_BASIC_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoQueryStandardInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_STANDARD_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoLock (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, BOOLEAN FailImmediately, BOOLEAN ExclusiveLock, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoUnlockSingle (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoUnlockAll (IN PFILE_OBJECT FileObject, PEPROCESS ProcessId, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoUnlockAllByKey (IN PFILE_OBJECT FileObject, PVOID ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoDeviceControl (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, IN PVOID InputBuffer OPTIONAL, IN ULONG InputBufferLength, OUT PVOID OutputBuffer OPTIONAL, IN ULONG OutputBufferLength, IN ULONG IoControlCode, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   void     FastIoAcquireFileForNtCreateSection (PFILE_OBJECT FileObject);
   static   void     FastIoReleaseFileForNtCreateSection (PFILE_OBJECT FileObject);
   static   void     FastIoDetachDevice (IN PDEVICE_OBJECT SourceDevice, IN PDEVICE_OBJECT TargetDevice);
   static   BOOLEAN  FastIoQueryNetworkOpenInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_NETWORK_OPEN_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   NTSTATUS FastIoAcquireForModWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER EndingOffset, OUT PERESOURCE *ResourceToRelease, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoMdlRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoMdlReadComplete (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoPrepareMdlWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoMdlWriteComplete (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoReadCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, OUT struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoWriteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, IN PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoMdlReadCompleteCompressed (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoMdlWriteCompleteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoQueryOpen (IN PIRP Irp, OUT PFILE_NETWORK_OPEN_INFORMATION NetworkInformation, IN PDEVICE_OBJECT DeviceObject);
   static   NTSTATUS FastIoReleaseForModWrite (IN PFILE_OBJECT FileObject, IN PERESOURCE ResourceToRelease, IN PDEVICE_OBJECT DeviceObject);
   static   NTSTATUS FastIoAcquireForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject);
   static   NTSTATUS FastIoReleaseForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject);

  //
  // data
  //
  public:
  protected:
   FAST_IO_DISPATCH         m_FastIoDispatch;
   wstring                  m_registryPath;

  private:
   mutable KSpin            m_SyncObject;
  
   static  PtrToKDriver     m_Driver;
   static  KFastMutex       m_InstanceSyncObject;
   static  FAST_IO_DISPATCH m_GlobalFastIo;
}; // KDriver

template <>
class alloc_new<KDriver>
{
  public:
   static KDriver* create (int /*count*/) 
   {
     KDriver* object = NULL;
     
     //if (1 == count)
     //  object = new KDriver (NULL);

     return object;
   } // create

   static KDriver* create (int /*count*/, const KDriver& /*orig*/) 
   {
     KDriver* object = NULL;
     
     //if (1 == count)
     //  object = new KDriver (orig);

     return object;
   } // create

   static void destroy (KDriver* object)
   {
     if (NULL != object)
       object->destroy ();
   } // destroy
}; // alloc_new<KDriver>

} // namespace kclass

#endif //_KERNEL_MODE_DRIVER_H_



