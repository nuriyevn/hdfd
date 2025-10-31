//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     journalvolume.cpp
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
#include <kclass/kutils.h>

#pragma warning(push, 3)
#include <ntddvol.h>
#pragma warning(pop)

#include "volumerequestdispatcher.h"
#include "journalvolume.h"

#include <kclass/kutils.h>

#include <string>
#include <algorithm>

//#define ENABLE_CHECK_ACTIVE_MODE 1

#if (ENABLE_CHECK_ACTIVE_MODE)
  #pragma message (__WARNING__ "journal volume - enable check active mode")
#else
  #pragma message (__WARNING__ "journal volume - disable check active mode (all direct irp-s reject)")
#endif  

using namespace kclass;
using namespace std;

JournalVolume::JournalVolume (
    const PtrToKRequestDispatcher& dispatcher, 
    PDEVICE_OBJECT pTargetDeviceObject, 
    const PtrToVolumeRequestDispatcher& volumeRqDispatcher
    )
    : KFilterDevice (dispatcher, pTargetDeviceObject, 0, FILE_DEVICE_DISK, FILE_DEVICE_SECURE_OPEN, false, NULL, NULL),
      m_volumeRqDispatcher (volumeRqDispatcher),
      m_volumeGeometry (NULL),
      m_partitionInfo (NULL)//,
//      m_volume_file_object (NULL)
{
    kassert (true == IsValidSPtr (m_volumeRqDispatcher));
    if (NULL != m_pDeviceObject)
    {
        m_pDeviceObject->Flags |= DO_DIRECT_IO;  
        m_pDeviceObject->Characteristics |= FILE_READ_ONLY_DEVICE;
        m_pDeviceObject->AlignmentRequirement = m_pTargetDeviceObject->AlignmentRequirement;
    }  
} // JournalVolume

JournalVolume::JournalVolume (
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
        m_pDeviceObject->Characteristics |= FILE_READ_ONLY_DEVICE;
        m_pDeviceObject->AlignmentRequirement = m_pTargetDeviceObject->AlignmentRequirement;
    }
    
    if (NULL != m_volumeGeometry.get () && NULL != m_partitionInfo.get ())
        m_volumeReady = 2;
} // JournalVolume

JournalVolume::JournalVolume (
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
        m_pDeviceObject->Characteristics |= FILE_READ_ONLY_DEVICE;
        m_pDeviceObject->AlignmentRequirement = m_pTargetDeviceObject->AlignmentRequirement;
    }
    
    if (NULL != m_volumeGeometry.get () && NULL != m_partitionInfo.get ())
        m_volumeReady = 2;
} // JournalVolume

JournalVolume::~JournalVolume ()
{

} // ~JournalVolume

bool JournalVolume::isOnline ()
{
  return (2 <= m_volumeReady.Value ());
} // isOnline

bool JournalVolume::isReadyToDestroy () const
{
  return true;
} // isReadyToDestroy

const wstring& JournalVolume::getName () const
{
    return m_strTargetDeviceName;
} // getName

void JournalVolume::on_volume_ready ()
{
    if (true == isOnline ())
        m_volumeRqDispatcher->onVolumeReady ();
} // on_volume_ready

NTSTATUS JournalVolume::read (void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp)
{
//DbgPrintMain (("\nJournalVolume::read (%08x, %08x, %08x%08x)\n", buffer, numberOfBytesToRead, startingOffset.HighPart, startingOffset.LowPart));
  NTSTATUS          status = STATUS_INSUFFICIENT_RESOURCES;
  PIRP              irp;
  KEvent            event (NotificationEvent, false);
  IO_STATUS_BLOCK   localIosb;
  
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
        DbgPrintMain (("\nJournalVolume::read (%08x, %08x, %08x%08x): status = %08x\n", buffer, numberOfBytesToRead, startingOffset.HighPart, startingOffset.LowPart, status));    
    }    
  } // if (NULL != irp)

