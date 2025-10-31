//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     khandlerdecorator.h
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

#ifndef _KERNEL_MODE_HANDLER_DECORATOR_H_
 #define _KERNEL_MODE_HANDLER_DECORATOR_H_

#include "../kbase.h"
#include "../ksmartpointer.h"
#include "krequesthandler.h"

namespace kclass {

class KHandlerDecorator;
class KRequestDispatcher;
class KObjectHelper;
//******************************************************************//

class KHandlerDecorator : public KRequestHandler
{
  //
  // methods
  //
  public:
                     KHandlerDecorator (const PtrToKRequestHandler& ptrRequestHandler);
                     KHandlerDecorator (const KHandlerDecorator& right);
   virtual          ~KHandlerDecorator ();
   
            KHandlerDecorator& operator= (const KHandlerDecorator& right);
            PtrToKRequestHandler getHandler ();

   virtual  PtrToKRequestDispatcher getDispatcher () const;
   virtual  void     setHelper (PtrToKObjectHelper& ptrHelper);

   virtual  void*    systemObject () const; // for uniquely identifications????

   virtual  void     completeRequest (PIRP pIrp, CCHAR PriorityBoost);
   virtual  void     deferCompletion (PIRP pIrp, PIRP_COMPLETION_INFO pInfo, bool bRepeatCurrent);
   virtual  bool     setIrpCompletion (PIRP pIrp, PtrToKHandlerContext& handlerContext, UCHAR invokeControl = SL_INVOKE_ON_SUCCESS | SL_INVOKE_ON_ERROR | SL_INVOKE_ON_CANCEL);

   virtual  bool     setCancelRoutine (PIRP pIrp, bool bOwnQueue);
   virtual  bool     resetCancelRoutine (PIRP pIrp, bool bOwnQueue);

   //
   // request handlers functions
   //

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
   
  protected:
                     KHandlerDecorator ();

  private:
            void     Init ();
            void     Deinit ();

  //
  // data
  //
  public:
  protected:
   PtrToKRequestHandler m_ptrRequestHandler;

  private:
}; // KHandlerDecorator

} // namespace kclass

#endif //_KERNEL_MODE_HANDLER_DECORATOR_H_



