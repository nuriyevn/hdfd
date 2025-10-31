
#include "udisk_support.h"

#include "commonlib/commonlib.h"
#include "commonlib/config/w32registrynode.h"

#include "queryobjectstree.h"

#include <windows.h>

#include <algorithm>

#include "udisk_support_nt.h"

#include "../../../kernelmode/source/undoabledisk/journalinfo.h"
#include "file_space/file_space_support.h"

namespace udisk { 

using namespace std;

using commonlib::sguard::scope_guard;
using commonlib::sguard::make_guard;
using commonlib::ptr_to_byte_array;
using commonlib::ptr_to_char_array;

#define CFG_ROOT_NODE_NAME "HKLM\\SYSTEM\\CurrentControlSet\\Services\\undoablevolume\\Parameters"

static const char* ROOT_NODE_NAME              = CFG_ROOT_NODE_NAME;
static const char* SAFE_VOLUME_SET_NODE_NAME   = CFG_ROOT_NODE_NAME "\\SafeVolumeSet";
static const char* USER_NODE_NAME              = CFG_ROOT_NODE_NAME "\\User";

static const char* LICENSE_KEY_NAME            = "License";
static const char* SAFE_VOLUME_KEY_NAME        = "SafeVolumeName";
static const char* JOURNAL_TYPE_KEY_NAME       = "JournalType";
static const char* JOURNAL_SIZE_KEY_NAME       = "JournalSize";
static const char* JOURNAL_CLUSTERS_KEY_NAME   = "JournalClusters";
static const char* JOURNAL_FILE_NAME_KEY_NAME  = "JournalFileName";
static const char* JOURNAL_ACTIVE_FIRST_START  = "ActiveFirstStart";
static const char* USER_ID_NAME                = "Id";

//L"License";

string  create_journal_file (const string& safe_volume, unsigned __int64 file_size, const string& _journal_file_name, unsigned __int64& file_clusters_count);
wstring search_link_to_volume (ntobj::StringList partitionList, const wstring& objectName);
string  canonize_object_name (const string& objectName);

////////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////

bool set_license_sign (const std::string& license_sign)
{
    try
    {
        commonlib::config::w32_registry_node w32_registry_node (ROOT_NODE_NAME, true);
        
        w32_registry_node.setString (LICENSE_KEY_NAME, license_sign);
    }
    catch (std::exception&)
    {
        return false;
    }
    
    return true;
} // set_license_sign

bool get_license_sign (std::string& license_sign)
{
    try
    {
        commonlib::config::w32_registry_node w32_registry_node (ROOT_NODE_NAME, false);
        
        license_sign = w32_registry_node.getString (LICENSE_KEY_NAME);
        
        return true;
    }
    catch (std::exception&)
    {
    }
    
    return false;
} // set_license_sign

size_t get_volume_device_names_a (device_names_map_t& device_names, bool scan_all_dos_dirs)
{
    size_t                map_length = device_names.size ();
    w_device_names_map_t  device_names_map;
    
    if (0 < get_volume_device_names_w (device_names_map, scan_all_dos_dirs))
    {
        for (w_device_names_map_t::iterator i = device_names_map.begin (); i != device_names_map.end (); ++i)
        {
            string first;
            string second;
            
            device_names [commonlib::wstring2string (first, (*i).first)] = commonlib::wstring2string (second, (*i).second);
        }
    }
    
    return device_names.size () - map_length;
} // get_volume_device_names_a

size_t get_volume_device_names_w (w_device_names_map_t& device_names, bool scan_all_dos_dirs)
{
    size_t                map_length = device_names.size ();
    
    wstring               rootDir (L"\\Device\\Harddisk");
    wchar_t               number [16];
    ntobj::StringList     deviceList;
    
    w_device_names_map_t  device_names_map_tmp;

    for (int ind=0; ; ++ind)
    {
        swprintf (number, L"%u", ind);
        deviceList.clear ();
        size_t result = ntobj::QueryXxx (rootDir + wstring (number), deviceList, ntobj::SymbolicLink, ntobj::Tolower);
        if (0 != result)
        {
            for (ntobj::StringList::iterator i = deviceList.begin (); i != deviceList.end (); ++i)
            {
                if (-1 == (*i).find (L"\\partition0"))
                {
                    wstring targetName = ntobj::QuerySymLinkTarget ((*i), ntobj::Tolower);
//                    transform (targetName.begin (), targetName.end (), targetName.begin (), tolower);
                    
//                    wstring tmp_str ((*i));
//                    transform (tmp_str.begin (), tmp_str.end (), tmp_str.begin (), tolower);
                    
                    if (true == scan_all_dos_dirs)
                        device_names_map_tmp [(*i)/*tmp_str*/] = targetName;
                    device_names_map_tmp [targetName] = (*i); //tmp_str;
                }  
            }
        }
        else
        {
            break;
        }
    }   

    wstring dos2kRootDir (L"\\GLOBAL??");
    //wstring dosNtRootDir (L"\\??");
    ntobj::StringList dosDeviceList;

    ntobj::QueryXxx (dos2kRootDir, dosDeviceList, ntobj::SymbolicLink, ntobj::Tolower);
    //ntobj::QueryXxx (wstring (dosNtRootDir), dosDeviceList, ntobj::SymbolicLink);
    if (0 < dosDeviceList.size ())
    {
        for (int ind='a'; ind <= 'z'; ++ind)
        {
            swprintf (number, L"%c:", ind);
            for (ntobj::StringList::iterator i = dosDeviceList.begin (); i != dosDeviceList.end (); ++i)
            {
                //if (-1 != (*i).find (number) || -1 != (*i).find (_wcsupr (number))) 
                if (-1 != (*i).find (number)) 
                {
                    wstring targetName = ntobj::QuerySymLinkTarget ((*i), ntobj::Tolower);
                    //transform (targetName.begin (), targetName.end (), targetName.begin (), tolower);
                    if (-1 != (*i).find (L"\\global??\\"))
                    {
                        //wprintf (L"\n%s => %s", (*i).c_str () + (sizeof (L"\\global??\\") - sizeof (wchar_t)) / sizeof (wchar_t), targetName.c_str ());
                        wstring dos_name_short ((*i).c_str () + (sizeof (L"\\global??\\") - sizeof (wchar_t)) / sizeof (wchar_t));
                        //transform (dos_name_short.begin (), dos_name_short.end (), dos_name_short.begin (), tolower);
                        
                        if (true == scan_all_dos_dirs)
                        {
                            device_names [targetName] = dos_name_short;
                            device_names [dos_name_short] = dos_name_short;
                        }
                        
                        if (device_names_map_tmp.find (targetName) != device_names_map_tmp.end ())
                            device_names [device_names_map_tmp [targetName]] = dos_name_short;
                    }    
                    else
                    {
                        //wprintf (L"\n%s => %s", (*i).c_str (), targetName.c_str ());
                        wstring& dos_name_short = (*i);
                        //wstring dos_name_short ((*i));
                        //transform (dos_name_short.begin (), dos_name_short.end (), dos_name_short.begin (), tolower);
                        
                        if (true == scan_all_dos_dirs)
                        {
                            device_names [targetName] = dos_name_short;
                            device_names [dos_name_short] = dos_name_short;
                        }    
                        
                        if (device_names_map_tmp.find (targetName) != device_names_map_tmp.end ())
                            device_names [device_names_map_tmp [targetName]] = dos_name_short;
                    }    
                }  
            }
        }
    }
    
    return device_names.size () - map_length;
} // get_volume_device_names_w

ptr_to_byte_array 
    get_disk_id_by_storage_property (
        HANDLE   disk_handle,
        char*&   serial_number,
        char*&   product_revision,
        char*&   product_id,
        size_t&  serial_number_length,
        size_t&  product_revision_length,
        size_t&  product_id_length
    )
{
    size_t size = 0;
    if (false == NT::get_disk_id_by_storage_property (disk_handle, NULL, size))
        return ptr_to_byte_array ();
    
    ptr_to_byte_array buffer (new byte[size]);
    if (NULL == buffer.get ())
        return ptr_to_byte_array ();
        
    if (false == NT::get_disk_id_by_storage_property (disk_handle, buffer.get (), size))
        return ptr_to_byte_array ();
        
    NT::get_storage_property_info (buffer.get (), serial_number, product_revision, product_id);
        
    if (true == NT::is_storage_property_serial_number_valid (buffer.get ()))
    {
        serial_number [commonlib::hex2bin (serial_number, reinterpret_cast<byte*> (serial_number), strlen (serial_number))] = 0;
        _strrev (serial_number);
    }

    serial_number_length    = strlen (serial_number);
    product_revision_length = strlen (product_revision);
    product_id_length       = strlen (product_id);
    
    return buffer;
} // get_disk_id_by_storage_property

ptr_to_byte_array 
    get_disk_id_by_smart (
        HANDLE   disk_handle,
        char*&   serial_number,
        char*&   product_revision,
        char*&   product_id,
        size_t&  serial_number_length,
        size_t&  product_revision_length,
        size_t&  product_id_length
    )
{
    size_t size = 0;
    if (false == NT::get_disk_id_by_smart (disk_handle, NULL, size))
        return ptr_to_byte_array ();
    
    ptr_to_byte_array buffer (new byte[size]);
    if (NULL == buffer.get ())
        return ptr_to_byte_array ();
        
    if (false == NT::get_disk_id_by_smart (disk_handle, buffer.get (), size))
        return ptr_to_byte_array ();
        
    NT::get_smart_info (buffer.get (), serial_number, product_revision, product_id, serial_number_length, product_revision_length, product_id_length);

    return buffer;
} // get_disk_id_by_smart

size_t get_disk_id (const std::string& volume_name, std::string& disk_id)
{
    size_t disk_id_length = disk_id.size ();
    
    string canonized_volume_name = canonize_object_name (volume_name);

    string volume_name1 (canonized_volume_name);
    
    transform (volume_name1.begin (), volume_name1.end (), volume_name1.begin (), tolower);
    
    if (string::npos == volume_name1.find ("partition"))
        return 0;    
    
    string disk_link_name;
    
    disk_link_name.append (volume_name1.begin (), volume_name1.begin () + volume_name1.find ("partition"));
    disk_link_name.append ("partition0");
    
    wstring disk_link_name_w; 
    commonlib::string2wstring (disk_link_name_w, disk_link_name);
    
    NT::adjust_privilege ();
    HANDLE disk_handle = NT::open_disk (disk_link_name_w.c_str ());
    if (NULL == disk_handle)
        return 0;
        
    scope_guard disk_handle_guard = make_guard (disk_handle, &::CloseHandle);    
    
    char*   serial_number           = "unknown";
    char*   product_revision        = "unknown";
    char*   product_id              = "unknown";
    size_t  size                    = 0;
    size_t  serial_number_length    = 0;
    size_t  product_revision_length = 0;
    size_t  product_id_length       = 0;
    
    OSVERSIONINFO version_info = { 0 };
    
    version_info.dwOSVersionInfoSize = sizeof (version_info);
    if (FALSE == ::GetVersionEx (&version_info))
    {
        version_info.dwMajorVersion = 6;
        version_info.dwMinorVersion = 0;
    }
    
    ptr_to_byte_array buffer;
    
    if (6 == version_info.dwMajorVersion && 0 == version_info.dwMinorVersion)
    { // windows vista
        //buffer = get_disk_id_by_smart (disk_handle, serial_number, product_revision, product_id, serial_number_length, product_revision_length, product_id_length);
        buffer = get_disk_id_by_storage_property (disk_handle, serial_number, product_revision, product_id, serial_number_length, product_revision_length, product_id_length);
    }
    else if (5 == version_info.dwMajorVersion && 1 == version_info.dwMinorVersion)
    { // windows xp
        buffer = get_disk_id_by_smart (disk_handle, serial_number, product_revision, product_id, serial_number_length, product_revision_length, product_id_length);
    }
    else
    { // other
        buffer = get_disk_id_by_storage_property (disk_handle, serial_number, product_revision, product_id, serial_number_length, product_revision_length, product_id_length);
    }
    
    if (NULL == buffer.get ())
        return 0;
       
    size = 
          serial_number_length
        + product_revision_length
        + product_id_length
        + 3;
    ptr_to_char_array result (new char[size]);
    if (NULL == result.get ())
        return 0;
    
    //result_length = size - 1;
    char* ptr = result.get();
    
    memcpy (ptr, serial_number, serial_number_length);
    ptr += serial_number_length;
    
    *ptr++ = ':';
                
    memcpy (ptr, product_revision, product_revision_length);
    ptr += product_revision_length;
    
    *ptr++ = ':';
    
    memcpy (ptr, product_id, product_id_length);
    ptr += product_id_length;
    
    *ptr++ = '\0';

    for (char* str = result.get (); '\0' != *str; ++str)
    {
        if (':' != *str && '-' != *str && 0 == isalnum (*str))
            *str = '.';
    }
    
    disk_id.append (result.get ());
    
    return disk_id.size () - disk_id_length;
} // get_disk_id


bool 
    add_safe_volume (
        const string&       config_name,            // registry key name
        const string&       safe_volume,            // safe volume name
        const string&       journal_file_name,      // journal file name
        unsigned __int64    journal_size_by_mbytes, // journal size into Mega bytes
        bool                is_active_start         // is first start active? 
    )
{
    bool                install_result      = false;
    
    unsigned __int64    journal_size        = 0;
    unsigned __int64    journal_volume_size = 0;
    string              canonized_safe_volume;
    
    journal_size        = journal_size_by_mbytes * (1024UI64 * 1024UI64); // Mb to bytes
    journal_volume_size = journal_size + (32UI64 * (1024UI64 * 1024UI64));

    try
    {
        if (
               0 >= config_name.size () 
            || 0 >= safe_volume.size ()
            || (32UI64 * (1024UI64 * 1024UI64)) >= journal_size
           )
            return install_result;
            
        canonized_safe_volume = canonize_object_name (safe_volume);
        
        if (0 >= canonized_safe_volume.size ())
            return install_result;
            
        unsigned __int64 file_clusters_count   = 0;
        string           journal_file_clusters = create_journal_file (canonized_safe_volume, journal_volume_size, journal_file_name, file_clusters_count);
        if (0 >= file_clusters_count || 0 >= journal_file_clusters.size ())
            return install_result;
        
        JournalInfo::JournalType::journal_type_t journal_type = JournalInfo::JournalType::Limited_v2; // file journal type
        
        commonlib::config::w32_registry_node root_node (SAFE_VOLUME_SET_NODE_NAME, true);
        
        try
        {
            commonlib::config::w32_registry_node (root_node, config_name, false);
            return install_result; // config already exist
        }
        catch (std::exception&)
        {
        }
        
        commonlib::config::w32_registry_node config_node (root_node, config_name, true);
        
        config_node.setString (SAFE_VOLUME_KEY_NAME, canonized_safe_volume);
        config_node.setString (JOURNAL_CLUSTERS_KEY_NAME, journal_file_clusters);
            
        config_node.setUInt (JOURNAL_TYPE_KEY_NAME, journal_type);
        config_node.setUInt (JOURNAL_SIZE_KEY_NAME, static_cast <unsigned int> (journal_size_by_mbytes));

        if (0 < journal_file_name.size ())
            config_node.setString (JOURNAL_FILE_NAME_KEY_NAME, journal_file_name);

        config_node.setBool (JOURNAL_ACTIVE_FIRST_START, is_active_start);
        
        install_result = true;
    }
    catch (std::exception&)
    {
        install_result = false;
    }
    
    return install_result;
} // add_safe_volume

bool
    set_journal_file_info (
        const std::string&  config_name,
        const std::string&  journal_file_name,
        const std::string&  journal_file_clusters
    )
{
    try
    {
        commonlib::config::w32_registry_node root_node (ROOT_NODE_NAME/*SAFE_VOLUME_SET_NODE_NAME*/, true);
        commonlib::config::w32_registry_node config_node (root_node, config_name, true);
        
        if (0 < journal_file_name.size ())
            config_node.setString (JOURNAL_FILE_NAME_KEY_NAME, journal_file_name);
        
        config_node.setString (JOURNAL_CLUSTERS_KEY_NAME, journal_file_clusters);
    }
    catch (std::exception&)
    {
        return false;
    }
        
    return true;
} // set_journal_file_info

bool set_user_id (const std::string& user_id, unsigned __int64& timestamp)
{
    try
    {
        commonlib::config::w32_registry_node w32_registry_node (USER_NODE_NAME, true);
        
        w32_registry_node.setString (USER_ID_NAME, user_id);
        timestamp = w32_registry_node.get_node_last_write_time ();
    }
    catch (std::exception&)
    {
        return false;
    }
    
    return true;
} // set_user_id
    
bool get_user_id (std::string& user_id, unsigned __int64& timestamp)
{
    try
    {
        commonlib::config::w32_registry_node w32_registry_node (USER_NODE_NAME, true);
        
        user_id   = w32_registry_node.getString (USER_ID_NAME);
        timestamp = w32_registry_node.get_node_last_write_time ();
    }
    catch (std::exception&)
    {
        return false;
    }
    
    return true;
} // get_user_id


string create_journal_file (const string& safe_volume, unsigned __int64 file_size, const string& _journal_file_name, unsigned __int64& file_clusters_count)
{
    wstring journal_file_name;
    
    commonlib::string2wstring (journal_file_name, _journal_file_name);
    if (0 >= journal_file_name.size ())
        journal_file_name.assign (L"$udjour$.$$$");
    
    string               result_clusters;
    
    wstring              w_safe_volume;
    w_device_names_map_t device_names_map;
    wstring              dos_safe_volume;
    
    file_clusters_count = 0;
    
    commonlib::string2wstring (w_safe_volume, safe_volume);
    transform (w_safe_volume.begin (), w_safe_volume.end (), w_safe_volume.begin (), tolower);
    
    //fill_device_names_map (device_names_map);
    get_volume_device_names_w (device_names_map, true);
    
    if (device_names_map.find (w_safe_volume) != device_names_map.end ())
        dos_safe_volume = device_names_map [w_safe_volume];
        
    if (0 >= dos_safe_volume.size ())
        return result_clusters;
        
    wstring            journal_file_path;    
    
    journal_file_path.append (dos_safe_volume).append (L"/").append (journal_file_name);

#if _DEBUG
    HANDLE file_handle = 
        ::CreateFileW (
            journal_file_path.c_str (),
            GENERIC_WRITE,
            0, // sharing
            0,
            OPEN_ALWAYS,
            FILE_ATTRIBUTE_NORMAL | FILE_FLAG_NO_BUFFERING, // use FILE_FLAG_NO_BUFFERING
            0
        );
#else
    HANDLE file_handle = 
        ::CreateFileW (
            journal_file_path.c_str (),
            GENERIC_WRITE,
            0, // sharing
            0,
            CREATE_ALWAYS,
            FILE_ATTRIBUTE_NORMAL | FILE_FLAG_NO_BUFFERING, // use FILE_FLAG_NO_BUFFERING
            0
        );
#endif
        
    if (INVALID_HANDLE_VALUE == file_handle)
        return result_clusters;
    scope_guard file_guard        = make_guard (journal_file_path.c_str (), &::DeleteFileW);        
    scope_guard file_handle_guard = make_guard (file_handle, &::CloseHandle);    
    
    LARGE_INTEGER file_offset;
    
    file_offset.QuadPart = file_size;
    
    if (FALSE == ::SetFilePointerEx (file_handle, file_offset, NULL, FILE_BEGIN))
        return result_clusters;
        
    if (FALSE == ::SetEndOfFile (file_handle))
        return result_clusters;
        
    if (FALSE == ::FlushFileBuffers (file_handle))
        return result_clusters;    
        
    file_handle_guard.free ();    

    file_space::file_clusters_t  file_clusters;
    unsigned __int64 clusters_count = file_space::get_file_clusters (string (journal_file_path.begin (), journal_file_path.end ()), file_clusters);
    
    unsigned __int64 clusters_size = 0;
    for (file_space::file_clusters_t::iterator i = file_clusters.begin (); i != file_clusters.end (); ++i)
    {
        clusters_size += (*i).m_size;
    }
    
    if (clusters_size < file_size)
        return result_clusters;
        
    size_t result_array_size = 0;
    unsigned char* clusters_array = file_space::file_clusters2byte_array (file_clusters, result_array_size);
    
    size_t str_length = commonlib::bin2hex (clusters_array, result_array_size, result_clusters);
    
    if (0 < str_length)
    {
        file_guard.release ();
        file_clusters_count = clusters_count;
    }
        
    return result_clusters;    
} // create_journal_file

wstring search_link_to_volume (ntobj::StringList partitionList, const wstring& objectName)
{
    wstring linkName;

    for (ntobj::StringList::iterator i = partitionList.begin (); i != partitionList.end (); ++i)
    {
        wstring targetName = ntobj::QuerySymLinkTarget ((*i), ntobj::Tolower);
        if (0 == (*i).compare (objectName) || 0 == targetName.compare (objectName))
        {
            linkName = (*i);
            break;
        }  
    } //

    return linkName;
} // search_link_to_volume

// canonize object name to following format: \device\harddisk0\partition1
string canonize_object_name (const string& objectName)
{
    string      convertedObjectName;

    wstring     w_objectName;
    wstring     w_convertedObjectName;

    commonlib::string2wstring (w_objectName, objectName);
    transform (w_objectName.begin (), w_objectName.end (), w_objectName.begin (), tolower);

    static const wchar_t*   hddRootDir   = L"\\Device\\Harddisk";
    static const wchar_t*   dos2kRootDir = L"\\GLOBAL??";
    static const wchar_t*   dosRootDir   = L"\\??";
    wchar_t                 number [16];
    ntobj::StringList       hddDeviceList;
    ntobj::StringList       dosDeviceList;

    for (int ind=0; ; ++ind)
    {
        swprintf (number, L"%u", ind);
        if (0 == ntobj::QueryXxx (wstring (hddRootDir) + wstring (number), hddDeviceList, ntobj::SymbolicLink, ntobj::Tolower))
            break;
    }   

    ntobj::QueryXxx (wstring (dos2kRootDir), dosDeviceList, ntobj::SymbolicLink, ntobj::Tolower);
    ntobj::QueryXxx (wstring (dosRootDir), dosDeviceList, ntobj::SymbolicLink, ntobj::Tolower);
    
    if (0 < dosDeviceList.size ())
    {
        for (int ind='a'; ind <= 'z'; ++ind)
        {
            swprintf (number, L"%c:", ind);
            for (ntobj::StringList::iterator i = dosDeviceList.begin (); i != dosDeviceList.end (); ++i)
            {
                if (
                    (-1 != (*i).find (number))
                    && (-1 != (*i).find (w_objectName)) 
                   ) 
                {
                    w_convertedObjectName = search_link_to_volume (hddDeviceList, ntobj::QuerySymLinkTarget ((*i), ntobj::Tolower));
                    if (0 < w_convertedObjectName.size ())
                    {
                        commonlib::wstring2string (convertedObjectName, w_convertedObjectName);
                        break;
                    }
                }  
            }
        }
    } // if (0 < dosDeviceList.size ())

    if (0 >= convertedObjectName.size ())
    {
        w_convertedObjectName = search_link_to_volume (hddDeviceList, w_objectName);
        if (0 < w_convertedObjectName.size ())
            commonlib::wstring2string (convertedObjectName, w_convertedObjectName);
    } // if (0 >= convertedObjectName.size ())

    return convertedObjectName;
} // canonize_object_name

} // namespace udisk