//DbgPrintMain (("\nJournalVolume::read (%08x, %08x, %08x%08x): status = %08x\n", buffer, numberOfBytesToRead, startingOffset.HighPart, startingOffset.LowPart, status));    
  return status;
} // read

NTSTATUS JournalVolume::write (void* buffer, ULONG& numberOfBytesToWrite, const LARGE_INTEGER& startingOffset, PIRP originalIrp)
{
//DbgPrintMain (("\nJournalVolume::write (%08x, %08x, %08x%08x)\n", buffer, numberOfBytesToWrite, startingOffset.HighPart, startingOffset.LowPart));
  NTSTATUS          status = STATUS_INSUFFICIENT_RESOURCES;
  PIRP              irp;
  KEvent            event (NotificationEvent, false);
  IO_STATUS_BLOCK   localIosb;
  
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
        DbgPrintMain (("\nJournalVolume::write (%08x, %08x, %08x%08x): status = %08x\n", buffer, numberOfBytesToWrite, startingOffset.HighPart, startingOffset.LowPart, status));
    }
  } // if (NULL != irp)

//DbgPrintMain (("\nJournalVolume::write (%08x, %08x, %08x%08x): status = %08x\n", buffer, numberOfBytesToWrite, startingOffset.HighPart, startingOffset.LowPart, status));    
  return status;
} // write

NTSTATUS JournalVolume::flush (IN PIRP originalIrp)
{
//DbgPrintMain (("\nJournalVolume::flush ()"));    

//#pragma message (__WARNING__ "JournalVolume::flush disabled")
//    return STATUS_SUCCESS;

    if (false == isOnline ())
    {
DbgPrintMain (("\nJournalVolume::flush (): volume offline"));
        return STATUS_SUCCESS;
    }

    NTSTATUS          status = STATUS_INSUFFICIENT_RESOURCES;
    PIRP              irp;
    KEvent            event (NotificationEvent, false);
    IO_STATUS_BLOCK   localIosb;
    
    irp = IoAllocateIrp (m_pLowerDeviceObject->StackSize, FALSE);
    kassert (NULL != irp);
//DbgPrintMain (("\nJournalVolume::flush (): flush irp = %08x, device = %08x", irp, m_pLowerDeviceObject));
    if (NULL != irp)
    {
        irp->UserIosb  = &localIosb;
        irp->UserEvent = NULL;
        
        irp->Tail.Overlay.Thread             = PsGetCurrentThread ();
        irp->Tail.Overlay.OriginalFileObject = NULL;
        irp->RequestorMode                   = KernelMode;

        PIO_STACK_LOCATION currentStack     = IoGetNextIrpStackLocation (irp);
        
        currentStack->DeviceObject = m_pLowerDeviceObject;
        currentStack->FileObject   = NULL;//m_volume_file_object;

        currentStack->MajorFunction = IRP_MJ_FLUSH_BUFFERS;
        //    (currentStack->Flags) |= SL_OVERRIDE_VERIFY_VOLUME;

        setIrpCompletion (irp, PtrToKHandlerContext (new KHandlerContext (m_pDeviceObject, &event)), SL_INVOKE_ON_CANCEL | SL_INVOKE_ON_ERROR | SL_INVOKE_ON_SUCCESS);
        status = IoCallDriver (m_pLowerDeviceObject, irp);
//DbgPrintMain (("\nJournalVolume::flush (): IoCallDriver = %08x", status));
        if (STATUS_PENDING == status) 
            event.Wait ();  

        status = localIosb.Status;

        kassert (STATUS_SUCCESS == status);
    } // if (NULL != irp)
    
//DbgPrintMain (("\nJournalVolume::flush (): end"));
    return status;
} // flush

