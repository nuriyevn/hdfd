
#include <windows.h>

#include "udiskcontrol_api_v2.h" 

#include "udiskcontrol.h"
#include "udisk_support.h"
#include "addfilter.h"

using namespace kclass;
using namespace std;

extern "C" {

UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_GetCurrentMode_v2 (
    HANDLE_UDC handle, 
    ctrl_params_t::Mode::mode_t& rMode, 
    const char* safe_volume
)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->getCurrentMode (rMode, safe_volume);
    return false;
} // GetCurrentMode

UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_GetMode_v2 (
    HANDLE_UDC handle, 
    ctrl_params_t::Mode::mode_t& rMode, 
    const char* safe_volume
)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->getMode (rMode, safe_volume);
    return false;
} // GetMode

UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_GetStartAction_v2 (
    HANDLE_UDC handle, 
    ctrl_params_t::Action::action_t& rAction, 
    const char* safe_volume
)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->getStartAction (rAction, safe_volume);
    return false;  
} // GetStartAction

UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_GetPassiveCounter_v2 (
    HANDLE_UDC handle, 
    unsigned long& rCounter, 
    const char* safe_volume
)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->getPassiveCounter (rCounter, safe_volume);
    return false;  
} // GetPassiveCounter

UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_GetSizeAdminArea_v2 (
    HANDLE_UDC handle, 
    unsigned long& rSize, 
    const char* safe_volume
)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->getSizeAdminArea (rSize, safe_volume);
    return false;  
} // GetSizeAdminArea

UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_GetVolumeInfo_v2 (
    HANDLE_UDC handle, 
    volume_pair_t** volumeInfo, 
    const char* safe_volume
)
{
    if (NULL != handle && NULL != (*volumeInfo = new volume_pair_t ()))
    {
        if (true == static_cast <UDiskControl*> (handle)->getVolumeInfo (*(*volumeInfo), safe_volume))
            return true;
        delete *volumeInfo;
    }
    
    *volumeInfo = NULL;
    return false;  
} // UDC_GetVolumeInfo

UDC_DLL_EXPORT 
void 
UDC_CALL_TYPE 
UDC_FreeVolumeInfo_v2 (
    volume_pair_t* volumeInfo
)
{
    if (NULL != volumeInfo)
        delete volumeInfo;
} // UDC_FreeVolumeInfo_v2


UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_GetGuardInfo_v2 (
    HANDLE_UDC handle, 
    guard_pair_t** guardInfo, 
    const char* safe_volume
)
{
    if (NULL != handle && NULL != (*guardInfo = new guard_pair_t ()))
    {
        if (true == static_cast <UDiskControl*> (handle)->getGuardInfo (*(*guardInfo), safe_volume))
            return true;
        delete *guardInfo;
    }
    
    return false;  
} // UDC_GetGuardInfo

UDC_DLL_EXPORT 
void 
UDC_CALL_TYPE 
UDC_FreeGuardInfo_v2 (
    guard_pair_t* guardInfo
)
{
    if (NULL != guardInfo)
        delete guardInfo;
} // UDC_FreeGuardInfo_v2

UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_GetJournalInfo_v2 (
    HANDLE_UDC handle, 
    journal_info_t** journalInfo, 
    const char* safe_volume
)
{
    if (NULL != handle && NULL != (*journalInfo = new journal_info_t ()))
    {
        if (true == static_cast <UDiskControl*> (handle)->getJournalInfo (*(*journalInfo), safe_volume))
            return true;
        delete *journalInfo;
    }
  
  *journalInfo = NULL;
  return false;  
} // UDC_GetJournalInfo

UDC_DLL_EXPORT 
void 
UDC_CALL_TYPE 
UDC_FreeJournalInfo_v2 (
    journal_info_t* journalInfo
)
{
    if (NULL != journalInfo)
        delete journalInfo;
} // UDC_FreeJournalInfo_v2

UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_GetTrialCounter_v2 (
    HANDLE_UDC handle, 
    unsigned long& trial_counter, 
    const char* safe_volume
)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->getTrialCounter (trial_counter, safe_volume);
    return false;  
} // UDC_GetTrialCounter

UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_IsLicenseValid_v2 (
    HANDLE_UDC handle, 
    bool& is_license_valid, 
    const char* safe_volume
)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->isLicenseValid (is_license_valid, safe_volume);
    return false;  
} // UDC_IsLicenseValid

UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_GetCtrlParams_v2 (
    HANDLE_UDC handle, 
    ctrl_params_t** params, 
    const char* safe_volume
)
{
    if (NULL != handle && NULL != (*params = new ctrl_params_t (-1)))
    {
        if (true == static_cast <UDiskControl*> (handle)->getCtrlParams (*(*params), safe_volume))
            return true;
        delete *params;
    }
    
    *params = NULL;
    return false; 
} // UDC_GetCtrlParams

