//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     krequesthandlerwrapper.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:15:01 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_REQUEST_HANDLER_WRAPPER_H_
 #define _KERNEL_MODE_REQUEST_HANDLER_WRAPPER_H_

#include "../kbase.h"
#include "../ksmartpointer.h"
#include "krequesthandler.h"

namespace kclass {

class KRequestHandlerWrapper;
class KRequestDispatcher;
//******************************************************************//

class KRequestHandlerWrapper
{
  //
  // type definitions
  //
  public:
   typedef KRequestHandler::PtrToKRequestDispatcher PtrToKRequestDispatcher;
   typedef KRequestHandler::PtrToKRequestHandler    PtrToKRequestHandler;
   typedef KRequestHandler::PtrToKObjectHelper      PtrToKObjectHelper;
   typedef KRequestHandler::PtrToKHandlerContext    PtrToKHandlerContext;

  //
  // methods
  //
  public:
            KRequestHandlerWrapper ();
   virtual ~KRequestHandlerWrapper ();

   virtual  int      hashCode () const;

   virtual  PtrToKRequestDispatcher getDispatcher (const PtrToKRequestHandler& ptrRequestHandler) const = 0;
   virtual  void     setHelper (const PtrToKRequestHandler& ptrRequestHandler, PtrToKObjectHelper& ptrHelper) = 0;

   virtual  void*    systemObject (const PtrToKRequestHandler& ptrRequestHandler) const = 0; // for uniquely identifications????

   virtual  void     completeRequest (PtrToKRequestHandler& ptrRequestHandler, PIRP pIrp, CCHAR PriorityBoost) = 0;
   virtual  void     deferCompletion (PtrToKRequestHandler& ptrRequestHandler, PIRP pIrp, KRequestHandler::PIRP_COMPLETION_INFO pInfo, bool bRepeatCurrent) = 0;
   virtual  bool     setIrpCompletion (PtrToKRequestHandler& ptrRequestHandler, PIRP pIrp, PtrToKHandlerContext& handlerContext, UCHAR invokeControl = SL_INVOKE_ON_SUCCESS | SL_INVOKE_ON_ERROR | SL_INVOKE_ON_CANCEL) = 0;

   virtual  bool     setCancelRoutine (PtrToKRequestHandler& ptrRequestHandler, PIRP pIrp, bool bOwnQueue) = 0;
   virtual  bool     resetCancelRoutine (PtrToKRequestHandler& ptrRequestHandler, PIRP pIrp, bool bOwnQueue) = 0;

   //
   // request handlers functions
   //

   virtual  NTSTATUS onIrpDispatch (PtrToKRequestHandler& ptrRequestHandler, IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp) = 0;
   virtual  NTSTATUS onIrpCompletion (PtrToKRequestHandler& ptrRequestHandler, IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, void* pUserContext) = 0;

   virtual  void     onIrpCancellation (PtrToKRequestHandler& ptrRequestHandler, IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp) = 0;

   virtual  BOOLEAN  onFastIoCheckIfPossible (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN BOOLEAN CheckForReadOperation, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoRead (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, OUT PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoWrite (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoQueryBasicInfo (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_BASIC_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoQueryStandardInfo (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_STANDARD_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoLock (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, BOOLEAN FailImmediately, BOOLEAN ExclusiveLock, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoUnlockSingle (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoUnlockAll (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, PEPROCESS ProcessId, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoUnlockAllByKey (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, PVOID ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoDeviceControl (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, IN PVOID InputBuffer OPTIONAL, IN ULONG InputBufferLength, OUT PVOID OutputBuffer OPTIONAL, IN ULONG OutputBufferLength, IN ULONG IoControlCode, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  void     onFastIoAcquireFileForNtCreateSection (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject) = 0;
   virtual  void     onFastIoReleaseFileForNtCreateSection (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject) = 0;
   virtual  void     onFastIoDetachDevice (PtrToKRequestHandler& ptrRequestHandler, IN PDEVICE_OBJECT SourceDevice, IN PDEVICE_OBJECT TargetDevice) = 0;
   virtual  BOOLEAN  onFastIoQueryNetworkOpenInfo (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_NETWORK_OPEN_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  NTSTATUS onFastIoAcquireForModWrite (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER EndingOffset, OUT PERESOURCE *ResourceToRelease, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoMdlRead (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoMdlReadComplete (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoPrepareMdlWrite (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoMdlWriteComplete (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoReadCompressed (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, OUT struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoWriteCompressed (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, IN PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoMdlReadCompleteCompressed (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoMdlWriteCompleteCompressed (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoQueryOpen (PtrToKRequestHandler& ptrRequestHandler, IN PIRP Irp, OUT PFILE_NETWORK_OPEN_INFORMATION NetworkInformation, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  NTSTATUS onFastIoReleaseForModWrite (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, IN PERESOURCE ResourceToRelease, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  NTSTATUS onFastIoAcquireForCcFlush (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  NTSTATUS onFastIoReleaseForCcFlush (PtrToKRequestHandler& ptrRequestHandler, IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject) = 0;

  protected:


  private:
   

  //
  // data
  //
  public:
  protected:
  private:

}; // KRequestHandlerWrapper

} //namespace kclass

#endif //_KERNEL_MODE_REQUEST_HANDLER_WRAPPER_H_