LARGE_INTEGER JournalVolume::getVolumeSize () const
{
  LARGE_INTEGER size;

  size.QuadPart = 0;
  
  kassert (NULL != m_partitionInfo.get ());
  if (NULL != m_partitionInfo.get ())
    size.QuadPart = m_partitionInfo->PartitionLength.QuadPart;
  
  return size;
} // getVolumeSize

ULONG JournalVolume::getBytesPerSector () const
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

NTSTATUS JournalVolume::onRead (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
#if (ENABLE_CHECK_ACTIVE_MODE)
  if (ControlParameters::Mode::Active == m_volumeRqDispatcher->getCurrentMode ())
    return rejectRequest (pDeviceObject, pIrp, STATUS_INVALID_DEVICE_REQUEST, 0);
  return KFilterDevice::onRead (pDeviceObject, pIrp);
#else
  return rejectRequest (pDeviceObject, pIrp, STATUS_INVALID_DEVICE_REQUEST, 0);
#endif
} // onRead

NTSTATUS JournalVolume::onWrite (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
#if (ENABLE_CHECK_ACTIVE_MODE)
  if (ControlParameters::Mode::Active == m_volumeRqDispatcher->getCurrentMode ())
    return rejectRequest (pDeviceObject, pIrp, STATUS_INVALID_DEVICE_REQUEST, 0);
  return KFilterDevice::onWrite (pDeviceObject, pIrp);  
#else
  return rejectRequest (pDeviceObject, pIrp, STATUS_INVALID_DEVICE_REQUEST, 0);
#endif
} // onWrite

NTSTATUS JournalVolume::onDeviceControl (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
//DbgPrintMain (("\nJournalVolume::onIrpDispatch (%08x, %08x): mj = %04x, mn = %04x, ctl = %08x\n", pDeviceObject, pIrp, pIrpStack->MajorFunction, pIrpStack->MinorFunction, pIrpStack->Parameters.DeviceIoControl.IoControlCode));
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
    case IOCTL_DISK_SET_PARTITION_INFO:
    case IOCTL_DISK_SET_PARTITION_INFO_EX:
#if (ENABLE_CHECK_ACTIVE_MODE)
         if (ControlParameters::Mode::Active == m_volumeRqDispatcher->getCurrentMode ())
#endif
           return rejectRequest (pDeviceObject, pIrp, STATUS_MEDIA_WRITE_PROTECTED, 0);
         break;  
    case IOCTL_DISK_FORMAT_TRACKS:
    //case IOCTL_DISK_REASSIGN_BLOCKS:
    case IOCTL_DISK_SET_DRIVE_LAYOUT:
    case IOCTL_DISK_SET_DRIVE_LAYOUT_EX:
    case IOCTL_DISK_FORMAT_TRACKS_EX:
#if (ENABLE_CHECK_ACTIVE_MODE)
         if (ControlParameters::Mode::Active == m_volumeRqDispatcher->getCurrentMode ())
#endif
           return rejectRequest (pDeviceObject, pIrp, STATUS_INVALID_DEVICE_REQUEST, 0);
         break;  
    case IOCTL_DISK_IS_WRITABLE:
#if (ENABLE_CHECK_ACTIVE_MODE)
         if (ControlParameters::Mode::Active == m_volumeRqDispatcher->getCurrentMode ())
#endif
           return rejectRequest (pDeviceObject, pIrp, STATUS_MEDIA_WRITE_PROTECTED, 0);
         break;  
  }
  
  return KFilterDevice::onDeviceControl (pDeviceObject, pIrp);
} // onDeviceControl


NTSTATUS JournalVolume::onPnP (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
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
#if (ENABLE_CHECK_ACTIVE_MODE)
           if (ControlParameters::Mode::Active == m_volumeRqDispatcher->getCurrentMode ())
#endif
             return rejectRequest (pDeviceObject, pIrp, STATUS_INVALID_DEVICE_REQUEST, 0);
         }  
         break;
  }
  
  return KFilterDevice::onPnP (pDeviceObject, pIrp);
} // onPnP

