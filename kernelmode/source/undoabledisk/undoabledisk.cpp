
#include <kclass/kutils.h>
#include <kclass/klogging.h>

#include "common_drv.h"

#include "volumerequestdispatcher.h "
#include "volume_filter_guard.h"

#include "diskguard.h"

#include "undoabledisk.h"

#include "journalinfo.h"
#include "journalfactory.h"
#include "volumesupport.h "

#include <kclass/kutils.h>

#include <string>
#include <algorithm>

#if defined VER_PRODUCTVERSION_STR 
 #pragma message ( "Building for OS " VER_PRODUCTVERSION_STR ) 
#endif

using namespace kclass;
using namespace std;

//#define _KCLASS_USE_DEFAULT_KDRIVER_CREATION_ // must be defined for entire project
IMPLEMENT_CREATION_KDRIVER_CLASS(UndoableDisk);

UndoableDisk::UndoableDisk (PDRIVER_OBJECT pDriverObject, PUNICODE_STRING RegistryPath, PtrToKHandlerResolver& ptrHandlerResolver)
    : KDriver (pDriverObject, RegistryPath, ptrHandlerResolver)
{

} // UndoableDisk

UndoableDisk::~UndoableDisk ()
{
DbgPrintMain(("\nUndoableDisk::~UndoableDisk ()\n"));  
} // ~UndoableDisk

NTSTATUS UndoableDisk::onDriverEntry ()
{
DbgPrintMain(("\nUndoableDisk::onDriverEntry (): " __DATE__ " " __TIME__ "\n"));  
    NTSTATUS NtStatus = STATUS_UNSUCCESSFUL;
    KDriver::onDriverEntry ();
  
    if (true == IsValidSPtr (KLogger::Instance ()))
        KLogger::Instance ()->addHandler (KLogHandler::PtrToKLogHandler (new KSysEventLogHandler ()));

    queryParameters ();

    m_ptrIoctlDevice = PtrToIOCTLDevice (new IOCTLDevice (KRequestHandler::PtrToKRequestDispatcher (Instance ()), m_config_set, XX_DEVICE_TYPE, static_cast <PWSTR> (XX_DEVICE_NAME), static_cast <PWSTR> (XX_DOS_DRV_NAME_FOR_KERNEL)));
    if (
           true == IsValidSPtr (m_ptrIoctlDevice) 
        && true == m_ptrHandlerResolver->addHandler (KHandlerResolver::PtrToKRequestHandler (m_ptrIoctlDevice), static_cast <PDEVICE_OBJECT> (m_ptrIoctlDevice->systemObject ()))
       )
    {
        if (true == m_ptrIoctlDevice->onDriverEntry ())
        {
            setAddDevice ();
            init_volume_request_dispatcher ();

            NtStatus = STATUS_SUCCESS;
            DisableUnload ();
        }  
    } // if (...)
  
    if (STATUS_SUCCESS != NtStatus)
        clear ();
  
    //m_pDriverObject->FastIoDispatch = &m_FastIoDispatch;
DbgPrintMain(("\nUndoableDisk::onDriverEntry: ntstatus = %08x\n", NtStatus));  
    return NtStatus;
} // onDriverEntry

void UndoableDisk::onDriverUnload ()
{
    if (true == IsValidSPtr (m_ptrIoctlDevice))
        m_ptrIoctlDevice->onDriverUnload ();

    clear ();
} // onDriverUnload

NTSTATUS UndoableDisk::onAddDevice (IN PDRIVER_OBJECT DriverObject, IN PDEVICE_OBJECT PhysicalDeviceObject)
{
//    initGuard ();
    
    wstring  phisDeviceName;

    KQueryObjectName (PhysicalDeviceObject, phisDeviceName);
    transform (phisDeviceName.begin (), phisDeviceName.end (), phisDeviceName.begin (), tolower ());

    if (true == IsValidSPtr (KLogger::Instance ()))
        KLogger::Instance ()->log (Severe, 0, L"onAddDevice(): phisDeviceName = %s", phisDeviceName.c_str ());

    if (NULL == m_config.get ())
    {
        if (true == IsValidSPtr (KLogger::Instance ()))
            KLogger::Instance ()->log (Severe, L"onAddDevice (): no memory for initialisation");
        
//        m_syncTimeout.UnLock ();
        return STATUS_SUCCESS;
    }
    
    ptr_to_volume_filter_guard volume_filter (new volume_filter_guard (KRequestHandler::PtrToKRequestDispatcher (Instance ()), PhysicalDeviceObject, m_config_set));
    if (
           true == IsValidSPtr (volume_filter)
        && true == m_ptrHandlerResolver->addHandler (KHandlerResolver::PtrToKRequestHandler (volume_filter), static_cast <PDEVICE_OBJECT> (volume_filter->systemObject ()))   
        && true == volume_filter->attach ()
       )
    {
        if (true == IsValidSPtr (KLogger::Instance ()))
            KLogger::Instance ()->log (Severe, "onAddDevice (): create volume filter guard SUCCESS");
    }
    else
    {
        if (true == IsValidSPtr (KLogger::Instance ()))
            KLogger::Instance ()->log (Severe, "onAddDevice (): create volume filter guard ERROR");
    
        if (true == IsValidSPtr (volume_filter))
            m_ptrHandlerResolver->removeHandler (static_cast <PDEVICE_OBJECT> (volume_filter->systemObject ()));
    }
    
    return STATUS_SUCCESS;
} // onAddDevice

