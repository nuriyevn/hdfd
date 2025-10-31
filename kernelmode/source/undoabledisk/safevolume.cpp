//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     safevolume.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:13:33 2004
//  
// Revision History:
//  
////

#include <kclass/kiomanagerobjects.h>

#pragma warning(push, 3)
#include <ntddvol.h>
#pragma warning(pop)

#include "volumerequestdispatcher.h"
#include "safevolume.h"

using namespace kclass;

SafeVolume::SafeVolume (
    const PtrToKRequestDispatcher& dispatcher, 
    PDEVICE_OBJECT pTargetDeviceObject, 
    const PtrToVolumeRequestDispatcher& volumeRqDispatcher
    )
    : KFilterDevice (dispatcher, pTargetDeviceObject, 0, FILE_DEVICE_DISK, FILE_DEVICE_SECURE_OPEN, false, NULL, NULL),
      m_volumeRqDispatcher (volumeRqDispatcher),
      m_volumeGeometry (NULL),
      m_partitionInfo (NULL)
{
  kassert (true == IsValidSPtr (m_volumeRqDispatcher));
  if (NULL != m_pDeviceObject)
  {
    m_pDeviceObject->Flags |= DO_DIRECT_IO;  
    m_pDeviceObject->AlignmentRequirement = m_pTargetDeviceObject->AlignmentRequirement;
  }  
} // SafeVolume

SafeVolume::SafeVolume (
    const PtrToKRequestDispatcher& dispatcher, 
    PDEVICE_OBJECT pTargetDeviceObject, 
    const PtrToVolumeRequestDispatcher& volumeRqDispatcher, 
    const ptr_to_disk_geometry_ex& volumeGeometry, 
    const ptr_to_partition_info_ex& partitionInfo
    )
    : KFilterDevice (dispatcher, pTargetDeviceObject, 0, FILE_DEVICE_DISK, FILE_DEVICE_SECURE_OPEN, false, NULL, NULL),
      m_volumeRqDispatcher (volumeRqDispatcher),
      m_volumeGeometry (volumeGeometry),
      m_partitionInfo (partitionInfo)
{
    kassert (true == IsValidSPtr (m_volumeRqDispatcher));
    if (NULL != m_pDeviceObject)
    {
        m_pDeviceObject->Flags |= DO_DIRECT_IO;  
        m_pDeviceObject->AlignmentRequirement = m_pTargetDeviceObject->AlignmentRequirement;
    }
    
    if (NULL != m_volumeGeometry.get () && NULL != m_partitionInfo.get ())
        m_volumeReady = 2;
} // SafeVolume

SafeVolume::SafeVolume (
    const PtrToKRequestDispatcher& dispatcher, 
    KFilterDevice& source_filter, 
    const PtrToVolumeRequestDispatcher& volumeRqDispatcher, 
    const ptr_to_disk_geometry_ex& volumeGeometry, 
    const ptr_to_partition_info_ex& partitionInfo
    )
    : KFilterDevice (dispatcher, source_filter.getTargetDevice (), source_filter.getFilterDevice (), source_filter.getLowerDevice ()),
      m_volumeRqDispatcher (volumeRqDispatcher),
      m_volumeGeometry (volumeGeometry),
      m_partitionInfo (partitionInfo),
      m_guard_filter (dispatcher->getHandlerResolver ()->getHandler (getFilterDevice (), NULL))
{
    kassert (true == IsValidSPtr (m_volumeRqDispatcher));
    
    swap_owning_system_object (source_filter);
    
    if (NULL != m_pDeviceObject)
    {
        m_pDeviceObject->Flags |= DO_DIRECT_IO;  
        m_pDeviceObject->AlignmentRequirement = m_pTargetDeviceObject->AlignmentRequirement;
    }
    
    if (NULL != m_volumeGeometry.get () && NULL != m_partitionInfo.get ())
        m_volumeReady = 2;
} // SafeVolume

SafeVolume::~SafeVolume ()
{

} // ~SafeVolume


bool SafeVolume::isOnline ()
{
  return (2 <= m_volumeReady.Value ());
} // isOnline

