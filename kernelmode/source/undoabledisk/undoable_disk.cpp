
#include <kclass/kutils.h>
#include <kclass/klogging.h>

#include "common_drv.h"

#include "volumerequestdispatcher.h"
#include "volume_filter_guard.h"

#include "safevolume.h"
#include "file_journal_volume.h"

#include "undoable_disk.h"
#include "journalinfo.h"
#include "journalfactory.h"

#include "volumesupport.h "

#include <kclass/kutils.h>

#include <string>
#include <algorithm>

#if defined VER_PRODUCTVERSION_STR 
    #pragma message ( "Building for OS " VER_PRODUCTVERSION_STR ) 
#endif

#ifdef _UD_MULTI_VOLUME_
    #pragma message ( "This driver support file journal type only (JournalInfo::JournalType::Limited_v2)" ) 
#endif

using namespace kclass;
using namespace std;

using kclass::sguard::scope_guard;
using kclass::sguard::make_guard;

static wchar_t g_volume_class_key_name[] 
    = L"\\Registry\\Machine\\SYSTEM\\CurrentControlSet\\Control\\Class\\{71A27CDD-812A-11D0-BEC7-08002BE2092F}";

//#define _KCLASS_USE_DEFAULT_KDRIVER_CREATION_ // must be defined for entire project
IMPLEMENT_CREATION_KDRIVER_CLASS(undoable_disk);

undoable_disk::undoable_disk (PDRIVER_OBJECT pDriverObject, PUNICODE_STRING RegistryPath, PtrToKHandlerResolver& ptrHandlerResolver)
    : 
    KDriver (pDriverObject, RegistryPath, ptrHandlerResolver),
    m_is_upper_filter (true)
{

} // UndoableDisk

undoable_disk::~undoable_disk ()
{
DbgPrintMain(("\nundoable_disk::~undoable_disk ()\n"));  
} // ~UndoableDisk

NTSTATUS undoable_disk::onDriverEntry ()
{
DbgPrintMain(("\nundoable_disk::onDriverEntry (): " __DATE__ " " __TIME__ "\n"));  
    NTSTATUS NtStatus = STATUS_UNSUCCESSFUL;
    KDriver::onDriverEntry ();
  
    if (true == IsValidSPtr (KLogger::Instance ()))
        KLogger::Instance ()->addHandler (KLogHandler::PtrToKLogHandler (new KSysEventLogHandler ()));

    query_parameters ();
    m_is_upper_filter = get_filter_type ();
    
    m_ptrIoctlDevice = PtrToIOCTLDevice (new IOCTLDevice (KRequestHandler::PtrToKRequestDispatcher (Instance ()), m_config_set, XX_DEVICE_TYPE, static_cast <PWSTR> (XX_DEVICE_NAME), static_cast <PWSTR> (XX_DOS_DRV_NAME_FOR_KERNEL)));
    if (
           true == IsValidSPtr (m_ptrIoctlDevice) 
        && true == m_ptrHandlerResolver->addHandler (KHandlerResolver::PtrToKRequestHandler (m_ptrIoctlDevice), static_cast <PDEVICE_OBJECT> (m_ptrIoctlDevice->systemObject ()))
       )
    {
        if (true == m_ptrIoctlDevice->onDriverEntry ())
        {
            for (config_set_t::iterator i = m_config_set.begin (); i != m_config_set.end (); ++i)
            {
                init_volume_request_dispatcher ((*i).second);
            } // for (...)
        
            //query_parameters ();
            setAddDevice ();
            
            NtStatus = STATUS_SUCCESS;
            DisableUnload ();
        }  
    } // if (...)
  
    if (STATUS_SUCCESS != NtStatus)
        clear ();
  
    //m_pDriverObject->FastIoDispatch = &m_FastIoDispatch;
DbgPrintMain(("\nundoable_disk::onDriverEntry: ntstatus = %08x\n", NtStatus));  
    return NtStatus;
} // onDriverEntry

void undoable_disk::onDriverUnload ()
{
    if (true == IsValidSPtr (m_ptrIoctlDevice))
        m_ptrIoctlDevice->onDriverUnload ();

    clear ();
} // onDriverUnload

