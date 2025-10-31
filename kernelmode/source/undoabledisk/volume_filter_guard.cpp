#include "version.h"

#include <kclass/kiomanagerobjects.h>
#include <kclass/kutils.h>

#pragma warning(push, 3)
#include <ntddvol.h>
#pragma warning(pop)

#include "safevolume.h"
#include "journalvolume.h"
#include "file_journal_volume.h"
#include "volumesupport.h"

#include "volume_filter_guard.h"

using namespace kclass;
using namespace std;

using kclass::sguard::scope_guard;
using kclass::sguard::make_guard;

volume_filter_guard::volume_filter_guard (
    const PtrToKRequestDispatcher& dispatcher, 
    PDEVICE_OBJECT pTargetDeviceObject, 
    config_set_t& config_set
    )
    : KFilterDevice (dispatcher, pTargetDeviceObject, 0, FILE_DEVICE_DISK, FILE_DEVICE_SECURE_OPEN, false, NULL, NULL),
      m_config_set (config_set),
      m_volume_ready (false),
      m_volume_online (0),
      m_volume_geometry (NULL),
      m_partition_info (NULL)
{
    if (NULL != m_pDeviceObject)
    {
        m_pDeviceObject->Flags |= DO_DIRECT_IO;  
        m_pDeviceObject->AlignmentRequirement = m_pTargetDeviceObject->AlignmentRequirement;
    }  
} // volume_filter_guard

volume_filter_guard::~volume_filter_guard ()
{

} // ~volume_filter_guard

bool volume_filter_guard::is_volume_ready () const
{
    return m_volume_ready;
} // isOnline

void volume_filter_guard::get_name (wstring& name) const
{
    getTargetDeviceName (name);
} // getName

LARGE_INTEGER volume_filter_guard::get_volume_size () const
{
    LARGE_INTEGER size;
  
    size.QuadPart = 0;
    
    kassert (NULL != m_partition_info.get ());
    if (NULL != m_partition_info.get ())
        size.QuadPart = m_partition_info->PartitionLength.QuadPart;
    
    return size;
} // getVolumeSize

ULONG volume_filter_guard::get_bytes_per_sector () const
{
    ULONG size = 0;
    
#ifdef __ADVANCED_DISK_FORMAT__
	kassert (NULL != m_alignment_descriptor.get ());
	if (NULL != m_alignment_descriptor.get ())
		size = m_alignment_descriptor->BytesPerPhysicalSector;
#else
    kassert (NULL != m_volume_geometry.get ());
    if (NULL != m_volume_geometry.get ())
        size = m_volume_geometry->Geometry.BytesPerSector;
#endif

    return size;
} // getBytesPerSector

//
// request handlers functions
//

//NTSTATUS volume_filter_guard::onRead (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
//{
////    return rejectRequest (pDeviceObject, pIrp, STATUS_INVALID_DEVICE_REQUEST, 0);
//
//    if (false == m_volume_ready)
//        DbgPrintMain (("\nvolume_filter_guard::onRead (): !!!!!!!!!!!!!!! operation before init !!!!!!!!!!!!!!!!!"));
//    //else
//    //    DbgPrintMain (("\nvolume_filter_guard::onRead (): !!!!!!!!!!!!!!! operation after init !!!!!!!!!!!!!!!!!"));
//        
//    return KFilterDevice::onRead (pDeviceObject, pIrp);
//} // onRead
//
//NTSTATUS volume_filter_guard::onWrite (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
//{
////    return rejectRequest (pDeviceObject, pIrp, STATUS_INVALID_DEVICE_REQUEST, 0);
//
//    if (false == m_volume_ready)
//        DbgPrintMain (("\nvolume_filter_guard::onWrite (): !!!!!!!!!!!!!!! operation before init !!!!!!!!!!!!!!!!!"));
//    //else
//    //    DbgPrintMain (("\nvolume_filter_guard::onWrite (): !!!!!!!!!!!!!!! operation after init !!!!!!!!!!!!!!!!!"));
//
//    return KFilterDevice::onWrite (pDeviceObject, pIrp);
//} // onWrite