bool SafeVolume::isReadyToDestroy () const
{
  return true;
} // isReadyToDestroy

//bool SafeVolume::attach ()
//{
//DbgPrintMain (("\nSafeVolume::attach ()\n"));
//  bool result = KFilterDevice::attach ();
//  if (true == result)
//    m_volumeGeometry = volume_support::queryVolumeGeometry (m_pLowerDeviceObject);
//  return result;    
//} // attach

const wstring& SafeVolume::getName () const
{
    return m_strTargetDeviceName;
} // getName

void SafeVolume::on_volume_ready ()
{
    if (true == isOnline ())
        m_volumeRqDispatcher->onVolumeReady ();
} // on_volume_ready

NTSTATUS SafeVolume::read (void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp)
{
//DbgPrintMain (("\nSafeVolume::read (%08x, %08x, %08x%08x)\n", buffer, numberOfBytesToRead, startingOffset.HighPart, startingOffset.LowPart));
//DbgPrintMain(("\nSafeVolume::read (): [0] read_size = %u, offset = %08x%08x\n", numberOfBytesToRead, startingOffset.HighPart, startingOffset.LowPart));

  NTSTATUS          status = STATUS_INSUFFICIENT_RESOURCES;
  PIRP              irp;
  KEvent            event (NotificationEvent, false);
  IO_STATUS_BLOCK   localIosb;
  
  //irp = buildVolumeRequest (IRP_MJ_READ, m_pLowerDeviceObject, buffer, numberOfBytesToRead, &startingOffset, &event, &localIosb);
  //irp = IoBuildSynchronousFsdRequest (IRP_MJ_READ, m_pLowerDeviceObject, buffer, numberOfBytesToRead, &startingOffset, static_cast <KEVENT*> (event.GetSyncObject ()), &localIosb);
  irp = IoBuildAsynchronousFsdRequest (IRP_MJ_READ, m_pLowerDeviceObject, buffer, numberOfBytesToRead, const_cast <PLARGE_INTEGER> (&startingOffset), &localIosb);
  kassert (NULL != irp);
  if (NULL != irp)
  {
    PIO_STACK_LOCATION currentStack     = IoGetNextIrpStackLocation (irp);
    
    if (NULL != originalIrp)
    {
      irp->Tail.Overlay.Thread = originalIrp->Tail.Overlay.Thread;

      PIO_STACK_LOCATION currentStackOrig = IoGetCurrentIrpStackLocation (originalIrp);
    
      (currentStack->Flags) |= ((currentStackOrig->Flags) & (SL_OVERRIDE_VERIFY_VOLUME | SL_KEY_SPECIFIED));
      currentStack->Parameters.Read.Key = currentStackOrig->Parameters.Read.Key;
    }
    else
    {
      (currentStack->Flags) |= SL_OVERRIDE_VERIFY_VOLUME;
    }
    
    setIrpCompletion (irp, PtrToKHandlerContext (new KHandlerContext (m_pDeviceObject, &event)), SL_INVOKE_ON_CANCEL | SL_INVOKE_ON_ERROR | SL_INVOKE_ON_SUCCESS);
    status = IoCallDriver (m_pLowerDeviceObject, irp);
    if (STATUS_PENDING == status) 
      event.Wait ();  

    status              = localIosb.Status;
    numberOfBytesToRead = localIosb.Information;
    
    kassert (STATUS_SUCCESS == status);
    if (STATUS_SUCCESS != status)
    {
        DbgPrintMain (("\nSafeVolume::read (%08x, %08x, %08x%08x): status = %08x\n", buffer, numberOfBytesToRead, startingOffset.HighPart, startingOffset.LowPart, status));
    }
  } // if (NULL != irp)

//DbgPrintMain (("\nSafeVolume::read (%08x, %08x, %08x%08x): status = %08x\n", buffer, numberOfBytesToRead, startingOffset.HighPart, startingOffset.LowPart, status));    
//DbgPrintMain(("SafeVolume::read (): [x] status = %08x, read_size = %u\n", status, numberOfBytesToRead));    
  return status;
} // read

