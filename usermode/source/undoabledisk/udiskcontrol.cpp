//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     udiskcontrol.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:11:57 2004
//  
// Revision History:
//  
////

#include "udiskcontrol.h"

#include "commonlib/commonlib.h"

#include <kclass/kstreams.h>

#include "../../../kernelmode/source/undoabledisk/authenticationinfo.h"
#include "../../../kernelmode/source/undoabledisk/controlparameters.h"
#include "../../../kernelmode/source/undoabledisk/volumepair.h"
#include "../../../kernelmode/source/undoabledisk/guardpair.h"
#include "../../../kernelmode/source/undoabledisk/journalinfo.h"

#include <kclass/kioctluserdata.h>

using namespace kclass;
using namespace kstream;
using namespace std;

UDiskControl::UDiskControl ()
 : CNtDriverControl ()
{

} // UDiskControl

UDiskControl::~UDiskControl ()
{
  
} // ~UDiskControl

bool UDiskControl::getVersion (DWORD& rdwVersion)
{
  unsigned char buf [2*sizeof (DWORD)];
  KIOCtlUserData data (NULL, 0, buf, sizeof (buf), IOCTL_GET_VERSION);
  
  bool bRes = sendCommand (data);
  if (true == bRes)
    rdwVersion = data.getObjectInputStream ().readULong ();

  return bRes;
} // getVersion

DWORD UDiskControl::getVersion ()
{
  DWORD dwVersion = -1;
  getVersion (dwVersion);
  return dwVersion;
} // getVersion

bool UDiskControl::getCurrentMode (ctrl_params_t::Mode::mode_t& rMode, const string& safe_volume_link)
{
  unsigned char buf [2*sizeof (DWORD)];
  KIOCtlUserData data (buf, sizeof (buf), IOCTL_GET_CURRENT_MODE);
  
  //if (0 < safe_volume_link.size ())
    writeString (data.getObjectOutputStream (), safe_volume_link);
  
  bool bRes = sendCommand (data);
  if (true == bRes)
    rMode = static_cast <ctrl_params_t::Mode::mode_t> (data.getObjectInputStream ().readInt ());

  return bRes;
} // getCurrentMode

ctrl_params_t::Mode::mode_t UDiskControl::getCurrentMode (const string& safe_volume_link)
{
  ctrl_params_t::Mode::mode_t mode = static_cast <ctrl_params_t::Mode::mode_t> (-1);
  getCurrentMode (mode, safe_volume_link);
  return mode;
} // getCurrentMode

bool UDiskControl::getMode (ctrl_params_t::Mode::mode_t& rMode, const string& safe_volume_link)
{
  unsigned char buf [2*sizeof (DWORD)];
  KIOCtlUserData data (buf, sizeof (buf), IOCTL_GET_MODE);
  
  //if (0 < safe_volume_link.size ())
    writeString (data.getObjectOutputStream (), safe_volume_link);
    
  bool bRes = sendCommand (data);
  if (true == bRes)
    rMode = static_cast <ctrl_params_t::Mode::mode_t> (data.getObjectInputStream ().readInt ());

  return bRes;
} // getMode

ctrl_params_t::Mode::mode_t UDiskControl::getMode (const string& safe_volume_link)
{
  ctrl_params_t::Mode::mode_t mode = static_cast <ctrl_params_t::Mode::mode_t> (-1);
  getMode (mode, safe_volume_link);
  return mode;
} // getMode

bool UDiskControl::getStartAction (ctrl_params_t::Action::action_t& rAction, const string& safe_volume_link)
{
  unsigned char buf [2*sizeof (DWORD)];
  KIOCtlUserData data (buf, sizeof (buf), IOCTL_GET_START_ACTION);
  
  //if (0 < safe_volume_link.size ())
    writeString (data.getObjectOutputStream (), safe_volume_link);
    
  bool bRes = sendCommand (data);
  if (true == bRes)
    rAction = static_cast <ctrl_params_t::Action::action_t> (data.getObjectInputStream ().readInt ());

  return bRes;
} // getStartAction

ctrl_params_t::Action::action_t UDiskControl::getStartAction (const string& safe_volume_link)
{
  ctrl_params_t::Action::action_t action = static_cast <ctrl_params_t::Action::action_t> (-1);
  getStartAction (action, safe_volume_link);
  return action;
} // getStartAction

