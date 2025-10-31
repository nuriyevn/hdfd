//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kfilterdevice.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:59 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_FILTER_DEVICE_H_
 #define _KERNEL_MODE_FILTER_DEVICE_H_

#include "../kbase.h"
#include "../kiomanagerobjects/kdevice.h"

#include <string>

using namespace std;

namespace kclass {

class KDevice;
class KDriver;
//******************************************************************//

class KFilterDevice : public KDevice
{
  //
  // type definitions
  //
  public:
   typedef s_ptr<KDriver> PtrToKDriver;

  //
  // methods
  //
  public:
    KFilterDevice (
        const PtrToKRequestDispatcher& dispatcher, 
        PDEVICE_OBJECT pTargetDeviceObject, 
        PDEVICE_OBJECT pDeviceObject,
        PDEVICE_OBJECT pLowerDeviceObject
    );
    
    KFilterDevice (
        const PtrToKRequestDispatcher& dispatcher, 
        PDEVICE_OBJECT pTargetDeviceObject, 
        ULONG deviceExtensionSize = 0, 
        DEVICE_TYPE deviceType = FILE_DEVICE_UNKNOWN, 
        ULONG deviceCharacteristics = 0, 
        bool bExclusive = false, 
        PWSTR pwszDeviceName = NULL, 
        PWSTR pwszSymLinkName = NULL
    );

    virtual         ~KFilterDevice ();

            void     getTargetDeviceName (wstring& name) const;
            PDEVICE_OBJECT getFilterDevice () const { return reinterpret_cast<PDEVICE_OBJECT> (systemObject ()); };
            PDEVICE_OBJECT getTargetDevice () const { return m_pTargetDeviceObject; };            
            PDEVICE_OBJECT getLowerDevice () const { return m_pLowerDeviceObject; };            

    virtual bool     attach ();
    virtual void     detach ();

  protected:
                     KFilterDevice ();

   virtual  void     completeRequest (PIRP pIrp, CCHAR PriorityBoost);
   virtual  void     deferCompletion (PIRP pIrp, PIRP_COMPLETION_INFO pInfo, bool bRepeatCurrent);
   virtual  void     undoDeferCompletion (PIRP pIrp);
   virtual  bool     setIrpCompletion (PIRP pIrp, PtrToKHandlerContext& handlerContext, UCHAR invokeControl = SL_INVOKE_ON_SUCCESS | SL_INVOKE_ON_ERROR | SL_INVOKE_ON_CANCEL);

   virtual  bool     setCancelRoutine (PIRP pIrp, bool bOwnQueue);
   virtual  bool     resetCancelRoutine (PIRP pIrp, bool bOwnQueue);

            NTSTATUS continueDispatch (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
            NTSTATUS continueCompletion (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, void* pUserContext);
   
   //
   // request handlers functions
   //

   virtual  NTSTATUS onIrpDispatch (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onIrpCompletion (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, void* pUserContext);
   
   virtual  void     onIrpCancellation (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);

   virtual  NTSTATUS onCreate (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onCleanup (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onClose (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onRead (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onWrite (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onPower (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onDeviceControl (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onPnP (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onFlushBuffer (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   
   virtual  NTSTATUS onStartDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onQueryRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onCancelRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   
   virtual  NTSTATUS onShutdown (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   
   virtual  NTSTATUS onCompleteCreate (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   virtual  NTSTATUS onCompleteCleanup (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   virtual  NTSTATUS onCompleteClose (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   virtual  NTSTATUS onCompleteRead (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   virtual  NTSTATUS onCompleteWrite (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   virtual  NTSTATUS onCompletePower (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   virtual  NTSTATUS onCompleteDeviceControl (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   virtual  NTSTATUS onCompletePnp (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   virtual  NTSTATUS onCompleteFlushBuffer (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   
   virtual  NTSTATUS onCompleteStartDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   virtual  NTSTATUS onCompleteRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   virtual  NTSTATUS onCompleteQueryRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);
   virtual  NTSTATUS onCompleteCancelRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);

   virtual  NTSTATUS onCompleteShutdown (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext);

   //
   // fast i/o dispatch
   //
   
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
            //KFilterDevice (const KFilterDevice& right);
            //KFilterDevice& operator= (const KFilterDevice& right) { return *this; };
                     
  //
  // data
  //
  public:
   PDEVICE_OBJECT m_pTargetDeviceObject;
   PDEVICE_OBJECT m_pLowerDeviceObject;
   wstring        m_strTargetDeviceName;

  protected:
  private:
}; // KFilterDevice

} // namespace kclass

#endif // _KERNEL_MODE_FILTER_DEVICE_H_