NTSTATUS JournalVolume::onStartDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
//DbgPrintMain (("\nJournalVolume::onStartDevice (%08x, %08x)\n", pDeviceObject, pIrp));
  //return KFilterDevice::onStartDevice (pDeviceObject, pIrp);
  NTSTATUS status = forwardIrpSynchronous (pDeviceObject, pIrp);
DbgPrintMain (("\nJournalVolume::onStartDevice (%08x, %08x): status = %08x\n", pDeviceObject, pIrp, status));
  syncSettingFilterWithTarget (m_pDeviceObject, m_pLowerDeviceObject);
  IoCompleteRequest (pIrp, IO_NO_INCREMENT);
  return status;
} // onStartDevice

NTSTATUS JournalVolume::onRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
#pragma message (__WARNING__ "_fixup_ JournalVolume::onRemoveDevice () - safe delete object")
DbgPrintMain (("\nJournalVolume::onRemoveDevice (%08x, %08x)\n", pDeviceObject, pIrp));
  if (true == IsValidSPtr (m_volumeRqDispatcher))
    m_volumeRqDispatcher->setJournalVolume (PtrToJournalVolume (NULL), L"");
  return KFilterDevice::onRemoveDevice (pDeviceObject, pIrp);
} // onRemoveDevice

NTSTATUS JournalVolume::onCompleteRead (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
  if (NULL != pUserContext)
  {
    if (NULL != pIrp->UserIosb)  
      *(pIrp->UserIosb) = (pIrp->IoStatus);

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

NTSTATUS JournalVolume::onCompleteWrite (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
  if (NULL != pUserContext)
  {
    if (NULL != pIrp->UserIosb)  
      *(pIrp->UserIosb) = (pIrp->IoStatus);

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

NTSTATUS JournalVolume::onCompleteFlushBuffer (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
//DbgPrintMain (("\nJournalVolume::onCompleteFlush (%08x, %08x)", pDeviceObject, pIrp));
  if (NULL != pUserContext)
  {
//DbgPrintMain (("\nJournalVolume::onCompleteFlush (%08x, %08x): MY CONTEXT", pDeviceObject, pIrp));  
    if (NULL != pIrp->UserIosb)  
      *(pIrp->UserIosb) = (pIrp->IoStatus);

    KEvent* event = static_cast <KEvent*> (pUserContext->m_handlerContext->m_context);
    if (NULL != event)
      event->Set (IO_NO_INCREMENT, false);
      
    IoFreeIrp (pIrp);  

    return STATUS_MORE_PROCESSING_REQUIRED;
  }
  return KFilterDevice::onCompleteFlushBuffer (pDeviceObject, pIrp, pUserContext);
} // onCompleteFlush

NTSTATUS JournalVolume::onCompleteDeviceControl (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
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

NTSTATUS JournalVolume::onCompleteStartDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
DbgPrintMain (("\nJournalVolume::onCompleteStartDevice (%08x, %08x)\n", pDeviceObject, pIrp));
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

NTSTATUS JournalVolume::onCompleteRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
DbgPrintMain (("\nJournalVolume::onCompleteRemoveDevice (%08x, %08x)\n", pDeviceObject, pIrp));
    if (true == m_bDeleteDeviceObject.CompareExchange (1, 1))
        detach ();
#pragma message (__WARNING__ "_fixup_ JournalVolume::onCompleteRemoveDevice implement delete filter device on remove pnp device")  
    m_ptrDriver->onRemoveDevice (m_pDeviceObject, m_pTargetDeviceObject);
    return KFilterDevice::onCompleteRemoveDevice (pDeviceObject, pIrp, pUserContext);
} // onCompleteRemoveDevice

void JournalVolume::syncSettingFilterWithTarget (PDEVICE_OBJECT pDeviceObject, PDEVICE_OBJECT pLowerDeviceObject)
{
  ULONG propFlags = pLowerDeviceObject->Flags & FILTER_DEVICE_PROPOGATE_FLAGS;
  pDeviceObject->Flags |= propFlags;

  propFlags = pLowerDeviceObject->Characteristics & FILTER_DEVICE_PROPOGATE_CHARACTERISTICS;
  pDeviceObject->Characteristics |= propFlags;
} // syncSettingFilterWithTarget

NTSTATUS JournalVolume::forwardIrpSynchronous (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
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

NTSTATUS JournalVolume::rejectRequest (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, IN NTSTATUS status, IN ULONG info)
{
  pIrp->IoStatus.Status      = status;
  pIrp->IoStatus.Information = info;
  IoCompleteRequest (pIrp, IO_NO_INCREMENT);
  return status;
} // rejectRequest

void JournalVolume::checkReady ()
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

//    if (NULL == m_volumeGeometry)
//    {
//        DISK_GEOMETRY_EX* geometry = volume_support::queryVolumeGeometry (m_pLowerDeviceObject);
//        if (NULL != geometry)
//        {
//            void* prevValue = InterlockedCompareExchangePointer (reinterpret_cast<volatile PVOID*> (&m_volumeGeometry), geometry, NULL);
//            if (NULL != prevValue)
//                delete[] reinterpret_cast <char*> (geometry);
//            else
//                value = m_volumeReady.Increment ();  
//        }
//    }  
//
//    if (NULL == m_partitionInfo)
//    {
//        PARTITION_INFORMATION_EX* partition = volume_support::queryPartitionInfo (m_pLowerDeviceObject);
//        if (NULL != partition)
//        {
//            void* prevValue = InterlockedCompareExchangePointer (reinterpret_cast<volatile PVOID*> (&m_partitionInfo), partition, NULL);
//            if (NULL != prevValue)
//            {
//                delete[] reinterpret_cast <char*> (partition);
//            }  
//            else
//            {
//                if (PARTITION_STYLE_MBR == m_partitionInfo->PartitionStyle)
//                    value = m_volumeReady.Increment ();    
//                else
//                    DbgPrintMain (("\nJournalVolume::checkReady (): INVALID partition style!!!\n"));        
//            }  
//        }
//    }  
//
//    if (2 == value)
//    {
////        UNICODE_STRING    uni_device_name;
////        PDEVICE_OBJECT    dev_obj = NULL;
////        NTSTATUS          status = STATUS_SUCCESS;
////
////DbgPrintMain (("\nJournalVolume::checkReady (): low_dev_obj = %08x, target_dev_obj = %08x, name = %S", m_pLowerDeviceObject, m_pTargetDeviceObject, m_strTargetDeviceName.c_str ()));
////
////        if (0 < m_strTargetDeviceName.size ())
////        {
////            wstring dev_name;
////            
////            dev_name.append (m_strTargetDeviceName);
////            
////            KFile file;
////            if (STATUS_SUCCESS == (status = file.create (dev_name.c_str (), NULL, FILE_ALL_ACCESS, OBJ_CASE_INSENSITIVE, 0, 0, FILE_OPEN, FILE_SYNCHRONOUS_IO_NONALERT, NULL)))
////            {
////                status = ObReferenceObjectByHandle (file.handle (), 0, NULL, KernelMode, reinterpret_cast<PVOID*> (&m_volume_file_object), NULL);
////                file.close ();
////            }
////            
//////            RtlInitUnicodeString(&uni_device_name, dev_name.c_str ()); 
//////            status = IoGetDeviceObjectPointer (&uni_device_name, FILE_ALL_ACCESS, &m_volume_file_object, &dev_obj);
////        }
////
////DbgPrintMain (("\nJournalVolume::checkReady (): status = %08x, gets dev_obj = %08x, file_obj = %08x", status, dev_obj, m_volume_file_object));
////
//        m_volumeRqDispatcher->onVolumeReady ();  
//    }
} // checkReady