NTSTATUS SafeVolume::write (void* buffer, ULONG& numberOfBytesToWrite, const LARGE_INTEGER& startingOffset, PIRP originalIrp)
{
//DbgPrintMain (("\nSafeVolume::write (%08x, %08x, %08x%08x)\n", buffer, numberOfBytesToWrite, startingOffset.HighPart, startingOffset.LowPart));
  NTSTATUS          status = STATUS_INSUFFICIENT_RESOURCES;
  PIRP              irp;
  KEvent            event (NotificationEvent, false);
  IO_STATUS_BLOCK   localIosb;
  
  //irp = buildVolumeRequest (IRP_MJ_WRITE, m_pLowerDeviceObject, buffer, numberOfBytesToRead, &startingOffset, &event, &localIosb);
  //irp = IoBuildSynchronousFsdRequest (IRP_MJ_WRITE, m_pLowerDeviceObject, buffer, numberOfBytesToRead, &startingOffset, static_cast <KEVENT*> (event.GetSyncObject ()), &localIosb);
  irp = IoBuildAsynchronousFsdRequest (IRP_MJ_WRITE, m_pLowerDeviceObject, buffer, numberOfBytesToWrite, const_cast <PLARGE_INTEGER> (&startingOffset), &localIosb);
  kassert (NULL != irp);
  if (NULL != irp)
  {
    PIO_STACK_LOCATION currentStack     = IoGetNextIrpStackLocation (irp);
    
    if (NULL != originalIrp)
    {
      irp->Tail.Overlay.Thread = originalIrp->Tail.Overlay.Thread;

      PIO_STACK_LOCATION currentStackOrig = IoGetCurrentIrpStackLocation (originalIrp);
    
      (currentStack->Flags) |= ((currentStackOrig->Flags) & (SL_OVERRIDE_VERIFY_VOLUME | SL_KEY_SPECIFIED | SL_WRITE_THROUGH | SL_FT_SEQUENTIAL_WRITE));
      currentStack->Parameters.Write.Key = currentStackOrig->Parameters.Write.Key;
    }
    else
    {
      (currentStack->Flags) |= SL_OVERRIDE_VERIFY_VOLUME | SL_WRITE_THROUGH;
    }
    
    setIrpCompletion (irp, PtrToKHandlerContext (new KHandlerContext (m_pDeviceObject, &event)), SL_INVOKE_ON_CANCEL | SL_INVOKE_ON_ERROR | SL_INVOKE_ON_SUCCESS);
    status = IoCallDriver (m_pLowerDeviceObject, irp);
    if (STATUS_PENDING == status) 
      event.Wait ();  

    status               = localIosb.Status;
    numberOfBytesToWrite = localIosb.Information;
    
    kassert (STATUS_SUCCESS == status);
    if (STATUS_SUCCESS != status)
    {
        DbgPrintMain (("\nSafeVolume::write (%08x, %08x, %08x%08x): status = %08x\n", buffer, numberOfBytesToWrite, startingOffset.HighPart, startingOffset.LowPart, status));
    }
  } // if (NULL != irp)

//DbgPrintMain (("\nSafeVolume::write (%08x, %08x, %08x%08x): status = %08x\n", buffer, numberOfBytesToWrite, startingOffset.HighPart, startingOffset.LowPart, status));    
  return status;
} // write

NTSTATUS SafeVolume::continueRead (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  return KFilterDevice::onRead (pDeviceObject, pIrp);
} // continueRead

NTSTATUS SafeVolume::continueWrite (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  return KFilterDevice::onWrite (pDeviceObject, pIrp);
} // continueWrite

NTSTATUS SafeVolume::continueFlush (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  return KFilterDevice::onFlushBuffer (pDeviceObject, pIrp);
} // continueFlush

LARGE_INTEGER SafeVolume::getVolumeSize () const
{
  LARGE_INTEGER size;

  size.QuadPart = 0;
  
  kassert (NULL != m_partitionInfo.get ());
  if (NULL != m_partitionInfo.get ())
    size.QuadPart = m_partitionInfo->PartitionLength.QuadPart;
  
  return size;
} // getVolumeSize