void UndoableDisk::onRemoveDevice (IN PDEVICE_OBJECT FilterDeviceObject, IN PDEVICE_OBJECT PhysicalDeviceObject)
{
    m_ptrHandlerResolver->removeHandler (FilterDeviceObject);
} // onRemoveDevice

void UndoableDisk::init_volume_request_dispatcher ()
{
    if (NULL == m_config->m_volume_req_dispatcher.get ())
    {
        m_config->m_volume_req_dispatcher = ptr_to_vol_req_dispatcher (new VolumeRequestDispatcher (m_config->m_journal_factory, m_disk_guard_manager));
        
        if (NULL != m_config->m_volume_req_dispatcher.get ())
        {
            m_ptrIoctlDevice->add_volume_dispatcher (m_config->m_volume_req_dispatcher);
            
            m_config->m_volume_req_dispatcher->setInstallTime (m_config->m_install_time);
            m_config->m_volume_req_dispatcher->setLicense (m_license.m_license, m_license.m_license_length);
        
#if (XX_DRIVER_BUILD & 0xc000) == 0x4000
            m_config->m_volume_req_dispatcher->setUserIdentifier (m_user.m_id, m_user.m_id_length);
#endif // XX_DRIVER_BUILD
        
        }
    }
} // init_volume_request_dispatcher

//void UndoableDisk::initGuard ()
//{
//    if (NULL == m_config.get ())
//    {
//        if (true == IsValidSPtr (KLogger::Instance ()))
//            KLogger::Instance ()->log (Severe, L"UndoableDisk::initGuard (): no memory for initialisation");
//        return;
//    }
//    
//    if (false == m_config->m_safe_disk_name.empty () && NULL == m_safeDiskGuard.get ())
//    {
//        wstring diskName = KQuerySymLinkTargetName (m_config->m_safe_disk_name);
//        transform (diskName.begin (), diskName.end (), diskName.begin (), tolower ());
//
//        PDEVICE_OBJECT dev = (PDEVICE_OBJECT) KGetObject (diskName.c_str ());
//        if (NULL != dev)
//        {
//            PtrToDiskGuard diskGuard (new DiskGuard (KRequestHandler::PtrToKRequestDispatcher (Instance ()), dev));
//            if (
//                   true == IsValidSPtr (diskGuard)
//                && true == m_ptrHandlerResolver->addHandler (KHandlerResolver::PtrToKRequestHandler (diskGuard), static_cast <PDEVICE_OBJECT> (diskGuard->systemObject ()))   
//                && true == diskGuard->attach ()
//               ) 
//            {
////DbgPrintMain(("\nUndoableDisk::initGuard (): [x] - safe disk guard ok\n"));  
//                m_safeDiskGuard = diskGuard;
//                m_ptrIoctlDevice->setSafeDiskGuard (m_safeDiskGuard);
//
//                if (true == IsValidSPtr (KLogger::Instance ()))
//                    KLogger::Instance ()->log (Severe, "initGuard (): create safe disk guard SUCCESS");
//            }   
//            else
//            {
//                if (true == IsValidSPtr (diskGuard))
//                    m_ptrHandlerResolver->removeHandler (static_cast <PDEVICE_OBJECT> (diskGuard->systemObject ()));
//            }
//        }
//    }
//
//    if (false == m_config->m_journal_disk_name.empty () && NULL == m_journalDiskGuard.get ())
//    {
//        wstring diskName = KQuerySymLinkTargetName (m_config->m_journal_disk_name);
//        transform (diskName.begin (), diskName.end (), diskName.begin (), tolower ());
//
//        PDEVICE_OBJECT dev = (PDEVICE_OBJECT) KGetObject (diskName.c_str ());
//        if (NULL != dev)
//        {
//            PtrToDiskGuard diskGuard (new DiskGuard (KRequestHandler::PtrToKRequestDispatcher (Instance ()), dev));
//            if (
//                   true == IsValidSPtr (diskGuard)
//                && true == m_ptrHandlerResolver->addHandler (KHandlerResolver::PtrToKRequestHandler (diskGuard), static_cast <PDEVICE_OBJECT> (diskGuard->systemObject ()))   
//                && true == diskGuard->attach ()
//               ) 
//            {
////DbgPrintMain(("\nUndoableDisk::initGuard (): [x] - journal disk guard ok\n"));  
//                m_journalDiskGuard = diskGuard;
//                m_ptrIoctlDevice->setJournalDiskGuard (m_journalDiskGuard);
//
//                if (true == IsValidSPtr (KLogger::Instance ()))
//                    KLogger::Instance ()->log (Severe, "initGuard (): create journal disk guard SUCCESS");
//            }   
//            else
//            {
//                if (true == IsValidSPtr (diskGuard))
//                    m_ptrHandlerResolver->removeHandler (static_cast <PDEVICE_OBJECT> (diskGuard->systemObject ()));
//            }
//        }
//    }
//} // initGuard

