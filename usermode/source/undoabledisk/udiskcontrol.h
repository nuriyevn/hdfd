//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     udiskcontrol.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:11:58 2004
//  
// Revision History:
//  
////

#ifndef _UNDOABLE_DISK_CONTROL_H_
 #define _UNDOABLE_DISK_CONTROL_H_

#include "../commonclasses/cntdrivercontrol/cntdrivercontrol.h"
#include "../../../kernelmode/source/undoabledisk/common_drv.h"
#include "../../../kernelmode/source/undoabledisk/auth_info.h"
#include "../../../kernelmode/source/undoabledisk/ctrl_params.h"
#include "../../../kernelmode/source/undoabledisk/volume_pair.h"
#include "../../../kernelmode/source/undoabledisk/guard_pair.h"
#include "../../../kernelmode/source/undoabledisk/journal_info.h"
#include "../../../kernelmode/source/undoabledisk/online_commit_support.h"

#include <string>
#include <list>
#include <hash_map>

#include <kclass/kioctldata.h>

using namespace kclass;
using namespace std;

class UDiskControl;
//*****************************************************************//

class UDiskControl : public CNtDriverControl
{
  public:
    typedef     
        list <string>   
            list_of_strings;
            
    typedef
        stdext::hash_map <std::string, std::string>   
            volume_device_names_t;


  public:
             UDiskControl ();
    virtual ~UDiskControl ();

    bool     getVersion (DWORD& rdwVersion);
    DWORD    getVersion ();
    
    bool     getCurrentMode (ctrl_params_t::Mode::mode_t& rMode, const string& safe_volume_link = "");
    ctrl_params_t::Mode::mode_t getCurrentMode (const string& safe_volume_link = "");
    
    bool     getMode (ctrl_params_t::Mode::mode_t& rMode, const string& safe_volume_link = "");
    ctrl_params_t::Mode::mode_t getMode (const string& safe_volume_link = "");
    
    bool     getStartAction (ctrl_params_t::Action::action_t& rAction, const string& safe_volume_link = "");
    ctrl_params_t::Action::action_t getStartAction (const string& safe_volume_link = "");
    
    bool     getPassiveCounter (unsigned long& rCounter, const string& safe_volume_link = "");
    unsigned long getPassiveCounter (const string& safe_volume_link = "");
    
    bool     getSizeAdminArea (unsigned long& rSize, const string& safe_volume_link = "");
    unsigned long getSizeAdminArea (const string& safe_volume_link = "");
    
    bool     getVolumeInfo (volume_pair_t& volumeInfo, const string& safe_volume_link = "");
    bool     getGuardInfo (guard_pair_t& guardInfo, const string& safe_volume_link = "");
    bool     getJournalInfo (journal_info_t& journalInfo, const string& safe_volume_link = "");
    
    bool     getTrialCounter (unsigned long& trial_counter, const string& safe_volume_link = "");
    unsigned long getTrialCounter (const string& safe_volume_link = "");
    
    bool     isLicenseValid (bool& is_license_valid, const string& safe_volume_link = "");
    bool     isLicenseValid (const string& safe_volume_link = "");
   
    bool     getCtrlParams (ctrl_params_t& params, const string& safe_volume_link = "");
    
    bool     setMode (ctrl_params_t::Mode::mode_t mode, const string& safe_volume_link = "");
    bool     setStartAction (ctrl_params_t::Action::action_t action, const string& safe_volume_link = "");
    bool     setPassiveCounter (unsigned long counter, const string& safe_volume_link = "");
    bool     setSizeAdminArea (unsigned long size, const string& safe_volume_link = "");
    
    unsigned long readAdminArea (void* readData, unsigned long size, const string& safe_volume_link = "");
    unsigned long writeAdminArea (void* writeData, unsigned long size, const string& safe_volume_link = "");
    
    bool     setAuthenticationInfo (const auth_info_t& info);
    bool     changePassword (const string& password, const string& safe_volume_link = "");
    
    bool     onlineCommit (const string& safe_volume_link = "");
    bool     getCommitStatus (online_commit::state_t& state, const string& safe_volume_link = "");
    bool     waitCommitFinished (online_commit::state_t& state, const string& safe_volume_link = "");
    
    bool     getSafeVolumeNames (list_of_strings& volume_names);
    
    unsigned long getDiskId (unsigned char* disk_id_array, unsigned long disk_id_length, const string& safe_volume_link = "");

    size_t   getVolumeDeviceNames (volume_device_names_t& device_names);
    
  protected:
    bool     sendCommand (KIOCtlData& data);
   
  private:
    UDiskControl (const UDiskControl&) {};
    UDiskControl& operator=(const UDiskControl& right) { return *this; };

  protected:
}; // UDiskControl

#endif //_UNDOABLE_DISK_CONTROL_H_