ULONG SafeVolume::getBytesPerSector () const
{
  ULONG size = 0;
  
#ifdef __ADVANCED_DISK_FORMAT__
  kassert (NULL != m_alignmentDescriptor.get ());
  if (NULL != m_alignmentDescriptor.get ())
	 size = m_alignmentDescriptor->BytesPerPhysicalSector;
#else
  kassert (NULL != m_volumeGeometry.get ());
  if (NULL != m_volumeGeometry.get ())
    size = m_volumeGeometry->Geometry.BytesPerSector;
#endif
  
  return size;
} // getBytesPerSector


//
// request handlers functions
//

NTSTATUS SafeVolume::onRead (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
//#if _DEBUG
//  PIO_STACK_LOCATION currentStack  = IoGetCurrentIrpStackLocation (pIrp);
//  ULONG              numberOfBytes = currentStack->Parameters.Read.Length;
//  LARGE_INTEGER      offset        = currentStack->Parameters.Read.ByteOffset;
//
//  DbgPrintMain(("\nSafeVolume::onRead (): [0] size = %u, offset = %08x%08x\n", numberOfBytes, offset.HighPart, offset.LowPart));  
//#endif  
  
  if (true == IsValidSPtr (m_volumeRqDispatcher))
    return m_volumeRqDispatcher->onRead (pDeviceObject, pIrp);
  return KFilterDevice::onRead (pDeviceObject, pIrp);
} // onRead

NTSTATUS SafeVolume::onWrite (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
//#if _DEBUG
//  PIO_STACK_LOCATION currentStack  = IoGetCurrentIrpStackLocation (pIrp);
//  ULONG              numberOfBytes = currentStack->Parameters.Write.Length;
//  LARGE_INTEGER      offset        = currentStack->Parameters.Write.ByteOffset;
//
//  DbgPrintMain(("\nSafeVolume::onWrite (): [0] size = %u, offset = %08x%08x\n", numberOfBytes, offset.HighPart, offset.LowPart));  
//#endif  

  if (true == IsValidSPtr (m_volumeRqDispatcher))
    return m_volumeRqDispatcher->onWrite (pDeviceObject, pIrp);
  return KFilterDevice::onWrite (pDeviceObject, pIrp);
} // onWrite

NTSTATUS SafeVolume::onDeviceControl (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
    switch (IoGetCurrentIrpStackLocation(pIrp)->Parameters.DeviceIoControl.IoControlCode)
    {
        case IOCTL_VOLUME_ONLINE:
        {
            NTSTATUS status = forwardIrpSynchronous (pDeviceObject, pIrp);
            IoCompleteRequest (pIrp, IO_NO_INCREMENT);

            if (false == isOnline ())      
                checkReady ();
            return status;
        }     
    }

    return KFilterDevice::onDeviceControl (pDeviceObject, pIrp);
} // onDeviceControl

NTSTATUS SafeVolume::onPnP (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  PIO_STACK_LOCATION irpStack = IoGetCurrentIrpStackLocation(pIrp);
  
  switch (irpStack->MinorFunction)
  {
    case IRP_MN_DEVICE_USAGE_NOTIFICATION:
         if (
                DeviceUsageTypeHibernation == irpStack->Parameters.UsageNotification.Type
             && TRUE == irpStack->Parameters.UsageNotification.InPath
            )
         {
DbgPrintMain (("\nSafeVolume::onPnP (%08x, %08x): reject Hibernate file\n", pDeviceObject, pIrp));
           if (ControlParameters::Mode::Active == m_volumeRqDispatcher->getCurrentMode ())
             return rejectRequest (pDeviceObject, pIrp, STATUS_INVALID_DEVICE_REQUEST, 0);
         }  
         break;
  }
  
  return KFilterDevice::onPnP (pDeviceObject, pIrp);
} // onPnP

NTSTATUS SafeVolume::onFlushBuffer (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
//#pragma message (__WARNING__ "!!!!!!!!!!!!!! BUG !!!!!!!!!!!!!!!! safe volume - flush don`t work - check SafeVolume::onFlushBuffer => VolumeRequestDispatcher::onFlush => JournalVolume::flush")
//DbgPrintMain (("\nSafeVolume::onFlushBuffer (%08x, %08x)\n", pDeviceObject, pIrp));
  if (true == IsValidSPtr (m_volumeRqDispatcher))
    return m_volumeRqDispatcher->onFlush (pDeviceObject, pIrp);
  return KFilterDevice::onFlushBuffer (pDeviceObject, pIrp);
} // onFlush