NTSTATUS volume_filter_guard::onDeviceControl (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
//DbgPrintMain (("\nvolume_filter_guard::onIrpDispatch (%08x, %08x): mj = %04x, mn = %04x, ctl = %08x\n", pDeviceObject, pIrp, pIrpStack->MajorFunction, pIrpStack->MinorFunction, pIrpStack->Parameters.DeviceIoControl.IoControlCode));
    switch (IoGetCurrentIrpStackLocation(pIrp)->Parameters.DeviceIoControl.IoControlCode)
    {
        case IOCTL_VOLUME_ONLINE:
        {
            NTSTATUS status = forwardIrpSynchronous (pDeviceObject, pIrp);
            IoCompleteRequest (pIrp, IO_NO_INCREMENT);
            
            init_volume ();       
            return status;
        }     
    }
    
    return KFilterDevice::onDeviceControl (pDeviceObject, pIrp);
} // onDeviceControl


NTSTATUS volume_filter_guard::onStartDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
    NTSTATUS status = forwardIrpSynchronous (pDeviceObject, pIrp);

DbgPrintMain (("\nvolume_filter_guard::onStartDevice (%08x, %08x): status = %08x\n", pDeviceObject, pIrp, status));
    
    syncSettingFilterWithTarget (m_pDeviceObject, m_pLowerDeviceObject);
    IoCompleteRequest (pIrp, IO_NO_INCREMENT);
    return status;
} // onStartDevice

NTSTATUS volume_filter_guard::onRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
#pragma message (__WARNING__ "_fixup_ volume_filter_guard::onRemoveDevice () - safe delete object")
DbgPrintMain (("\nvolume_filter_guard::onRemoveDevice (%08x, %08x)\n", pDeviceObject, pIrp));

    return KFilterDevice::onRemoveDevice (pDeviceObject, pIrp);
} // onRemoveDevice

//NTSTATUS volume_filter_guard::onCompleteRead (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
//{
//    if (NULL != pUserContext)
//    {
//        if (NULL != pIrp->UserIosb)  
//            *(pIrp->UserIosb) = (pIrp->IoStatus);
//        
//        if (pIrp->MdlAddress != NULL) 
//        {
//            for (PMDL mdl = pIrp->MdlAddress, nextMdl; mdl != NULL; mdl = nextMdl) 
//            {
//                nextMdl = mdl->Next;
//                MmUnlockPages (mdl); 
//                IoFreeMdl (mdl); // This function will also unmap pages.
//            }
//            pIrp->MdlAddress = NULL;
//        }
//        
//        
//        KEvent* event = static_cast <KEvent*> (pUserContext->m_handlerContext->m_context);
//        if (NULL != event)
//            event->Set (IO_NO_INCREMENT, false);
//          
//        IoFreeIrp (pIrp);  
//        
//        return STATUS_MORE_PROCESSING_REQUIRED;
//    }
//    return KFilterDevice::onCompleteRead (pDeviceObject, pIrp, pUserContext);
//} // onCompleteRead
//
//NTSTATUS volume_filter_guard::onCompleteWrite (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
//{
//    if (NULL != pUserContext)
//    {
//        if (NULL != pIrp->UserIosb)  
//            *(pIrp->UserIosb) = (pIrp->IoStatus);
//        
//        if (pIrp->MdlAddress != NULL) 
//        {
//            for (PMDL mdl = pIrp->MdlAddress, nextMdl; mdl != NULL; mdl = nextMdl) 
//            {
//                nextMdl = mdl->Next;
//                MmUnlockPages (mdl); 
//                IoFreeMdl (mdl); // This function will also unmap pages.
//            }
//            pIrp->MdlAddress = NULL;
//        }
//        
//        
//        KEvent* event = static_cast <KEvent*> (pUserContext->m_handlerContext->m_context);
//        if (NULL != event)
//            event->Set (IO_NO_INCREMENT, false);
//          
//        IoFreeIrp (pIrp);  
//        
//        return STATUS_MORE_PROCESSING_REQUIRED;
//    }
//    return KFilterDevice::onCompleteWrite (pDeviceObject, pIrp, pUserContext);
//} // onCompleteWrite
//
//NTSTATUS volume_filter_guard::onCompleteFlushBuffer (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
//{
////DbgPrintMain (("\nvolume_filter_guard::onCompleteFlush (%08x, %08x)", pDeviceObject, pIrp));
//    if (NULL != pUserContext)
//    {
////DbgPrintMain (("\nvolume_filter_guard::onCompleteFlush (%08x, %08x): MY CONTEXT", pDeviceObject, pIrp));  
//        if (NULL != pIrp->UserIosb)  
//            *(pIrp->UserIosb) = (pIrp->IoStatus);
//        
//        KEvent* event = static_cast <KEvent*> (pUserContext->m_handlerContext->m_context);
//        if (NULL != event)
//            event->Set (IO_NO_INCREMENT, false);
//          
//        IoFreeIrp (pIrp);  
//        
//        return STATUS_MORE_PROCESSING_REQUIRED;
//    }
//    return KFilterDevice::onCompleteFlushBuffer (pDeviceObject, pIrp, pUserContext);
//} // onCompleteFlush