bool UDiskControl::getPassiveCounter (unsigned long& rCounter, const string& safe_volume_link)
{
  unsigned char buf [2*sizeof (unsigned long)];
  KIOCtlUserData data (buf, sizeof (buf), IOCTL_GET_PASSIVE_COUNTER);
  
  //if (0 < safe_volume_link.size ())
    writeString (data.getObjectOutputStream (), safe_volume_link);
    
  bool bRes = sendCommand (data);
  if (true == bRes)
    rCounter = data.getObjectInputStream ().readULong ();

  return bRes;
} // getPassiveCounter

unsigned long UDiskControl::getPassiveCounter (const string& safe_volume_link)
{
  unsigned long counter = -1;
  getPassiveCounter (counter, safe_volume_link);
  return counter;
} // getPassiveCounter

bool UDiskControl::getSizeAdminArea (unsigned long& rSize, const string& safe_volume_link)
{
  unsigned char buf [2*sizeof (unsigned long)];
  KIOCtlUserData data (buf, sizeof (buf), IOCTL_GET_SIZE_OF_ADMIN_AREA);
  
  //if (0 < safe_volume_link.size ())
    writeString (data.getObjectOutputStream (), safe_volume_link);
    
  bool bRes = sendCommand (data);
  if (true == bRes)
    rSize = data.getObjectInputStream ().readULong ();

  return bRes;
} // getSizeAdminArea

unsigned long UDiskControl::getSizeAdminArea (const string& safe_volume_link)
{
  unsigned long size = -1;
  getSizeAdminArea (size, safe_volume_link);
  return size;
} // getSizeAdminArea

bool UDiskControl::getVolumeInfo (volume_pair_t& volumeInfo, const string& safe_volume_link)
{
  unsigned char buf [1024];
  KIOCtlUserData data (buf, sizeof (buf), IOCTL_GET_VOLUME_INFO);
  
  //VolumePair _vi;
  //volumeInfo = _vi;
  
  //if (0 < safe_volume_link.size ())
    writeString (data.getObjectOutputStream (), safe_volume_link);
  
  bool bRes = sendCommand (data);
  if (true == bRes)
  {
    VolumePair vi (volumeInfo);
    bRes = data.getObjectInputStream ().readObject (vi);
    if (true == bRes)
        volumeInfo = vi;
  }
    
  return bRes;  
} // getVolumeInfo

bool UDiskControl::getGuardInfo (guard_pair_t& guardInfo, const string& safe_volume_link)
{
  unsigned char buf [1024];
  KIOCtlUserData data (buf, sizeof (buf), IOCTL_GET_GUARD_INFO);
  
  //GuardPair _gi;
  //guardInfo = _gi;

  //if (0 < safe_volume_link.size ())
    writeString (data.getObjectOutputStream (), safe_volume_link);
  
  bool bRes = sendCommand (data);
  if (true == bRes)
  {
    GuardPair gi (guardInfo);
    bRes = data.getObjectInputStream ().readObject (gi);
    if (true == bRes)
        guardInfo = gi;
  }  
    
  return bRes;  
} // getGuardInfo

bool UDiskControl::getJournalInfo (journal_info_t& journalInfo, const string& safe_volume_link)
{
  unsigned char buf [1024];
  KIOCtlUserData data (buf, sizeof (buf), IOCTL_GET_JOURNAL_INFO);
  
  //JournalInfo _ji;
  //journalInfo = _ji; 
  
  //if (0 < safe_volume_link.size ())
    writeString (data.getObjectOutputStream (), safe_volume_link);
  
  bool bRes = sendCommand (data);
  if (true == bRes)
  {
    JournalInfo ji (journalInfo);
    bRes = data.getObjectInputStream ().readObject (ji);
    if (true == bRes)
        journalInfo = ji; 
  }  
    
  return bRes;  
} // getJournalInfo

bool UDiskControl::getTrialCounter (unsigned long& trial_counter, const string& safe_volume_link)
{
  unsigned char buf [2*sizeof (unsigned long)];
  KIOCtlUserData data (buf, sizeof (buf), IOCTL_GET_TRIAL_COUNTER);
  
  //if (0 < safe_volume_link.size ())
    writeString (data.getObjectOutputStream (), safe_volume_link);
  
  bool bRes = sendCommand (data);
  if (true == bRes)
    trial_counter = data.getObjectInputStream ().readULong ();

  return bRes;
} // getTrialCounter

