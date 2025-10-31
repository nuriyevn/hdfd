
#include <windows.h>

#include "udiskcontrol_api_v1.h" 

#include "udiskcontrol.h"
#include "udisk_support.h"
#include "addfilter.h"

using namespace kclass;
using namespace std;

extern "C" {

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_GetCurrentMode (HANDLE_UDC handle, ctrl_params_t::Mode::mode_t& rMode, const string& safe_volume)
{
  if (NULL != handle)
    return static_cast <UDiskControl*> (handle)->getCurrentMode (rMode, safe_volume);
  return false;
} // GetCurrentMode

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_GetMode (HANDLE_UDC handle, ctrl_params_t::Mode::mode_t& rMode, const string& safe_volume)
{
  if (NULL != handle)
    return static_cast <UDiskControl*> (handle)->getMode (rMode, safe_volume);
  return false;
} // GetMode

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_GetStartAction (HANDLE_UDC handle, ctrl_params_t::Action::action_t& rAction, const string& safe_volume)
{
  if (NULL != handle)
    return static_cast <UDiskControl*> (handle)->getStartAction (rAction, safe_volume);
  return false;  
} // GetStartAction

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_GetPassiveCounter (HANDLE_UDC handle, unsigned long& rCounter, const string& safe_volume)
{
  if (NULL != handle)
    return static_cast <UDiskControl*> (handle)->getPassiveCounter (rCounter, safe_volume);
  return false;  
} // GetPassiveCounter

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_GetSizeAdminArea (HANDLE_UDC handle, unsigned long& rSize, const string& safe_volume)
{
  if (NULL != handle)
    return static_cast <UDiskControl*> (handle)->getSizeAdminArea (rSize, safe_volume);
  return false;  
} // GetSizeAdminArea

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_GetVolumeInfo (HANDLE_UDC handle, volume_pair_t& volumeInfo, const string& safe_volume)
{
  if (NULL != handle)
    return static_cast <UDiskControl*> (handle)->getVolumeInfo (volumeInfo, safe_volume);
  return false;  
} // UDC_GetVolumeInfo

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_GetGuardInfo (HANDLE_UDC handle, guard_pair_t& guardInfo, const string& safe_volume)
{
  if (NULL != handle)
    return static_cast <UDiskControl*> (handle)->getGuardInfo (guardInfo, safe_volume);
  return false;  
} // UDC_GetGuardInfo

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_GetJournalInfo (HANDLE_UDC handle, journal_info_t& journalInfo, const string& safe_volume)
{
  if (NULL != handle)
    return static_cast <UDiskControl*> (handle)->getJournalInfo (journalInfo, safe_volume);
  return false;  
} // UDC_GetJournalInfo

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_GetTrialCounter (HANDLE_UDC handle, unsigned long& trial_counter, const string& safe_volume)
{
  if (NULL != handle)
    return static_cast <UDiskControl*> (handle)->getTrialCounter (trial_counter, safe_volume);
  return false;  
} // UDC_GetTrialCounter

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_IsLicenseValid (HANDLE_UDC handle, bool& is_license_valid, const string& safe_volume)
{
  if (NULL != handle)
    return static_cast <UDiskControl*> (handle)->isLicenseValid (is_license_valid, safe_volume);
  return false;  
} // UDC_IsLicenseValid

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_GetCtrlParams (HANDLE_UDC handle, ctrl_params_t& params, const string& safe_volume)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->getCtrlParams (params, safe_volume);
    return false; 
} // UDC_GetCtrlParams

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_SetMode (HANDLE_UDC handle, ctrl_params_t::Mode::mode_t mode, const string& safe_volume)
{
  if (NULL != handle)
    return static_cast <UDiskControl*> (handle)->setMode (mode, safe_volume);
  return false;  
} // SetMode

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_SetStartAction (HANDLE_UDC handle, ctrl_params_t::Action::action_t action, const string& safe_volume)
{
  if (NULL != handle)
    return static_cast <UDiskControl*> (handle)->setStartAction (action, safe_volume);
  return false;  
} // SetStartAction

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_SetPassiveCounter (HANDLE_UDC handle, unsigned long counter, const string& safe_volume)
{
  if (NULL != handle)
    return static_cast <UDiskControl*> (handle)->setPassiveCounter (counter, safe_volume);
  return false;  
} // SetPassiveCounter

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_SetSizeAdminArea (HANDLE_UDC handle, unsigned long size, const string& safe_volume)
{
  if (NULL != handle)
    return static_cast <UDiskControl*> (handle)->setSizeAdminArea (size, safe_volume);
  return false;  
} // SetSizeAdminArea
                             
UDC_DLL_EXPORT 
unsigned long UDC_CALL_TYPE UDC_ReadAdminArea (HANDLE_UDC handle, void* readData, unsigned long size, const string& safe_volume)
{
  if (NULL != handle)
    return static_cast <UDiskControl*> (handle)->readAdminArea (readData, size, safe_volume);
  return 0;  
} // ReadAdminArea