UDC_DLL_EXPORT 
void 
UDC_CALL_TYPE 
UDC_FreeCtrlParams_v2 (
    ctrl_params_t* params
)
{
    if (NULL != params)
        delete params;
} // UDC_FreeCtrlParams_v2

UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_SetMode_v2 (
    HANDLE_UDC handle, 
    ctrl_params_t::Mode::mode_t mode, 
    const char* safe_volume
)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->setMode (mode, safe_volume);
    return false;  
} // SetMode

UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_SetStartAction_v2 (
    HANDLE_UDC handle, 
    ctrl_params_t::Action::action_t action, 
    const char* safe_volume
)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->setStartAction (action, safe_volume);
    return false;  
} // SetStartAction

UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_SetPassiveCounter_v2 (
    HANDLE_UDC handle, 
    unsigned long counter, 
    const char* safe_volume
)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->setPassiveCounter (counter, safe_volume);
    return false;  
} // SetPassiveCounter

UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_SetSizeAdminArea_v2 (
    HANDLE_UDC handle, 
    unsigned long size, 
    const char* safe_volume
)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->setSizeAdminArea (size, safe_volume);
    return false;  
} // SetSizeAdminArea
                             
UDC_DLL_EXPORT 
unsigned long 
UDC_CALL_TYPE 
UDC_ReadAdminArea_v2 (
    HANDLE_UDC handle, 
    void* readData, 
    unsigned long size, 
    const char* safe_volume
)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->readAdminArea (readData, size, safe_volume);
    return 0;  
} // ReadAdminArea

UDC_DLL_EXPORT 
unsigned long 
UDC_CALL_TYPE 
UDC_WriteAdminArea_v2 (
    HANDLE_UDC handle, 
    void* writeData, 
    unsigned long size, 
    const char* safe_volume
)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->writeAdminArea (writeData, size, safe_volume);
    return 0;  
} // WriteAdminArea
                             
UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_SetAuthenticationInfo_v2 (
    HANDLE_UDC handle, 
    const auth_info_t& info
)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->setAuthenticationInfo (info);
    return false;  
} // SetAuthenticationInfo

UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_ChangePassword_v2 (
    HANDLE_UDC handle, 
    const char* password, 
    const char* safe_volume
)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->changePassword (password, safe_volume);
    return false;  
} // ChangePassword

UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_SetLicense_v2 (
    const char* license
)
{
    return udisk::set_license_sign (license);
} // UDC_SetLicense

UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_GetLicense_v2 (
    std::string** license
)
{
    if (NULL != (*license = new std::string ()))
    {
        if (true == udisk::get_license_sign (*(*license)))
            return true;
        delete *license;
    }
    
    *license = NULL;
    return false;
} // UDC_GetLicense

UDC_DLL_EXPORT 
void 
UDC_CALL_TYPE 
UDC_FreeString_v2 (
    std::string* str
)
{
    if (NULL != str)
        delete str;
} // UDC_FreeString_v2

UDC_DLL_EXPORT
bool 
UDC_CALL_TYPE 
UDC_SetUserId_v2 (
    const char* user_id, 
    unsigned __int64& timestamp
)
{
    return udisk::set_user_id (user_id, timestamp);
} // UDC_SetUserId
    
UDC_DLL_EXPORT
bool 
UDC_CALL_TYPE 
UDC_GetUserId_v2 (
    std::string** user_id, 
    unsigned __int64& timestamp
)
{
    if (NULL != (*user_id = new std::string ()))
    {
        if (true == udisk::get_user_id (*(*user_id), timestamp))
            return true;
        delete *user_id;
    }
    
    return false;
} // UDC_GetUserId
    
UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_SimpleInstallFilter_v2 (
    const char* infFilePath
)
{
    return simple_install_filter (infFilePath, true, "132");
} // UDC_SimpleInstallFilter

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE 
UDC_InstallFilter_v2 (
    const char* infFilePath, 
    const char* _safeVolume, 
    const char* _journalVolume, 
    const char* _safeDisk, 
    const char* _journalDisk, 
    const char* journalType, 
    const char* journalSize, 
    const char* journal_file_name
)
{
    return 
        InstallFilter (
            infFilePath, 
            _safeVolume, 
            _journalVolume, 
            _safeDisk, 
            _journalDisk, 
            journalType, 
            journalSize, 
            journal_file_name, 
            true,
            "132"
        );
} // UDC_InstallFilter

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE 
UDC_SimpleInstallFilterParam_v2 (
    const char* infFilePath,
    const char* param
)
{
    return simple_install_filter (infFilePath, true, param);
} // UDC_SimpleInstallFilterParam

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE 
UDC_InstallFilterParam_v2 (
    const char* infFilePath, 
    const char* _safeVolume, 
    const char* _journalVolume, 
    const char* _safeDisk, 
    const char* _journalDisk, 
    const char* journalType, 
    const char* journalSize, 
    const char* journal_file_name,
    const char* param
)
{
    return 
        InstallFilter (
            infFilePath, 
            _safeVolume, 
            _journalVolume, 
            _safeDisk, 
            _journalDisk, 
            journalType, 
            journalSize, 
            journal_file_name, 
            true,
            param
        );
} // UDC_InstallFilterParam