unsigned long UDiskControl::getTrialCounter (const string& safe_volume_link)
{
  unsigned long trial_counter = -1;
  getTrialCounter (trial_counter, safe_volume_link);
  return trial_counter;
} // getTrialCounter

bool UDiskControl::isLicenseValid (bool& is_license_valid, const string& safe_volume_link)
{
  unsigned char buf [2*sizeof (bool)];
  KIOCtlUserData data (buf, sizeof (buf), IOCTL_IS_LICENSE_VALID);
  
  //if (0 < safe_volume_link.size ())
    writeString (data.getObjectOutputStream (), safe_volume_link);
  
  bool bRes = sendCommand (data);
  if (true == bRes)
    is_license_valid = data.getObjectInputStream ().readBool ();

  return bRes;
} // isLicenseValid

bool UDiskControl::isLicenseValid (const string& safe_volume_link)
{
  bool is_license_valid = false;
  isLicenseValid (is_license_valid, safe_volume_link);
  return is_license_valid;
} // isLicenseValid

bool UDiskControl::getCtrlParams (ctrl_params_t& params, const string& safe_volume_link)
{
    unsigned char buf [1024];
    KIOCtlUserData data (buf, sizeof (buf), IOCTL_GET_CTRL_PARAMS);
    
    //if (0 < safe_volume_link.size ())
        writeString (data.getObjectOutputStream (), safe_volume_link);
      
    bool bRes = sendCommand (data);
debug_string((L"\nUDiskControl::getCtrlParams(): send_command_res = %u", bRes));    
    if (true == bRes)
    {
        ControlParameters cp;
//        __asm { int 3h }
        bRes = data.getObjectInputStream ().readObject (cp);
debug_string((L"\nUDiskControl::getCtrlParams(): res = %u, state = %d, state_err = %d", bRes, cp.m_state, cp.m_state_error));
        if (true == bRes)
            params = cp; 
    }  
    
    return bRes;  
} // getCtrlParams

bool UDiskControl::setMode (ctrl_params_t::Mode::mode_t mode, const string& safe_volume_link)
{
  KIOCtlUserData data (NULL, 0, IOCTL_SET_MODE);
  
  //if (0 < safe_volume_link.size ())
    writeString (data.getObjectOutputStream (), safe_volume_link);
        
  bool bRes = data.getObjectOutputStream ().writeInt (mode);
  if (true == bRes)
    bRes = sendCommand (data);

  return bRes;
} // setMode

bool UDiskControl::setStartAction (ctrl_params_t::Action::action_t action, const string& safe_volume_link)
{
  KIOCtlUserData data (NULL, 0, IOCTL_SET_START_ACTION);
  
  //if (0 < safe_volume_link.size ())
    writeString (data.getObjectOutputStream (), safe_volume_link);
    
  bool bRes = data.getObjectOutputStream ().writeInt (action);
  if (true == bRes)
    bRes = sendCommand (data);

  return bRes;
} // setStartAction

bool UDiskControl::setPassiveCounter (unsigned long counter, const string& safe_volume_link)
{
  KIOCtlUserData data (NULL, 0, IOCTL_SET_PASSIVE_COUNTER);
  
  //if (0 < safe_volume_link.size ())
    writeString (data.getObjectOutputStream (), safe_volume_link);
  
  bool bRes = data.getObjectOutputStream ().writeULong (counter);
  if (true == bRes)
    bRes = sendCommand (data);

  return bRes;
} // setPassiveCounter

bool UDiskControl::setSizeAdminArea (unsigned long size, const string& safe_volume_link)
{
  KIOCtlUserData data (NULL, 0, IOCTL_SET_SIZE_OF_ADMIN_AREA);
  
  //if (0 < safe_volume_link.size ())
    writeString (data.getObjectOutputStream (), safe_volume_link);
  
  bool bRes = data.getObjectOutputStream ().writeULong (size);
  if (true == bRes)
    bRes = sendCommand (data);

  return bRes;
} // setSizeAdminArea

unsigned long UDiskControl::readAdminArea (void* readData, unsigned long size, const string& safe_volume_link)
{
  KIOCtlUserData data (readData, size, IOCTL_READ_ADMIN_AREA);
  
  //if (0 < safe_volume_link.size ())
    writeString (data.getObjectOutputStream (), safe_volume_link);
  
  if (true == sendCommand (data))
    return data.getResultInfo ();
    
  return 0;  
} // readAdminArea