NTSTATUS SafeVolume::onStartDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
//DbgPrintMain (("\nSafeVolume::onStartDevice (%08x, %08x)\n", pDeviceObject, pIrp));
  //return KFilterDevice::onStartDevice (pDeviceObject, pIrp);
  NTSTATUS status = forwardIrpSynchronous (pDeviceObject, pIrp);
DbgPrintMain (("\nSafeVolume::onStartDevice (%08x, %08x): status = %08x\n", pDeviceObject, pIrp, status));
  syncSettingFilterWithTarget (m_pDeviceObject, m_pLowerDeviceObject);
  IoCompleteRequest (pIrp, IO_NO_INCREMENT);
  return status;
} // onStartDevice

NTSTATUS SafeVolume::onRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
#pragma message (__WARNING__ "_fixup_ SafeVolume::onRemoveDevice () - safe delete object")
DbgPrintMain (("\nSafeVolume::onRemoveDevice (%08x, %08x)\n", pDeviceObject, pIrp));
  if (true == IsValidSPtr (m_volumeRqDispatcher))
    m_volumeRqDispatcher->setSafeVolume (PtrToSafeVolume (NULL), L"");
  return KFilterDevice::onRemoveDevice (pDeviceObject, pIrp);
} // onRemoveDevice

NTSTATUS SafeVolume::onShutdown (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
DbgPrintMain (("\nSafeVolume::onShutdown (%08x, %08x)\n", pDeviceObject, pIrp));
  if (true == IsValidSPtr (m_volumeRqDispatcher))
    m_volumeRqDispatcher->onShutdown (pDeviceObject, pIrp);
  return KFilterDevice::onShutdown (pDeviceObject, pIrp);
} // onShutdown

NTSTATUS SafeVolume::onCompleteRead (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
//DbgPrintMain (("\nSafeVolume::onCompleteRead (%08x, %08x)\n", pDeviceObject, pIrp));
  //syncSettingFilterWithTarget (m_pDeviceObject, m_pLowerDeviceObject);
  //return KFilterDevice::onCompleteStartDevice (pDeviceObject, pIrp, pUserContext);
  if (NULL != pUserContext)
  {
    if (NULL != pIrp->UserIosb)  
      *(pIrp->UserIosb) = (pIrp->IoStatus);

    //MmUnlockPages (pIrp->MdlAddress);
    //IoFreeMdl (pIrp->MdlAddress);
    if (pIrp->MdlAddress != NULL) 
    {
      for (PMDL mdl = pIrp->MdlAddress, nextMdl; mdl != NULL; mdl = nextMdl) 
      {
        nextMdl = mdl->Next;
        MmUnlockPages (mdl); 
        IoFreeMdl (mdl); // This function will also unmap pages.
      }
      pIrp->MdlAddress = NULL;
    }


    KEvent* event = static_cast <KEvent*> (pUserContext->m_handlerContext->m_context);
    if (NULL != event)
      event->Set (IO_NO_INCREMENT, false);
      
    IoFreeIrp (pIrp);  

    return STATUS_MORE_PROCESSING_REQUIRED;
  }

  return KFilterDevice::onCompleteRead (pDeviceObject, pIrp, pUserContext);
} // onCompleteRead