UDC_DLL_EXPORT 
size_t 
UDC_CALL_TYPE 
UDC_GetVolumeDeviceNames_v2 (
    volume_device_names_t** device_names
)
{
    if (NULL != (*device_names = new volume_device_names_t ()))
    {
        size_t res = 0;
        if (0 != (res = udisk::get_volume_device_names_a (static_cast<udisk::device_names_map_t&> (*(*device_names)))))
            return res;
        delete *device_names;
    }
    
    *device_names = NULL;
    return 0;
} // UDC_GetVolumeDeviceNames

UDC_DLL_EXPORT 
void 
UDC_CALL_TYPE 
UDC_FreeVolumeDeviceNames_v2 (
    volume_device_names_t* device_names
)
{
    if (NULL != device_names)
        delete device_names;
} // UDC_FreeVolumeDeviceNames_v2

UDC_DLL_EXPORT 
size_t 
UDC_CALL_TYPE 
UDC_GetVolumeDeviceNamesEx_v2 (
    HANDLE_UDC handle, 
    volume_device_names_t** device_names
)
{
    if (NULL != handle && NULL != (*device_names = new volume_device_names_t ()))
    {
        size_t res = 0;
        if (0 != (res = static_cast <UDiskControl*> (handle)->getVolumeDeviceNames (*(*device_names))))
            return res;
        delete *device_names;
    }
    
    *device_names = NULL;
    return 0;
} // UDC_GetVolumeDeviceNamesEx

UDC_DLL_EXPORT 
size_t 
UDC_CALL_TYPE 
UDC_GetDiskId_v2 (
    const char* volume_name, 
    std::string** disk_id
)
{
    if (NULL != (*disk_id = new std::string ()))
    {
        size_t res = 0;
        if (0 != (res = udisk::get_disk_id (volume_name, *(*disk_id))))
            return res;
        delete *disk_id;
    }
    
    return 0;
} // UDC_GetDiskId

UDC_DLL_EXPORT 
unsigned long 
UDC_CALL_TYPE 
UDC_GetDiskIdEx_v2 (
    HANDLE_UDC handle, 
    unsigned char* disk_id_array, 
    unsigned long disk_id_length, 
    const char* safe_volume
)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->getDiskId (disk_id_array, disk_id_length, safe_volume);
    return 0;  
} // UDC_GetDiskIdEx

UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_OnLineCommit_v2 (
    HANDLE_UDC handle, 
    const char* safe_volume
)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->onlineCommit (safe_volume);
    return false;  
} // UDC_OnLineCommit

UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_GetOnlineCommitStatus_v2 (
    HANDLE_UDC handle, 
    online_commit::state_t& state, 
    const char* safe_volume
)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->getCommitStatus (state, safe_volume);
    return false;  
} // UDC_GetOnlineCommitStatus

UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_WaitOnlineCommitFinished_v2 (
    HANDLE_UDC handle, 
    online_commit::state_t& state, 
    const char* safe_volume
)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->waitCommitFinished (state, safe_volume);
    return false;
} // UDC_WaitOnlineCommitFinished

UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_GetSafeVolumeNames_v2 (
    HANDLE_UDC handle, 
    list_of_strings** volume_names
)
{
    if (NULL != handle && (*volume_names = new list_of_strings ()))
    {
        if (true == static_cast <UDiskControl*> (handle)->getSafeVolumeNames (*(*volume_names)))
            return true;
        delete *volume_names;
    }
    
    *volume_names = NULL;
    return false;
} // UDC_GetSafeVolumeNames

UDC_DLL_EXPORT 
void 
UDC_CALL_TYPE 
UDC_FreeListOfStrings_v2 (
    list_of_strings* strs
)
{
    if (NULL != strs)
        delete strs;
} // UDC_FreeListOfStrings_v2

UDC_DLL_EXPORT 
bool 
UDC_CALL_TYPE 
UDC_ProtectNewVolume_v2 (
    const char* config_name, 
    const char* safe_volume, 
    const char* journal_file_name, 
    unsigned __int64 journal_size_by_mbytes, 
    bool is_active_start
)
{
    return udisk::add_safe_volume (config_name, safe_volume, journal_file_name, journal_size_by_mbytes, is_active_start);
} // UDC_ProtectNewVolume


}