unsigned long UDiskControl::writeAdminArea (void* writeData, unsigned long size, const string& safe_volume_link)
{
  KIOCtlUserData data (NULL, 0, IOCTL_WRITE_ADMIN_AREA);
  
  //if (0 < safe_volume_link.size ())
    writeString (data.getObjectOutputStream (), safe_volume_link);
  
  data.getObjectOutputStream ().write (reinterpret_cast <KIOCtlUserData::ByteOutputStream::ArrayType> (writeData), static_cast <int> (size));
    
  if (true == sendCommand (data))
    return data.getResultInfo ();
    
  return 0;  
} // writeAdminArea

bool UDiskControl::setAuthenticationInfo (const auth_info_t& info)
{
  //bool                              result = false;
  //MemoryOutputStream<unsigned char> mem_out;
  //ObjectOutputStream                obj_out (mem_out);
  //
  //if (true == obj_out.writeObject (AuthenticationInfo (info)))
  //{
  //  unsigned char* buffer = new unsigned char [obj_out.size ()];
  //  if (NULL != buffer)
  //  {
  //    obj_out.toArray (buffer, obj_out.size ());
  //    
  //    KIOCtlUserData data (buffer, obj_out.size (), NULL, 0, IOCTL_SET_AUTHENTICATION_INFO);
  //    result = sendCommand (data);
  //    
  //    delete[] buffer;
  //  }
  //}

  //return result;
    bool result = false;
    KIOCtlUserData data (NULL, 0, IOCTL_SET_AUTHENTICATION_INFO);
    
    if (true == data.getObjectOutputStream ().writeObject (AuthenticationInfo (info))) 
        result = sendCommand (data); 
        
    return result;  
} // setAuthenticationInfo

bool UDiskControl::changePassword (const string& password, const string& safe_volume_link)
{
    KIOCtlUserData data (NULL, 0, IOCTL_CHANGE_PASSWORD);
    
    //if (0 < safe_volume_link.size ())
        writeString (data.getObjectOutputStream (), safe_volume_link);
        
    writeString (data.getObjectOutputStream (), password);
    return sendCommand (data);
} // setPassiveCounter

bool UDiskControl::onlineCommit (const string& safe_volume_link)
{
    KIOCtlUserData data (NULL, 0, IOCTL_ONLINE_COMMIT);
    
    //if (0 < safe_volume_link.size ())
        writeString (data.getObjectOutputStream (), safe_volume_link);
  
    return sendCommand (data);
} // onlineCommit

bool UDiskControl::getCommitStatus (online_commit::state_t& state, const string& safe_volume_link)
{
    unsigned char buf [2*sizeof (online_commit::state_t)];
    KIOCtlUserData data (buf, sizeof (buf), IOCTL_GET_COMMIT_STATUS);
  
    //if (0 < safe_volume_link.size ())
        writeString (data.getObjectOutputStream (), safe_volume_link);
        
    bool bRes = sendCommand (data);
    if (true == bRes)
        state = static_cast<online_commit::state_t> (data.getObjectInputStream ().readInt ());

    return bRes;
} // getCommitStatus

bool UDiskControl::waitCommitFinished (online_commit::state_t& state, const string& safe_volume_link)
{
    unsigned char buf [2*sizeof (online_commit::state_t)];
    KIOCtlUserData data (buf, sizeof (buf), IOCTL_WAIT_COMMIT_FINISHED);
  
    //if (0 < safe_volume_link.size ())
        writeString (data.getObjectOutputStream (), safe_volume_link);
        
    bool bRes = sendCommand (data);
    if (true == bRes)
        state = static_cast<online_commit::state_t> (data.getObjectInputStream ().readInt ());

    return bRes;
} // waitCommitFinished