NTSTATUS volume_filter_guard::onCompleteDeviceControl (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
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

NTSTATUS volume_filter_guard::onCompleteStartDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
DbgPrintMain (("\nvolume_filter_guard::onCompleteStartDevice (%08x, %08x)\n", pDeviceObject, pIrp));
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

NTSTATUS volume_filter_guard::onCompleteRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
DbgPrintMain (("\nvolume_filter_guard::onCompleteRemoveDevice (%08x, %08x)\n", pDeviceObject, pIrp));

    if (true == m_bDeleteDeviceObject.CompareExchange (1, 1))
        detach ();
#pragma message (__WARNING__ "_fixup_ volume_filter_guard::onCompleteRemoveDevice implement delete filter device on remove pnp device")  

    m_ptrDriver->onRemoveDevice (m_pDeviceObject, m_pTargetDeviceObject);
    return KFilterDevice::onCompleteRemoveDevice (pDeviceObject, pIrp, pUserContext);
} // onCompleteRemoveDevice

void volume_filter_guard::syncSettingFilterWithTarget (PDEVICE_OBJECT pDeviceObject, PDEVICE_OBJECT pLowerDeviceObject)
{
    ULONG propFlags = pLowerDeviceObject->Flags & FILTER_DEVICE_PROPOGATE_FLAGS;
    pDeviceObject->Flags |= propFlags;
  
    propFlags = pLowerDeviceObject->Characteristics & FILTER_DEVICE_PROPOGATE_CHARACTERISTICS;
    pDeviceObject->Characteristics |= propFlags;
} // syncSettingFilterWithTarget