NTSTATUS SafeVolume::onCompleteWrite (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
//DbgPrintMain (("\nSafeVolume::onCompleteWrite (%08x, %08x)\n", pDeviceObject, pIrp));
  //syncSettingFilterWithTarget (m_pDeviceObject, m_pLowerDeviceObject);
  //return KFilterDevice::onCompleteStartDevice (pDeviceObject, pIrp, pUserContext);
  if (NULL != pUserContext)
  {
    if (NULL != pIrp->UserIosb)  
      *(pIrp->UserIosb) = (pIrp->IoStatus);

    //MmUnlockPages (pIrp->MdlAddress);
    //IoFreeMdl (pIrp->MdlAddress);
    if (pIrp->MdlAddress != NULL) 
    {
      for (PMDL mdl = pIrp->MdlAddress, nextMdl; mdl != NULL; mdl = nextMdl) 
      {
        nextMdl = mdl->Next;
        MmUnlockPages (mdl); 
        IoFreeMdl (mdl); // This function will also unmap pages.
      }
      pIrp->MdlAddress = NULL;
    }


    KEvent* event = static_cast <KEvent*> (pUserContext->m_handlerContext->m_context);
    if (NULL != event)
      event->Set (IO_NO_INCREMENT, false);
      
    IoFreeIrp (pIrp);  

    return STATUS_MORE_PROCESSING_REQUIRED;
  }
  
  return KFilterDevice::onCompleteWrite (pDeviceObject, pIrp, pUserContext);
} // onCompleteWrite

NTSTATUS SafeVolume::onCompleteDeviceControl (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
  if (NULL != pUserContext)
  {
    switch (pUserContext->m_CurrentIrpStack.Parameters.DeviceIoControl.IoControlCode)
    {
      //case 0x0056c008:
      case IOCTL_VOLUME_ONLINE:
      {
           KEvent* event = static_cast <KEvent*> (pUserContext->m_handlerContext->m_context);
           if (NULL != event)
             event->Set (IO_NO_INCREMENT, false);
           return STATUS_MORE_PROCESSING_REQUIRED;
      }     
    }
  }
  
  return KFilterDevice::onCompleteDeviceControl (pDeviceObject, pIrp, pUserContext);
} // onCompleteDeviceControl

NTSTATUS SafeVolume::onCompleteStartDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
DbgPrintMain (("\nSafeVolume::onCompleteStartDevice (%08x, %08x)\n", pDeviceObject, pIrp));
  //syncSettingFilterWithTarget (m_pDeviceObject, m_pLowerDeviceObject);
  //return KFilterDevice::onCompleteStartDevice (pDeviceObject, pIrp, pUserContext);
  if (NULL != pUserContext)
  {
    KEvent* event = static_cast <KEvent*> (pUserContext->m_handlerContext->m_context);
    if (NULL != event)
    {
      event->Set (IO_NO_INCREMENT, false);
      return STATUS_MORE_PROCESSING_REQUIRED;
    } 
  }
  
  return KFilterDevice::onCompleteStartDevice (pDeviceObject, pIrp, pUserContext);
} // onCompleteStartDevice

NTSTATUS SafeVolume::onCompleteRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
DbgPrintMain (("\nSafeVolume::onCompleteRemoveDevice (%08x, %08x)\n", pDeviceObject, pIrp));
    if (true == m_bDeleteDeviceObject.CompareExchange (1, 1))
        detach ();
#pragma message (__WARNING__ "_fixup_ SafeVolume::onCompleteRemoveDevice implement delete filter device on remove pnp device")  
    m_ptrDriver->onRemoveDevice (m_pDeviceObject, m_pTargetDeviceObject);
    return KFilterDevice::onCompleteRemoveDevice (pDeviceObject, pIrp, pUserContext);
} // onCompleteRemoveDevice

void SafeVolume::syncSettingFilterWithTarget (PDEVICE_OBJECT pDeviceObject, PDEVICE_OBJECT pLowerDeviceObject)
{
  ULONG propFlags = pLowerDeviceObject->Flags & FILTER_DEVICE_PROPOGATE_FLAGS;
  pDeviceObject->Flags |= propFlags;

  propFlags = pLowerDeviceObject->Characteristics & FILTER_DEVICE_PROPOGATE_CHARACTERISTICS;
  pDeviceObject->Characteristics |= propFlags;
} // syncSettingFilterWithTarget

NTSTATUS SafeVolume::forwardIrpSynchronous (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  KEvent event (NotificationEvent, false);
  
  IoCopyCurrentIrpStackLocationToNext (pIrp);
  setIrpCompletion (pIrp, PtrToKHandlerContext (new KHandlerContext (m_pDeviceObject, &event)), SL_INVOKE_ON_CANCEL | SL_INVOKE_ON_ERROR | SL_INVOKE_ON_SUCCESS);
  NTSTATUS status = IoCallDriver (m_pLowerDeviceObject, pIrp);
  
  if (status == STATUS_PENDING) 
  {
    event.Wait ();
    status = pIrp->IoStatus.Status;
  }
  
  return status;
} // forwardIrpSynchronous

