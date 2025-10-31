
#ifndef _um_undoabledisk_support_h_
 #define _um_undoabledisk_support_h_

#include <string>
#include <hash_map>

namespace udisk { 

typedef stdext::hash_map <std::wstring, std::wstring> w_device_names_map_t;
typedef stdext::hash_map <std::string, std::string>   device_names_map_t;

bool    set_license_sign (const std::string& license_sign);
bool    get_license_sign (std::string& license_sign);

size_t  get_disk_id (const std::string& volume_name, std::string& disk_id);

size_t  get_volume_device_names_a (device_names_map_t& device_names, bool scan_all_dos_dirs = false);
size_t  get_volume_device_names_w (w_device_names_map_t& device_names, bool scan_all_dos_dirs = false);

bool 
    add_safe_volume (
        const std::string&  config_name,            // registry key name
        const std::string&  safe_volume,            // safe volume name
        const std::string&  journal_file_name,      // journal file name
        unsigned __int64    journal_size_by_mbytes, // journal size into Mega bytes
        bool                is_active_start         // is first start active? 
    );
    
bool
    set_journal_file_info (
        const std::string&  config_name,
        const std::string&  journal_file_name,
        const std::string&  journal_file_clusters
    );
    
bool 
    set_user_id (
        const std::string& user_id,
        unsigned __int64& timestamp
    );
    
bool    
    get_user_id (
        std::string& user_id,
        unsigned __int64& timestamp
    );
} // namespace udisk

#endif // _um_undoabledisk_support_h_