NTSTATUS volume_filter_guard::forwardIrpSynchronous (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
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

NTSTATUS volume_filter_guard::rejectRequest (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, IN NTSTATUS status, IN ULONG info)
{
    pIrp->IoStatus.Status      = status;
    pIrp->IoStatus.Information = info;
    IoCompleteRequest (pIrp, IO_NO_INCREMENT);
    return status;
} // rejectRequest

void volume_filter_guard::init_volume ()
{
    if (false == fill_volume_info ())
        return;
        
    create_business_objects ();
} // init_volume

bool volume_filter_guard::fill_volume_info ()
{
    bool    result = false;
    
    if (1 == m_volume_online.Increment ())
    {
        ptr_to_disk_geometry_ex  geometry  = volume_support::queryVolumeGeometry (m_pLowerDeviceObject);
        ptr_to_partition_info_ex partition = volume_support::queryPartitionInfo (m_pLowerDeviceObject);
#ifdef __ADVANCED_DISK_FORMAT__
		ptr_to_alignment_descriptor descriptor = volume_support::get_alignment_descriptor_by_storage_property (m_pLowerDeviceObject);
#endif

        if (NULL != geometry.get () && NULL != partition.get ()
#ifdef __ADVANCED_DISK_FORMAT__
			&& NULL != descriptor.get ()
#endif
			)
        {
            m_volume_geometry = geometry;
            m_partition_info  = partition;
#ifdef __ADVANCED_DISK_FORMAT__
			m_alignment_descriptor = descriptor;
#endif
            
            m_volume_ready = result = true;

            //PtrToSafeVolume safeVol (new SafeVolume (KRequestHandler::PtrToKRequestDispatcher (Instance ()), m_pLowerDeviceObject, m_volumeRqDispatcher));
            //m_volumeRqDispatcher->setSafeVolume (safeVol);

            //m_volumeRqDispatcher->onVolumeReady ();
        }
        else
        {
            m_volume_online.Decrement ();
        }
    }
    else
    {
        m_volume_online.Decrement ();
    }
    
    return result;
} // fill_volume_info

void volume_filter_guard::create_business_objects ()
{
    wstring  phisDeviceName;

    KQueryObjectName (m_pTargetDeviceObject, phisDeviceName);
    transform (phisDeviceName.begin (), phisDeviceName.end (), phisDeviceName.begin (), tolower ());

    if (true == IsValidSPtr (KLogger::Instance ()))
        KLogger::Instance ()->log (Severe, 0, L"volume_filter_guard::create_business_objects: phisDeviceName = %s", phisDeviceName.c_str ());
    
    for (config_set_t::iterator i = m_config_set.begin (); i != m_config_set.end (); ++i)
    {
        ptr_to_undoable_config config = (*i).second;
        
        if (true == create_business_objects (phisDeviceName, config))
        {
            m_config = config;
            break;
        }
    } // for (...)
    
    //if (NULL == m_config.get ())
    //{ // unused volume, continue deferred irps
    //    ;
    //}
} // create_business_objects

bool volume_filter_guard::create_business_objects (const wstring& volume_name, ptr_to_undoable_config& config)
{
    wstring safe_volume_name = KQuerySymLinkTargetName (config->m_safe_volume_name);
    transform (safe_volume_name.begin (), safe_volume_name.end (), safe_volume_name.begin (), tolower ());

    if (true == IsValidSPtr (KLogger::Instance ()))
        KLogger::Instance ()->log (Severe, 0, L"volume_filter_guard::create_business_objects(): safeVolumeName = %s", safe_volume_name.c_str ());

    if (0 == volume_name.compare (safe_volume_name))
    {
        if (NULL != config->m_volume_req_dispatcher.get () && true == create_safe_volume (config))
        {
#ifndef _UD_FREEWARE_        
#if (XX_DRIVER_BUILD & 0xc000) == 0x0000
            size_t            disk_id_length = 0;
            ptr_to_byte_array disk_id        = get_disk_id (config->m_safe_volume_name, disk_id_length);
            
            if (NULL != disk_id.get ())
                config->m_volume_req_dispatcher->setUserIdentifier (disk_id, disk_id_length);
#elif (XX_DRIVER_BUILD & 0xc000) == 0x4000
            
#endif // XX_DRIVER_BUILD
#endif // _UD_FREEWARE_

            if (JournalInfo::JournalType::Limited_v2 == config->m_journal_factory.getJournalType ())
                create_virtual_journal_volume (config, config->m_volume_req_dispatcher->getSafeVolume ());
        }
        
        config->m_sync_init_timeout.UnLock ();
        
        return true;
    }
    else if (JournalInfo::JournalType::Limited_v2 != config->m_journal_factory.getJournalType ())
    { // JournalType::Limited_v2 - file journal created into safe journal block
        wstring journal_volume_name = KQuerySymLinkTargetName (config->m_journal_volume_name);
        transform (journal_volume_name.begin (), journal_volume_name.end (), journal_volume_name.begin (), tolower ());

        if (true == IsValidSPtr (KLogger::Instance ()))
            KLogger::Instance ()->log (Severe, 0, L"volume_filter_guard::create_business_objects(): journalVolumeName = %s", journal_volume_name.c_str ());

        if (0 == volume_name.compare (journal_volume_name))
        {
            if (NULL != config->m_volume_req_dispatcher.get ())
                create_journal_volume (config);
        
            config->m_sync_init_timeout.UnLock ();
            return true;
        }
    }
    
    return false;
} // create_business_objects

bool volume_filter_guard::create_safe_volume (ptr_to_undoable_config& config)
{
    bool result = false;
    
    m_timeout_thread = ptr_to_timeout_thread_t (new timeout_thread_t (make_thread_stub (this, &volume_filter_guard::timeout_thread, config)));
    if (NULL == m_timeout_thread.get () || false == m_timeout_thread->is_created ())
    {
        if (true == IsValidSPtr (KLogger::Instance ()))
            KLogger::Instance ()->log (Severe, "volume_filter_guard::create_safe_volume (): ERROR - timeout thread is not created");
        return false;
    }

    //ptr_to_safe_volume safeVol (
    //    new SafeVolume (
    //        KRequestHandler::PtrToKRequestDispatcher (KDriver::Instance ()), 
    //        m_pTargetDeviceObject, 
    //        config->m_volume_req_dispatcher,
    //        m_volume_geometry,
    //        m_partition_info
    //    )
    //);

    ptr_to_safe_volume safeVol (
        new SafeVolume (
            KRequestHandler::PtrToKRequestDispatcher (KDriver::Instance ()), 
            *this, 
            config->m_volume_req_dispatcher,
            m_volume_geometry,
            m_partition_info
        )
    );
    
    config->m_volume_req_dispatcher->setSafeVolume (safeVol, config->m_safe_volume_name);
    
    if (
           true == IsValidSPtr (safeVol)
        && true == KDriver::Instance ()->getHandlerResolver ()->addHandler (KHandlerResolver::PtrToKRequestHandler (safeVol), static_cast <PDEVICE_OBJECT> (safeVol->systemObject ()))   
//        && true == safeVol->attach () // need for new filter device only (see above new SafeVolume (...m_pTargetDeviceObject...))
       )
    {
        safeVol->on_volume_ready ();
        
        config->m_volume_created_counter.Increment ();
        
        if (true == IsValidSPtr (KLogger::Instance ()))
            KLogger::Instance ()->log (Severe, "volume_filter_guard::create_safe_volume (): create save volume filter SUCCESS");
        
        result = true;
    }
    else
    {
        if (true == IsValidSPtr (KLogger::Instance ()))
            KLogger::Instance ()->log (Severe, "volume_filter_guard::create_safe_volume (): create save volume filter ERROR");
    
        if (true == IsValidSPtr (safeVol))
            KDriver::Instance ()->getHandlerResolver ()->removeHandler (static_cast <PDEVICE_OBJECT> (safeVol->systemObject ()));
            
        config->m_volume_req_dispatcher->setSafeVolume (ptr_to_safe_volume (NULL), L"");
    }
    
    return result;
} // init_safe_volume

bool volume_filter_guard::create_journal_volume (ptr_to_undoable_config& config)
{
    bool result = false;
    
    //ptr_to_journal_volume journalVol (
    //    new JournalVolume (
    //        KRequestHandler::PtrToKRequestDispatcher (KDriver::Instance ()), 
    //        m_pTargetDeviceObject, 
    //        config->m_volume_req_dispatcher,
    //        m_volume_geometry,
    //        m_partition_info
    //    )
    //);

    ptr_to_journal_volume journalVol (
        new JournalVolume (
            KRequestHandler::PtrToKRequestDispatcher (KDriver::Instance ()), 
            *this, 
            config->m_volume_req_dispatcher,
            m_volume_geometry,
            m_partition_info
        )
    );

    config->m_volume_req_dispatcher->setJournalVolume (::ptr_to_journal_volume (journalVol), config->m_journal_volume_name);

    if (
           true == IsValidSPtr (journalVol)
        && true == KDriver::Instance ()->getHandlerResolver ()->addHandler (KHandlerResolver::PtrToKRequestHandler (journalVol), static_cast <PDEVICE_OBJECT> (journalVol->systemObject ()))   
//        && true == journalVol->attach () // need for new filter device only (see above new JournalVolume (...m_pTargetDeviceObject...))
       )
    {
        journalVol->on_volume_ready ();
        
        config->m_volume_created_counter.Increment ();
        
        if (true == IsValidSPtr (KLogger::Instance ()))
            KLogger::Instance ()->log (Severe, "volume_filter_guard::create_journal_volume (): create journal volume filter SUCCESS");
        
        result = true;
    }
    else
    {
        if (true == IsValidSPtr (KLogger::Instance ()))
            KLogger::Instance ()->log (Severe, "volume_filter_guard::create_journal_volume (): create journal volume filter ERROR");
          
        if (true == IsValidSPtr (journalVol))
            KDriver::Instance ()->getHandlerResolver ()->removeHandler (static_cast <PDEVICE_OBJECT> (journalVol->systemObject ()));
            
        config->m_volume_req_dispatcher->setJournalVolume (::ptr_to_journal_volume (NULL), L"");
    }
    
    return result;
} // create_journal_volume

bool volume_filter_guard::create_virtual_journal_volume (ptr_to_undoable_config& config, ptr_to_safe_volume& safe_volume)
{
    bool result = false;
    
    file_journal_volume::ptr_to_file_clusters file_clusters (new file_space::file_clusters_t ());
    if (NULL == file_clusters.get ())
        return result;
    
    file_space::byte_array2file_clusters (config->m_journal_file_clusters, *file_clusters);
    
    ptr_to_file_journal_volume journal_vol (new file_journal_volume (safe_volume, config->m_volume_req_dispatcher, file_clusters, config->m_journal_file_name));
    
    config->m_volume_req_dispatcher->setJournalVolume (::ptr_to_journal_volume (journal_vol), config->m_safe_volume_name);
    
    if (true == IsValidSPtr (journal_vol))
    {
        journal_vol->on_volume_ready ();

        config->m_volume_created_counter.Increment ();
        if (true == IsValidSPtr (KLogger::Instance ()))
            KLogger::Instance ()->log (Severe, "volume_filter_guard::create_virtual_journal_volume (): create journal volume filter SUCCESS");
        result = true;
    }
    else
    {
        if (true == IsValidSPtr (KLogger::Instance ()))
            KLogger::Instance ()->log (Severe, "volume_filter_guard::create_virtual_journal_volume (): create journal volume filter ERROR");
          
        config->m_volume_req_dispatcher->setJournalVolume (::ptr_to_journal_volume (NULL), L"");
    }

    return result;
} // create_virtual_journal_volume

ptr_to_byte_array volume_filter_guard::get_disk_id (const wstring& safe_volume_link_name, size_t& disk_id_length)
{
DbgPrintMain(("\nvolume_filter_guard::get_disk_id (): safe_volume_link_name = %ws\n", safe_volume_link_name.c_str ()));    
    
    //wstring safe_volume_link_name1 (safe_volume_link_name);
    //
    //transform (safe_volume_link_name1.begin (), safe_volume_link_name1.end (), safe_volume_link_name1.begin (), tolower ());

    //kassert (wstring::npos != safe_volume_link_name1.find (L"partition"));
    //if (wstring::npos == safe_volume_link_name1.find (L"partition"))
    //    return ptr_to_byte_array ();
    
    //wstring disk_link_name;
    //
    //disk_link_name.append (safe_volume_link_name1.begin (), safe_volume_link_name1.begin () + safe_volume_link_name1.find (L"partition"));
    //disk_link_name.append (L"partition0");

    wstring disk_link_name (L"\\device\\harddisk0\\partition0");
    
DbgPrintMain(("\nvolume_filter_guard::get_disk_id (): disk_link_name = %ws\n", disk_link_name.c_str ()));    
  
   disk_id_length = 0;
   return volume_support::get_disk_id (reinterpret_cast <PDEVICE_OBJECT> (KGetObject (disk_link_name.c_str ())), disk_id_length); 
} // get_disk_id

void volume_filter_guard::timeout_thread (ptr_to_undoable_config& config)
{
    if (true == IsValidSPtr (KLogger::Instance ()))
        KLogger::Instance ()->log (Severe, 0, L"volume_filter_guard::timeout_thread (): timeout thread started for volume %s", config->m_safe_volume_name.c_str ());

    LARGE_INTEGER timeout;

    do
    {
        timeout.QuadPart = 60I64 * ((10I64*1000I64)*1000I64); // (60 * 1) second
        timeout.QuadPart = -timeout.QuadPart;

        if (STATUS_SUCCESS != config->m_sync_init_timeout.Wait (&timeout) && 2 > config->m_volume_created_counter.Value ())
        {
            config->m_volume_req_dispatcher->onInitializationTimeout ();
            break;
        }
    }
    while (2 > config->m_volume_created_counter.Value ());

    if (true == IsValidSPtr (KLogger::Instance ()))
        KLogger::Instance ()->log (Severe, 0, L"volume_filter_guard::timeout_thread (): timeout thread finished for volume %s", config->m_safe_volume_name.c_str ());
} // timeout_thread
