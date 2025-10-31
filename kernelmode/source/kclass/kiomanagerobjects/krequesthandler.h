//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     krequesthandler.h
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

#ifndef _KERNEL_MODE_REQUEST_HANDLER_H_
 #define _KERNEL_MODE_REQUEST_HANDLER_H_

#include "../kbase.h"
#include "../kobject.h"
#include "../ksyncobjects/kinterlockedcounter.h"

#include "khandlercontext.h"

namespace kclass {

class KRequestHandler;
class KRequestDispatcher;
class KObjectHelper;
//******************************************************************//

class KRequestHandler
{
  //
  // type definitions
  //
  public:
   typedef s_ptr<KRequestDispatcher> PtrToKRequestDispatcher;
   typedef s_ptr<KRequestHandler>    PtrToKRequestHandler;
   typedef s_ptr<KObjectHelper>      PtrToKObjectHelper;
   typedef s_ptr<KHandlerContext>    PtrToKHandlerContext;

   typedef enum //_DISPATCH_TYPE
   {
     FastIoCheckIfPossible = 0,
     FastIoRead,                         
     FastIoWrite,                        
     FastIoQueryBasicInfo,               
     FastIoQueryStandardInfo,            
     FastIoLock,                         
     FastIoUnlockSingle,                 
     FastIoUnlockAll,                    
     FastIoUnlockAllByKey,               
     FastIoDeviceControl,                
     FastIoAcquireFileForNtCreateSection,
     FastIoReleaseFileForNtCreateSection,
     FastIoDetachDevice,                 
     FastIoQueryNetworkOpenInfo,         
     FastIoAcquireForModWrite,           
     FastIoMdlRead,                      
     FastIoMdlReadComplete,              
     FastIoPrepareMdlWrite,              
     FastIoMdlWriteComplete,             
     FastIoReadCompressed,               
     FastIoWriteCompressed,              
     FastIoMdlReadCompleteCompressed,    
     FastIoMdlWriteCompleteCompressed,   
     FastIoQueryOpen,                    
     FastIoReleaseForModWrite,           
     FastIoAcquireForCcFlush,            
     FastIoReleaseForCcFlush,
     IrpDispatch,
     IrpCompletion,
     IrpCancellation
   } DISPATCH_TYPE;

   typedef struct tag_IRP_COMPLETION_INFO : public KObject
   {
     IO_STACK_LOCATION       m_CurrentIrpStack;
     PtrToKHandlerContext    m_handlerContext;

     tag_IRP_COMPLETION_INFO (PtrToKHandlerContext handlerContext = PtrToKHandlerContext (NULL)) 
      : KObject (), m_handlerContext (handlerContext)
     {
       memset(&m_CurrentIrpStack, 0, sizeof(IO_STACK_LOCATION));
     }

    protected:
     virtual ~tag_IRP_COMPLETION_INFO ()
     {
     }
   } IRP_COMPLETION_INFO, *PIRP_COMPLETION_INFO;

  //
  // methods
  //
  public:
   explicit KRequestHandler (const PtrToKRequestDispatcher& dispatcher);
            KRequestHandler (const KRequestHandler& rKRequestHandler);
   virtual ~KRequestHandler ();

   virtual  int hashCode () const;

   virtual  PtrToKRequestDispatcher getDispatcher () const;
   virtual  void     setHelper (PtrToKObjectHelper& ptrHelper);
   
            void     markForDestroy () { m_MarkerForDelete.Exchange (1); };
            void     unmarkForDestroy () { m_MarkerForDelete.Exchange (0); };
            bool     isMarkForDestroy () const { return (m_MarkerForDelete != 0); };
            
   virtual  bool     isReadyToDestroy () const = 0;
   virtual  void*    systemObject () const = 0; // for uniquely identifications????

   virtual  void     completeRequest (PIRP pIrp, CCHAR PriorityBoost) = 0;
   virtual  void     deferCompletion (PIRP pIrp, KRequestHandler::PIRP_COMPLETION_INFO pInfo, bool bRepeatCurrent) = 0;
   virtual  void     undoDeferCompletion (PIRP pIrp) = 0;
   virtual  bool     setIrpCompletion (PIRP pIrp, PtrToKHandlerContext& handlerContext, UCHAR invokeControl = SL_INVOKE_ON_SUCCESS | SL_INVOKE_ON_ERROR | SL_INVOKE_ON_CANCEL) = 0;

   virtual  bool     setCancelRoutine (PIRP pIrp, bool bOwnQueue) = 0;
   virtual  bool     resetCancelRoutine (PIRP pIrp, bool bOwnQueue) = 0;

   //
   // request handlers functions
   //

   virtual  NTSTATUS onIrpDispatch (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp) = 0;
   virtual  NTSTATUS onIrpCompletion (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, void* pUserContext) = 0;

   virtual  void     onIrpCancellation (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp) = 0;

   virtual  BOOLEAN  onFastIoCheckIfPossible (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN BOOLEAN CheckForReadOperation, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, OUT PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoQueryBasicInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_BASIC_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoQueryStandardInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_STANDARD_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoLock (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, BOOLEAN FailImmediately, BOOLEAN ExclusiveLock, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoUnlockSingle (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoUnlockAll (IN PFILE_OBJECT FileObject, PEPROCESS ProcessId, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoUnlockAllByKey (IN PFILE_OBJECT FileObject, PVOID ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoDeviceControl (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, IN PVOID InputBuffer OPTIONAL, IN ULONG InputBufferLength, OUT PVOID OutputBuffer OPTIONAL, IN ULONG OutputBufferLength, IN ULONG IoControlCode, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  void     onFastIoAcquireFileForNtCreateSection (IN PFILE_OBJECT FileObject) = 0;
   virtual  void     onFastIoReleaseFileForNtCreateSection (IN PFILE_OBJECT FileObject) = 0;
   virtual  void     onFastIoDetachDevice (IN PDEVICE_OBJECT SourceDevice, IN PDEVICE_OBJECT TargetDevice) = 0;
   virtual  BOOLEAN  onFastIoQueryNetworkOpenInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_NETWORK_OPEN_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  NTSTATUS onFastIoAcquireForModWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER EndingOffset, OUT PERESOURCE *ResourceToRelease, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoMdlRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoMdlReadComplete (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoPrepareMdlWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoMdlWriteComplete (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoReadCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, OUT struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoWriteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, IN PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoMdlReadCompleteCompressed (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoMdlWriteCompleteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  BOOLEAN  onFastIoQueryOpen (IN PIRP Irp, OUT PFILE_NETWORK_OPEN_INFORMATION NetworkInformation, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  NTSTATUS onFastIoReleaseForModWrite (IN PFILE_OBJECT FileObject, IN PERESOURCE ResourceToRelease, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  NTSTATUS onFastIoAcquireForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject) = 0;
   virtual  NTSTATUS onFastIoReleaseForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject) = 0;

  protected:
            KRequestHandler ();

  private:
   

  //
  // data
  //
  public:
   
  protected:
   PtrToKRequestDispatcher m_ptrRequestDispatcher;
   PtrToKObjectHelper      m_ptrHelper;
   KInterlockedCounter     m_MarkerForDelete;

  private:

}; // KRequestHandler

} //namespace kclass

#endif //_KERNEL_MODE_REQUEST_HANDLER_H_