bool UDiskControl::getSafeVolumeNames (list_of_strings& volume_names)
{
    unsigned char buf [2*sizeof (unsigned int)];
    KIOCtlUserData data1 (buf, sizeof (unsigned int), IOCTL_GET_SAFE_VOLUMES);
    
    if (true == sendCommand (data1))
    {
        unsigned int required_size = data1.getObjectInputStream ().readUInt ();
//debug_string ((L"\nUDiskControl::getSafeVolumeNames (): required_size = %u", required_size));
        
        commonlib::ptr_to_byte_array buffer (new unsigned char [required_size]);
        if (NULL == buffer.get ())
            return false;

//debug_string ((L"\nUDiskControl::getSafeVolumeNames (): [1], %08x", buffer.get ()));

        KIOCtlUserData data2 (buffer.get (), required_size, IOCTL_GET_SAFE_VOLUMES);
//debug_string ((L"\nUDiskControl::getSafeVolumeNames (): [2]"));
        if (false == sendCommand (data2))
        {
//debug_string ((L"\nUDiskControl::getSafeVolumeNames (): [2.1]"));
            return false;
        }    

//debug_string ((L"\nUDiskControl::getSafeVolumeNames (): [3]"));
            
        size_t count = data2.getObjectInputStream ().readUInt ();
        for (size_t i = 0; i < count; ++i)
        {
            string safe_volume;
            readString (data2.getObjectInputStream (), safe_volume);
            
            volume_names.push_back (safe_volume);
        }
        
        return true;
    }
    
    return false;
} // getSafeVolumeNames

size_t UDiskControl::getVolumeDeviceNames (volume_device_names_t& device_names)
{
    size_t          initial_size = device_names.size ();

    unsigned char   buf [2*sizeof (unsigned int)];
    KIOCtlUserData  data1 (buf, sizeof (unsigned int), IOCTL_GET_VOLUME_DEVICE_NAMES);
    
    if (true == sendCommand (data1))
    {
        unsigned int required_size = data1.getObjectInputStream ().readUInt ();
debug_string ((L"\nUDiskControl::getVolumeDeviceNames (): required_size = %u", required_size));
        
        commonlib::ptr_to_byte_array buffer (new unsigned char [required_size]);
        if (NULL == buffer.get ())
            return 0;

debug_string ((L"\nUDiskControl::getVolumeDeviceNames (): [1], %x", buffer.get ()));

        KIOCtlUserData data2 (buffer.get (), required_size, IOCTL_GET_VOLUME_DEVICE_NAMES);
debug_string ((L"\nUDiskControl::getVolumeDeviceNames (): [2]"));
        if (false == sendCommand (data2))
        {
debug_string ((L"\nUDiskControl::getVolumeDeviceNames (): [2.1]"));
            return 0;
        }    

debug_string ((L"\nUDiskControl::getVolumeDeviceNames (): [3]"));
            
        size_t count = data2.getObjectInputStream ().readUInt ();
        for (size_t i = 0; i < count; ++i)
        {
            wstring first;
            wstring second;

            readString (data2.getObjectInputStream (), first);
            readString (data2.getObjectInputStream (), second);
            
            string first_a;
            string second_a;
            device_names [commonlib::wstring2string (first_a, first)] = commonlib::wstring2string (second_a, second);
        }
        
        return device_names.size () - initial_size;
    }
    
    return 0;
} // getVolumeDeviceNames

unsigned long UDiskControl::getDiskId (unsigned char* disk_id_array, unsigned long disk_id_length, const string& safe_volume_link)
{
  KIOCtlUserData data (disk_id_array, disk_id_length, IOCTL_GET_USER_ID);
  
  //if (0 < safe_volume_link.size ())
    writeString (data.getObjectOutputStream (), safe_volume_link);
  
  sendCommand (data);
  return data.getResultInfo ();
} // getDiskId

bool UDiskControl::sendCommand (KIOCtlData& data)
{
//debug_string ((L"\nUDiskControl::sendCommand (): [1]"));
    KIOCtlUserData& user_data = static_cast <KIOCtlUserData&> (data);
    
    CNtDriverControl::USER_COMMAND UserCommand;

    UserCommand.m_dwCommand       = user_data.getIOControlCode ();
    UserCommand.m_pInBuffer       = user_data.getInputBuffer ();
    UserCommand.m_dwInBufferSize  = static_cast <DWORD> (user_data.getInputBufferLength ());
    UserCommand.m_pOutBuffer      = user_data.getOutputBuffer ();
    UserCommand.m_dwOutBufferSize = static_cast <DWORD> (user_data.getOutputBufferLength ());

//debug_string ((L"\nUDiskControl::sendCommand (): [2]"));
    bool result = SendCommand (&UserCommand);
//debug_string ((L"\nUDiskControl::sendCommand (): [3]"));    
    
    //if (true == result)
        user_data.setResultInfo (UserCommand.m_dwBytesReturned);
    
//commonlib::_debug_string (L"\nUDiskControl::sendCommand (): last error = %u, result info = %u (%u)", ::GetLastError (), user_data.getResultInfo (), UserCommand.m_dwBytesReturned);
        
    return result;  
} // sendCommand