UDC_DLL_EXPORT 
unsigned long UDC_CALL_TYPE UDC_WriteAdminArea (HANDLE_UDC handle, void* writeData, unsigned long size, const string& safe_volume)
{
  if (NULL != handle)
    return static_cast <UDiskControl*> (handle)->writeAdminArea (writeData, size, safe_volume);
  return 0;  
} // WriteAdminArea
                             
UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_SetAuthenticationInfo (HANDLE_UDC handle, auth_info_t& info)
{
  if (NULL != handle)
    return static_cast <UDiskControl*> (handle)->setAuthenticationInfo (info);
  return false;  
} // SetAuthenticationInfo

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_ChangePassword (HANDLE_UDC handle, const string& password, const string& safe_volume)
{
  if (NULL != handle)
    return static_cast <UDiskControl*> (handle)->changePassword (password, safe_volume);
  return false;  
} // ChangePassword

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_SetLicense (const std::string& license)
{
    return udisk::set_license_sign (license);
} // UDC_SetLicense

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_GetLicense (std::string& license)
{
    return udisk::get_license_sign (license);
} // UDC_GetLicense

bool UDC_CALL_TYPE UDC_SetUserId (const std::string& user_id, unsigned __int64& timestamp)
{
    return udisk::set_user_id (user_id, timestamp);
} // UDC_SetUserId
    
bool UDC_CALL_TYPE UDC_GetUserId (std::string& user_id, unsigned __int64& timestamp)
{
    return udisk::get_user_id (user_id, timestamp);
} // UDC_GetUserId
    
UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_SimpleInstallFilter (const string& infFilePath)
{
    return simple_install_filter (infFilePath, true, "132");
} // UDC_SimpleInstallFilter

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE 
    UDC_InstallFilter (
        const string& infFilePath, 
        const string& _safeVolume, 
        const string& _journalVolume, 
        const string& _safeDisk, 
        const string& _journalDisk, 
        const string& journalType, 
        const string& journalSize, 
        const string& journal_file_name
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
    UDC_SimpleInstallFilterParam (
        const string& infFilePath,
        const string& param
    )
{
    return simple_install_filter (infFilePath, true, param);
} // UDC_SimpleInstallFilterParam

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE 
    UDC_InstallFilterParam (
        const string& infFilePath, 
        const string& _safeVolume, 
        const string& _journalVolume, 
        const string& _safeDisk, 
        const string& _journalDisk, 
        const string& journalType, 
        const string& journalSize, 
        const string& journal_file_name,
        const string& param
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
size_t UDC_CALL_TYPE UDC_GetVolumeDeviceNames (volume_device_names_t& device_names)
{
    return udisk::get_volume_device_names_a (static_cast<udisk::device_names_map_t&> (device_names));
} // UDC_GetVolumeDeviceNames

UDC_DLL_EXPORT 
size_t UDC_CALL_TYPE UDC_GetVolumeDeviceNamesEx (HANDLE_UDC handle, volume_device_names_t& device_names)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->getVolumeDeviceNames (device_names);
    
    return 0;
} // UDC_GetVolumeDeviceNamesEx

UDC_DLL_EXPORT 
size_t UDC_CALL_TYPE UDC_GetDiskId (const std::string& volume_name, std::string& disk_id)
{
    return udisk::get_disk_id (volume_name, disk_id);
} // UDC_GetDiskId

UDC_DLL_EXPORT 
unsigned long UDC_CALL_TYPE UDC_GetDiskIdEx (HANDLE_UDC handle, unsigned char* disk_id_array, unsigned long disk_id_length, const string& safe_volume)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->getDiskId (disk_id_array, disk_id_length, safe_volume);
    return 0;  
} // UDC_GetDiskIdEx

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_OnLineCommit (HANDLE_UDC handle, const string& safe_volume)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->onlineCommit (safe_volume);
    return false;  
} // UDC_OnLineCommit

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_GetOnlineCommitStatus (HANDLE_UDC handle, online_commit::state_t& state, const string& safe_volume)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->getCommitStatus (state, safe_volume);
    return false;  
} // UDC_GetOnlineCommitStatus

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_WaitOnlineCommitFinished (HANDLE_UDC handle, online_commit::state_t& state, const string& safe_volume)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->waitCommitFinished (state, safe_volume);
    return false;
} // UDC_WaitOnlineCommitFinished

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_GetSafeVolumeNames (HANDLE_UDC handle, list_of_strings& volume_names)
{
    if (NULL != handle)
        return static_cast <UDiskControl*> (handle)->getSafeVolumeNames (volume_names);
    return false;
} // UDC_GetSafeVolumeNames

UDC_DLL_EXPORT 
bool UDC_CALL_TYPE UDC_ProtectNewVolume (const std::string& config_name, const std::string& safe_volume, const std::string& journal_file_name, unsigned __int64 journal_size_by_mbytes, bool is_active_start)
{
    return udisk::add_safe_volume (config_name, safe_volume, journal_file_name, journal_size_by_mbytes, is_active_start);
} // UDC_ProtectNewVolume


}