void UndoableDisk::clear ()
{
    m_ptrIoctlDevice = PtrToIOCTLDevice (NULL);

    if (true == IsValidSPtr (m_ptrHandlerResolver))
        m_ptrHandlerResolver->clear ();
} // clear

void UndoableDisk::queryParameters ()
{
    m_config_set.clear ();
    
    KRegistryKey                key;
    JournalFactory::JournalType journalType      = JournalInfo::JournalType::Unknown;
    ULONG                       journalSize      = 0;
    unsigned __int64            max_journal_size = 0;
    unsigned int                is_active_first_start = 0;
    wstring                     str;
    NTSTATUS                    ntstatus;
    
    m_config = ptr_to_undoable_config (new undoable_config_t ());
    if (NULL == m_config.get ())
        return;

#if (XX_DRIVER_BUILD & 0xc000) == 0x4000
    str = m_registryPath + wstring (L"\\Parameters\\User");
DbgPrintMain(("\nUndoableDisk::queryParameters (): str = %ws\n", str.c_str ()));

    ntstatus = key.open (str.c_str (), NULL, KEY_ALL_ACCESS);
DbgPrintMain(("\nundoable_disk::queryParameters (): key.open () = %08x\n", ntstatus));
    if (STATUS_SUCCESS == ntstatus)
    {
        wstring user_id;
        key.getStringValue (L"Id", user_id);
        
        unsigned __int64 last_write_time = key.getKeyLastWriteTime ();
        
        m_user.m_id_length = config::get_user_id_byte_array (user_id, last_write_time, m_user.m_id);
DbgPrintMain(("\nUndoableDisk::queryParameters (): user = %s\n", m_user.m_id.get ()));
    }
#endif // XX_DRIVER_BUILD    

    str = m_registryPath + wstring (L"\\Parameters");
DbgPrintMain(("\nUndoableDisk::queryParameters: str = %ws\n", str.c_str ()));

    ntstatus = key.open (str.c_str (), NULL, KEY_ALL_ACCESS);

//DbgPrintMain(("\nUndoableDisk::queryParameters: key.open () = %08x\n", ntstatus));

    if (STATUS_SUCCESS == ntstatus)
    {
        ULONG length;
        ULONG type;

        key.getStringValue (L"SafeVolumeName", m_config->m_safe_volume_name);
        transform (m_config->m_safe_volume_name.begin (), m_config->m_safe_volume_name.end (), m_config->m_safe_volume_name.begin (), tolower ());

//DbgPrintMain(("\nUndoableDisk::queryParameters: m_safeVolumeName = %ws\n", m_safeVolumeName.c_str ()));

        key.getStringValue (L"JournalVolumeName", m_config->m_journal_volume_name);
        transform (m_config->m_journal_volume_name.begin (), m_config->m_journal_volume_name.end (), m_config->m_journal_volume_name.begin (), tolower ());

//DbgPrintMain(("\nUndoableDisk::queryParameters: m_journalVolumeName = %ws\n", m_journalVolumeName.c_str ()));

        key.getStringValue (L"SafeDiskName", m_config->m_safe_disk_name);
        transform (m_config->m_safe_disk_name.begin (), m_config->m_safe_disk_name.end (), m_config->m_safe_disk_name.begin (), tolower ());

//DbgPrintMain(("\nUndoableDisk::queryParameters: m_safeDiskName = %ws\n", m_safeDiskName.c_str ()));

        key.getStringValue (L"JournalDiskName", m_config->m_journal_disk_name);
        transform (m_config->m_journal_disk_name.begin (), m_config->m_journal_disk_name.end (), m_config->m_journal_disk_name.begin (), tolower ());

//DbgPrintMain(("\nUndoableDisk::queryParameters: m_journalDiskName = %ws\n", m_journalDiskName.c_str ()));

        if (0 == m_config->m_safe_volume_name.compare (m_config->m_journal_volume_name))
        {
            m_config->m_safe_volume_name.clear ();
            m_config->m_journal_volume_name.clear ();
        }

        if (0 == m_config->m_safe_disk_name.compare (m_config->m_journal_disk_name))
        {
            //m_safeDiskName.clear ();
            m_config->m_journal_disk_name.clear ();
        }

        length = sizeof (journalType);
        if (STATUS_SUCCESS == key.queryValue (L"JournalType", type, length, &journalType))
            m_config->m_journal_factory.setJournalType (journalType);

        length = sizeof (journalSize);
        if (STATUS_SUCCESS == key.queryValue (L"JournalSize", type, length, &journalSize))
        {
            max_journal_size = static_cast <unsigned __int64> (journalSize) * (1024UI64 * 1024UI64);
            m_config->m_journal_factory.setJournalSize (max_journal_size);
#ifdef __SHRINK_LIMITED__
		DbgPrintMain (("\nUndoableDisk::queryParameters: m_journal_factory.getJournalSize = %llu", m_config->m_journal_factory.getJournalSize()));
		DbgPrintMain (("\nUndoableDisk::queryParameters: m_journal_factory.getJournalSize = %I64d", m_config->m_journal_factory.getJournalSize()));
		DbgPrintMain (("\nUndoableDisk::queryParameters: journalSize: %u", journalSize));
#endif
        }  
        
        key.getStringValue (L"JournalClusters", m_config->m_journal_file_clusters);
        key.getStringValue (L"JournalFileName", m_config->m_journal_file_name);

        length = sizeof (is_active_first_start);
        if (STATUS_SUCCESS == key.queryValue (L"ActiveFirstStart", type, length, &is_active_first_start))
        {
            m_config->m_journal_factory.setActiveFirstStart (0 != is_active_first_start);
            if (0 != is_active_first_start)
            { // "ActiveFirstStart" key valid on first start only, reset it
                is_active_first_start = 0;
                key.setValue (L"ActiveFirstStart", type, length, &is_active_first_start);
                is_active_first_start = 1; // for logger
            } 
        }
        
        length = sizeof (m_config->m_install_time);
        if (STATUS_SUCCESS != key.getValue (L"InstallTime", type, length, &m_config->m_install_time))
        {
            length                  = sizeof (m_config->m_install_time);
            m_config->m_install_time = KTime::getSystemTime ();
            if (STATUS_SUCCESS != key.setValue (L"InstallTime", REG_QWORD, length, &m_config->m_install_time))
                m_config->m_install_time = 0;
        }
        
        wstring license;
        key.getStringValue (L"License", license);
        m_license.m_license_length = hex_string2byte_array (license, m_license.m_license);

        key.close ();
    } // if (STATUS_SUCCESS == key.open ((m_registryPath + wstring (L"\\Parameters")).c_str (), NULL, KEY_ALL_ACCESS))

    if (true == IsValidSPtr (KLogger::Instance ()))
    {
        char buf [256];

        wstring msg (L"safeVolume = ");
        msg += m_config->m_safe_volume_name;
        KLogger::Instance ()->log (Severe, msg.c_str ());

        msg = L"journalVolume = ";
        msg += m_config->m_journal_volume_name;
        KLogger::Instance ()->log (Severe, msg.c_str ());

        msg = (L"safeDisk = ");
        msg += m_config->m_safe_disk_name;
        KLogger::Instance ()->log (Severe, msg.c_str ());

        msg = L"journalDisk = ";
        msg += m_config->m_journal_disk_name;
        KLogger::Instance ()->log (Severe, msg.c_str ());
        
        msg = L"journalFileName = ";
        msg += m_config->m_journal_file_name;
        KLogger::Instance ()->log (Severe, msg.c_str ());

        sprintf (buf, "journal type = %u", m_config->m_journal_factory.getJournalType ());
        KLogger::Instance ()->log (Severe, buf);
        
        sprintf (buf, "max journal size = %I64d (%u)", m_config->m_journal_factory.getJournalSize (), journalSize);
        KLogger::Instance ()->log (Severe, buf);
    } 
    
    m_config_set [m_config->m_safe_volume_name] = m_config; 
} // queryParameters

size_t UndoableDisk::hex_string2byte_array (const wstring& hex_string, ptr_to_byte_array& result_array)
{
    size_t result_size = 0;
    size_t array_size  = hex_string.size () / 2;
    
    if (0 >= array_size)
        return result_size;
        
    result_array = ptr_to_byte_array (new byte [array_size]);
    if (NULL != result_array.get ())
        result_size = kclass::hex2bin (hex_string, result_array.get (), array_size);
        
    return result_size;
} // hex_string2byte_array