NTSTATUS SafeVolume::rejectRequest (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, IN NTSTATUS status, IN ULONG info)
{
  pIrp->IoStatus.Status      = status;
  pIrp->IoStatus.Information = info;
  IoCompleteRequest (pIrp, IO_NO_INCREMENT);
  return status;
} // rejectRequest

void SafeVolume::checkReady ()
{
    LONG value = 0;
  
    if (1 == (value = m_volumeReady.Increment ()))
    {
        m_volumeGeometry = volume_support::queryVolumeGeometry (m_pLowerDeviceObject);
        m_partitionInfo  = volume_support::queryPartitionInfo (m_pLowerDeviceObject);
#ifdef __ADVANCED_DISK_FORMAT__
		m_alignmentDescriptor = volume_support::get_alignment_descriptor_by_storage_property (m_pLowerDeviceObject);
#endif
        
        if (NULL != m_volumeGeometry.get () && NULL != m_partitionInfo.get ()
#ifdef __ADVANCED_DISK_FORMAT__
			&& NULL != m_alignmentDescriptor.get ()
#endif
			)
        {
//////////////////////////////////////////////////////
//            wstring safeVolumeName = KQuerySymLinkTargetName (L"\\device\\harddisk1\\partition1");
//            transform (safeVolumeName.begin (), safeVolumeName.end (), safeVolumeName.begin (), tolower ());
//
//            if (true == IsValidSPtr (KLogger::Instance ()))
//            {
//                wstring msg (L"SafeVolume::checkReady (): safeVolumeName = ");
//                KLogger::Instance ()->log (Severe, (msg + safeVolumeName).c_str ());
//            }
//////////////////////////////////////////////////////
        
            m_volumeReady.Increment ();
            on_volume_ready ();
        }
        else
        {
            m_volumeReady.Decrement ();
        }
    }
    else
    {
        m_volumeReady.Decrement ();
    }
  
//  if (NULL == m_volumeGeometry)
//  {
//    DISK_GEOMETRY_EX* geometry = volume_support::queryVolumeGeometry (m_pLowerDeviceObject);
//    if (NULL != geometry)
//    {
//      void* prevValue = InterlockedCompareExchangePointer (reinterpret_cast<volatile PVOID*> (&m_volumeGeometry), geometry, NULL);
//      if (NULL != prevValue)
//        delete[] reinterpret_cast <char*> (geometry);
//      else
//        value = m_volumeReady.Increment ();  
//    }
//  }  
//  
//  if (NULL == m_partitionInfo)
//  {
//    PARTITION_INFORMATION_EX* partition = volume_support::queryPartitionInfo (m_pLowerDeviceObject);
//    if (NULL != partition)
//    {
//      void* prevValue = InterlockedCompareExchangePointer (reinterpret_cast<volatile PVOID*> (&m_partitionInfo), partition, NULL);
//      if (NULL != prevValue)
//      {
//        delete[] reinterpret_cast <char*> (partition);
//      }  
//      else
//      {
//        if (PARTITION_STYLE_MBR == m_partitionInfo->PartitionStyle)
//          value = m_volumeReady.Increment ();    
//        else
//          DbgPrintMain (("\nSafeVolume::checkReady (): INVALID partition style!!!\n"));      
//      }  
//    }
//  }  
//                  
//  if (2 == value)
//  {
//    m_volumeRqDispatcher->onVolumeReady ();  
////    if (
////          NULL != m_pTargetDeviceObject->Vpb 
////       && m_pTargetDeviceObject == m_pTargetDeviceObject->Vpb->RealDevice
////      )
////    {
////DbgPrintMain (("\nset new volume device\n"));    
////      m_pTargetDeviceObject->Vpb->RealDevice = m_pDeviceObject;
////    }
//  }  
} // checkReady