NTSTATUS undoable_disk::onAddDevice (IN PDRIVER_OBJECT DriverObject, IN PDEVICE_OBJECT PhysicalDeviceObject)
{
//////
//////
//////
//            wstring diskName = KQuerySymLinkTargetName (L"\\Device\\Harddisk0\\Partition0");
//            transform (diskName.begin (), diskName.end (), diskName.begin (), tolower ());
//
//            PDEVICE_OBJECT dev = (PDEVICE_OBJECT) KGetObject (diskName.c_str ());
//DbgPrintMain(("\nundoable_disk::onAddDevice (): diskName = %ws, dev = %08x\n", diskName.c_str (), dev));
//
//////
//////
//////

    wstring  phisDeviceName;

    KQueryObjectName (PhysicalDeviceObject, phisDeviceName);
    transform (phisDeviceName.begin (), phisDeviceName.end (), phisDeviceName.begin (), tolower ());

    if (true == IsValidSPtr (KLogger::Instance ()))
        KLogger::Instance ()->log (Severe, 0, L"onAddDevice(): phisDeviceName = %s", phisDeviceName.c_str ());

    //if (false == m_is_upper_filter)
    //{
    //    if (true == IsValidSPtr (KLogger::Instance ()))
    //        KLogger::Instance ()->log (Severe, 0, L"onAddDevice(): lower filter is not supported");

    //    return STATUS_SUCCESS;
    //}
        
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

void undoable_disk::onRemoveDevice (IN PDEVICE_OBJECT FilterDeviceObject, IN PDEVICE_OBJECT PhysicalDeviceObject)
{
    m_ptrHandlerResolver->removeHandler (FilterDeviceObject);
} // onRemoveDevice

void undoable_disk::init_volume_request_dispatcher (ptr_to_undoable_config& config)
{
    if (NULL == config->m_volume_req_dispatcher.get ())
    {
        config->m_volume_req_dispatcher = ptr_to_vol_req_dispatcher (new VolumeRequestDispatcher (config->m_journal_factory, m_disk_guard_manager));
        
        if (NULL != config->m_volume_req_dispatcher.get ())
        {
            m_ptrIoctlDevice->add_volume_dispatcher (config->m_volume_req_dispatcher);
            
            config->m_volume_req_dispatcher->setInstallTime (config->m_install_time);
#ifndef _UD_FREEWARE_            
            config->m_volume_req_dispatcher->setLicense (m_license.m_license, m_license.m_license_length);
            
#if (XX_DRIVER_BUILD & 0xc000) == 0x4000
            config->m_volume_req_dispatcher->setUserIdentifier (m_user.m_id, m_user.m_id_length);
#endif // XX_DRIVER_BUILD

#endif // _UD_FREEWARE_
        }
    }
} // init_volume_request_dispatcher

void undoable_disk::clear ()
{
    m_config_set.clear ();

    m_ptrIoctlDevice = PtrToIOCTLDevice (NULL);

    if (true == IsValidSPtr (m_ptrHandlerResolver))
        m_ptrHandlerResolver->clear ();
} // clear

void undoable_disk::query_parameters ()
{
    wstring                     str = m_registryPath + wstring (L"\\Parameters");
    KRegistryKey                key;

DbgPrintMain(("\nundoable_disk::query_parameters: str = %ws\n", str.c_str ()));

    NTSTATUS ntstatus = key.open (str.c_str (), NULL, KEY_ALL_ACCESS);
DbgPrintMain(("\nundoable_disk::query_parameters: key.open () = %08x\n", ntstatus));

    if (STATUS_SUCCESS != ntstatus)
        return;

#ifndef _UD_FREEWARE_    
    wstring license;
    key.getStringValue (L"License", license);
    m_license.m_license_length = hex_string2byte_array (license, m_license.m_license);
DbgPrintMain(("\nundoable_disk::query_parameters: license = %ws\n", license.c_str ()));

#if (XX_DRIVER_BUILD & 0xc000) == 0x4000
    str = m_registryPath + wstring (L"\\Parameters\\User");
DbgPrintMain(("\nundoable_disk::query_parameters (): str = %ws\n", str.c_str ()));

    ntstatus = key.open (str.c_str (), NULL, KEY_ALL_ACCESS);
DbgPrintMain(("\nundoable_disk::query_parameters (): key.open () = %08x\n", ntstatus));
    if (STATUS_SUCCESS == ntstatus)
    {
        wstring user_id;
        key.getStringValue (L"Id", user_id);
        
        unsigned __int64 last_write_time = key.getKeyLastWriteTime ();
        
        m_user.m_id_length = config::get_user_id_byte_array (user_id, last_write_time, m_user.m_id);
DbgPrintMain(("\nundoable_disk::query_parameters (): user = %s\n", m_user.m_id.get ()));
    }
#endif // XX_DRIVER_BUILD    

#endif // _UD_FREEWARE_

    str = m_registryPath + wstring (XX_SAFE_VOLUME_PARAM_RELATIVE_KEY);
DbgPrintMain(("\nundoable_disk::query_parameters: str = %ws\n", str.c_str ()));    

    ntstatus = key.open (str.c_str (), NULL, KEY_ALL_ACCESS);
DbgPrintMain(("\nundoable_disk::query_parameters: key.open () = %08x\n", ntstatus));

    if (STATUS_SUCCESS != ntstatus)
        return;
    
//    scope_guard key_guard = make_guard (key, std::mem_fun (&KRegistryKey::close));
    ptr_to_undoable_config volume_config;
    ULONG                  subkey_index = 0;
    NTSTATUS               status;
    wstring                result_key_name;
    
    status = key.getSubKeyName (subkey_index++, result_key_name);
    while (STATUS_SUCCESS == status)
    {
        volume_config = ptr_to_undoable_config (new undoable_config_t ());
        if (true == query_parameters (key, result_key_name, volume_config))
        {
            m_config_set [volume_config->m_safe_volume_name] = volume_config;
            
#ifdef _UD_FREEWARE_
            break; // freeware version support one safe volume only
#endif // _UD_FREEWARE_
        }
        
        status = key.getSubKeyName (subkey_index++, result_key_name);
    }
    
#ifndef _UD_FREEWARE_    
    if (true == IsValidSPtr (KLogger::Instance ()))
    {
        char buf [256];

        wstring msg (L"License = ");
        msg += license;
        KLogger::Instance ()->log (Severe, msg.c_str ());
    }  
#endif // _UD_FREEWARE_
    
    return;
} // query_parameters

bool undoable_disk::query_parameters (KRegistryKey& parent_key, wstring& config_key_name, ptr_to_undoable_config& volume_config)
{
    if (NULL == volume_config.get ())
        return false;
    
    KRegistryKey                key;
    ULONG                       length;
    ULONG                       type;
    JournalFactory::JournalType journalType      = JournalInfo::JournalType::Unknown;
    ULONG                       journalSize      = 0;
    unsigned __int64            max_journal_size = 0;
    unsigned int                is_active_first_start = 0;

//DbgPrintMain(("\nundoable_disk::query_parameters1: config_key_name = %ws\n", wstring (config_key_name).c_str ()));
DbgPrintMain(("\nundoable_disk::query_parameters1: config_key_name = %ws\n", config_key_name.c_str ()));
    
    NTSTATUS ntstatus = key.open (config_key_name, NULL, KEY_ALL_ACCESS, OBJ_CASE_INSENSITIVE, parent_key.getSystemHandle ());

DbgPrintMain(("\nundoable_disk::query_parameters1: key.open () = %08x\n", ntstatus));

    if (STATUS_SUCCESS != ntstatus)
        return false;

    key.getStringValue (L"SafeVolumeName", volume_config->m_safe_volume_name);
    transform (volume_config->m_safe_volume_name.begin (), volume_config->m_safe_volume_name.end (), volume_config->m_safe_volume_name.begin (), tolower ());
    if (0 >= volume_config->m_safe_volume_name.size ())
        return false;

DbgPrintMain(("\nUndoableDisk::query_parameters1: m_safeVolumeName = %ws\n", volume_config->m_safe_volume_name.c_str ()));

    length = sizeof (journalType);
    if (STATUS_SUCCESS == key.queryValue (L"JournalType", type, length, &journalType))
        volume_config->m_journal_factory.setJournalType (journalType);
        
    length = sizeof (journalSize);
    if (STATUS_SUCCESS == key.queryValue (L"JournalSize", type, length, &journalSize))
    {
        max_journal_size = static_cast <unsigned __int64> (journalSize) * (1024UI64 * 1024UI64);
        volume_config->m_journal_factory.setJournalSize (max_journal_size);
    }
    
    key.getStringValue (L"JournalClusters", volume_config->m_journal_file_clusters);
    key.getStringValue (L"JournalFileName", volume_config->m_journal_file_name);
    
    length = sizeof (is_active_first_start);
    if (STATUS_SUCCESS == key.queryValue (L"ActiveFirstStart", type, length, &is_active_first_start))
    {
        volume_config->m_journal_factory.setActiveFirstStart (0 != is_active_first_start);
        if (0 != is_active_first_start)
        { // "ActiveFirstStart" key valid on first start only, reset it
            is_active_first_start = 0;
            key.setValue (L"ActiveFirstStart", type, length, &is_active_first_start);
            is_active_first_start = 1; // for logger
        } 
    }
    
    length = sizeof (volume_config->m_install_time);
    if (STATUS_SUCCESS != key.getValue (L"InstallTime", type, length, &volume_config->m_install_time))
    {
        length                        = sizeof (volume_config->m_install_time);
        volume_config->m_install_time = KTime::getSystemTime ();
        if (STATUS_SUCCESS != key.setValue (L"InstallTime", REG_QWORD, length, &volume_config->m_install_time))
            volume_config->m_install_time = 0;
    }

    key.close ();
    
    if (true == IsValidSPtr (KLogger::Instance ()))
    {
        char buf [256];

        wstring msg (L"safeVolume = ");
        msg += volume_config->m_safe_volume_name;
        KLogger::Instance ()->log (Severe, msg.c_str ());

        msg = L"journalFileName = ";
        msg += volume_config->m_journal_file_name;
        KLogger::Instance ()->log (Severe, msg.c_str ());

        sprintf (buf, "journal type = %u", volume_config->m_journal_factory.getJournalType ());
        KLogger::Instance ()->log (Severe, buf);
        
        sprintf (buf, "max journal size = %I64d (%u)", volume_config->m_journal_factory.getJournalSize (), journalSize);
        KLogger::Instance ()->log (Severe, buf);
        
        sprintf (buf, "active first start = %u", is_active_first_start);
        KLogger::Instance ()->log (Severe, buf);
    }  

    if (
            0 >= volume_config->m_safe_volume_name.size () 
         || JournalInfo::JournalType::Limited_v2 != volume_config->m_journal_factory.getJournalType ()
       )
        return false;
        
    return true;    
} // query_parameters

size_t undoable_disk::hex_string2byte_array (const wstring& hex_string, ptr_to_byte_array& result_array)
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

bool undoable_disk::get_filter_type ()
{
    bool is_upper_filter = true;

    wstring                     str = m_registryPath + wstring (L"\\Parameters");
    KRegistryKey                key;

DbgPrintMain(("\nundoable_disk::get_filter_type: str = %ws\n", g_volume_class_key_name));

    NTSTATUS ntstatus = key.open (g_volume_class_key_name, NULL, KEY_ALL_ACCESS);
DbgPrintMain(("\nundoable_disk::get_filter_type: key.open () = %08x\n", ntstatus));

    if (STATUS_SUCCESS != ntstatus)
    {
DbgPrintMain(("\nundoable_disk::get_filter_type: lower filter key not found\n"));
        return is_upper_filter;
    }
    
    wstring lower_filters;
    key.getStringValue (L"LowerFilters", lower_filters);    

    transform (lower_filters.begin (), lower_filters.end (), lower_filters.begin (), tolower ());

DbgPrintMain(("\nundoable_disk::get_filter_type: lower filters = %ws\n", lower_filters.c_str ()));

    if (wstring::npos != lower_filters.find (L"undoablevolume"))
        is_upper_filter = false;

    key.close ();

DbgPrintMain(("\nundoable_disk::get_filter_type: filter type = %u\n", is_upper_filter));
    
    return is_upper_filter;
} // get_filter_type