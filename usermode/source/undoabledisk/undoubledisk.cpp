//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     undoubledisk.cpp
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

// undoubledisk.cpp : Defines the entry point for the console application.
//

#include <windows.h>
#include <conio.h>
#include <stdio.h>

#include <string>

#include "udiskcontrol.h"
#include "udisk_support.h"
#include "../../../kernelmode/source/undoabledisk/ctrlparamsupport.h"
#include "../../../kernelmode/source/undoabledisk/journalinfo.h"

#include "addfilter.h"

#include "commonlib/commonlib.h"
#include "file_space/file_space_support.h"

//#include "../../../kernelmode/source/kclass/peheader.h"

using namespace std;

using commonlib::sguard::scope_guard;
using commonlib::sguard::make_guard;


void ShowHelp ();
void ShowState (UDiskControl& diskCtl, const string& safe_volume);
void SetMode (UDiskControl& diskCtl, ctrl_params_t::Mode::mode_t mode, const string& safe_volume);
void SetAction (UDiskControl& diskCtl, ctrl_params_t::Action::action_t action, const string& safe_volume);
void SetCounter (UDiskControl& diskCtl, unsigned long counter, const string& safe_volume);
void SetSize (UDiskControl& diskCtl, unsigned long size, const string& safe_volume);
void ReadAdminArea (UDiskControl& diskCtl, const string& safe_volume);
void WriteAdminArea (UDiskControl& diskCtl, char* writeData, const string& safe_volume);
void SetPassword (UDiskControl& diskCtl, char* password, const string& safe_volume);
void ChangePassword (UDiskControl& diskCtl, char* password, const string& safe_volume);
void PrintDiskId (char* disk_name);
void OnlineCommit (UDiskControl& diskCtl, const string& safe_volume);
void GetCommitStatus (UDiskControl& diskCtl, const string& safe_volume);
void WaitCommitFinished (UDiskControl& diskCtl, const string& safe_volume);
void PrintSafeVolumeNames (UDiskControl& diskCtl);
void show_journal_file_clusters (const string& journal_file);

bool isDeviceOpened = false;

//PIMAGE_RESOURCE_DATA_ENTRY scan_resource_directory (DWORD* ids, PIMAGE_RESOURCE_DIRECTORY resource_dir, void* resource_dir_base, DWORD resource_type, int level);
//PIMAGE_RESOURCE_DATA_ENTRY scan_resource_entry (DWORD* ids, PIMAGE_RESOURCE_DIRECTORY_ENTRY resource_dir_entry, void* resource_base, int level);
//
//void* get_section_ptr (void* module_base, int directory_index)
//{
//    void*                    result_section_ptr = NULL;
//    
//    PIMAGE_DOS_HEADER        dos_header = (PIMAGE_DOS_HEADER) module_base;
//    PIMAGE_NT_HEADERS32      nt_header  = 0;
//    PIMAGE_DATA_DIRECTORY    data_dir   = 0;
//    
//    if (dos_header->e_magic != IMAGE_DOS_SIGNATURE)
//        return result_section_ptr;
//    
//    nt_header = (PIMAGE_NT_HEADERS32)(((char *) dos_header) + dos_header->e_lfanew);
//    if (nt_header->Signature != IMAGE_NT_SIGNATURE)
//        return result_section_ptr;
//    
//    data_dir           = &nt_header->OptionalHeader.DataDirectory[directory_index];
//    
//    if (0 != data_dir->VirtualAddress && 0 != data_dir->Size)
//        result_section_ptr = data_dir->VirtualAddress + (unsigned char*) module_base;
//            
//    return result_section_ptr;
//} // get_section_ptr
//
//PIMAGE_RESOURCE_DATA_ENTRY find_resource (DWORD res_type, DWORD res_id, void* module_base)
//{
//    PIMAGE_RESOURCE_DIRECTORY resource_dir = (PIMAGE_RESOURCE_DIRECTORY) get_section_ptr (module_base, IMAGE_DIRECTORY_ENTRY_RESOURCE);
//    
//    if (NULL == resource_dir)
//        return NULL;
//        
//    PIMAGE_RESOURCE_DIRECTORY_ENTRY resource_dir_entry  = (PIMAGE_RESOURCE_DIRECTORY_ENTRY) (resource_dir + 1);
//    PIMAGE_RESOURCE_DATA_ENTRY      resource_data_entry = NULL;
//    DWORD                           ids [3]             = { 0, res_type, res_id };
//    int                             level               = 0;
//    
//    resource_data_entry = scan_resource_directory (ids, resource_dir, resource_dir, 0, level);
//    
//    return resource_data_entry;
//} // find_resource
//
//PIMAGE_RESOURCE_DATA_ENTRY scan_resource_directory (DWORD* ids, PIMAGE_RESOURCE_DIRECTORY resource_dir, void* resource_dir_base, DWORD resource_type, int level)
//{
//    if (2 < level || ids [level] != resource_type)
//        return NULL;
//    
//    PIMAGE_RESOURCE_DIRECTORY_ENTRY resource_dir_entry  = (PIMAGE_RESOURCE_DIRECTORY_ENTRY) (resource_dir + 1);
//    PIMAGE_RESOURCE_DATA_ENTRY      resource_data_entry = NULL;
//    
//    for (UINT i=0; i < resource_dir->NumberOfNamedEntries && NULL == resource_data_entry; ++i, ++resource_dir_entry)
//    {
//        resource_data_entry = scan_resource_entry (ids, resource_dir_entry, resource_dir_base, level);
//    }    
//    
//    if (NULL != resource_data_entry)
//        return resource_data_entry;
//
//    for (UINT i=0; i < resource_dir->NumberOfIdEntries && NULL == resource_data_entry; ++i, ++resource_dir_entry)
//    {
//        resource_data_entry = scan_resource_entry (ids, resource_dir_entry, resource_dir_base, level);
//    }    
//    
//    return resource_data_entry;
//} // scan_resource_directory
//
//
//PIMAGE_RESOURCE_DATA_ENTRY scan_resource_entry (DWORD* ids, PIMAGE_RESOURCE_DIRECTORY_ENTRY resource_dir_entry, void* resource_base, int level)
//{
//    if (resource_dir_entry->OffsetToData & IMAGE_RESOURCE_DATA_IS_DIRECTORY)
//    {
//        return scan_resource_directory (
//            ids,
//            (PIMAGE_RESOURCE_DIRECTORY) ((resource_dir_entry->OffsetToData & 0x7FFFFFFF) + (unsigned char*) resource_base),
//            resource_base, 
//            resource_dir_entry->Name,
//            ++level
//        );
//    }
//        
//    return (PIMAGE_RESOURCE_DATA_ENTRY) ((unsigned char*) resource_base + resource_dir_entry->OffsetToData);
//} // scan_resource_entry

int main (int nCountArg, char *lpszArg[], char *lpszEnv[])
{
  //unsigned __int64 last_write_time = 0x01234567801234567;
  //char buf_ [256];
  //
  //int res_ = sprintf (buf_, "%s-{%016I64x}", "test", last_write_time);

  printf("\nUndoabledisk v1.04 - control utility for Undoabledisk\n");
  printf("Copyright (C) 2004-2009 QuickTerm West GmbH\n");
  
  //PIMAGE_RESOURCE_DIRECTORY resources = (PIMAGE_RESOURCE_DIRECTORY) get_section_ptr (::GetModuleHandle (NULL), IMAGE_DIRECTORY_ENTRY_RESOURCE);
  ////PIMAGE_RESOURCE_DIRECTORY resources1 = (PIMAGE_RESOURCE_DIRECTORY)  GetSectionPtr(".rsrc", ::GetModuleHandle (NULL));
  //
  //unsigned char* module_base = (unsigned char*) ::GetModuleHandle (NULL);
  //PIMAGE_RESOURCE_DATA_ENTRY resource_data_entry = find_resource (301, 101, module_base);
  //
  //void* data = resource_data_entry->OffsetToData + module_base;
  //
  ////PIMAGE_RESOURCE_DIRECTORY_ENTRY resource_dir_entry = (PIMAGE_RESOURCE_DIRECTORY_ENTRY) (resources + 1);
  ////PIMAGE_RESOURCE_DIRECTORY_ENTRY resource_dir_entry1 = (PIMAGE_RESOURCE_DIRECTORY_ENTRY) (resources1 + 1);
  //
  ////for (i=0; i < resources->NumberOfIdEntries; ++i, ++resource_dir_entry)
  ////      DumpResourceEntry(resDirEntry, resourceBase, level+1);
  
  UDiskControl diskCtl;
  
  diskCtl.Open ();
  
  if (false == (isDeviceOpened = diskCtl.OpenDevice (SYS_NAME_ASCII)))
    printf("\nError: driver not loaded or you don`t have necessary right for access to this driver\n");
  
  if (nCountArg <= 1)
  {
    ShowState (diskCtl, "");
    ShowHelp();
    return 0;
  }
  
  ctrl_params_t::Mode::mode_t     mode;
  ctrl_params_t::Action::action_t action;
  unsigned long             counter;
  unsigned long             size;
  char*                     writeData     = NULL;
  char*                     password      = NULL;
  char*                     newPassword   = NULL;
  char*                     safeVolume    = NULL;
  char*                     journalVolume = NULL;
  char*                     infFilePath   = NULL;
  char*                     safeDisk      = NULL;
  char*                     journalDisk   = NULL;
  char*                     journalType   = NULL;
  char*                     journalSize   = NULL;
  char*                     journalFile   = NULL;
  char*                     license       = NULL;
  char*                     diskName      = NULL;
  char*                     config_name   = NULL;
  
  bool doState               = false;
  bool doMode                = false;
  bool doAction              = false;
  bool doCounter             = false;
  bool doSize                = false;
  bool doRead                = false;
  bool doWrite               = false;
  bool doPassword            = false;
  bool doChangePassword      = false;
  bool doDevList             = false;
  bool doInstall             = false;
  bool doSimpleInstall       = false;
  bool doTestRead            = false;
  bool doSetLicense          = false;
  bool doGetDiskId           = false;
  bool doOnlineCommit        = false;
  bool doGetCommitStatus     = false;
  bool doWaitCommitFinished  = false;
  bool doAddSafeVolume       = false;
  bool doSafeVolList         = false;
  bool silence               = false;
  bool doShowClusters        = false;
      
  for (int i=1; i<nCountArg; ++i)
  {
    if (!strnicmp(lpszArg[i], "-state", sizeof("-state")-sizeof(char)))
    {
      doState = true;
      continue;
    }  
      
    if (!strnicmp(lpszArg[i], "-mode:", sizeof("-mode:")-sizeof(char)))
    {
      if (strlen(lpszArg[i]) >= sizeof("-mode:"))
      {
        doMode = true;
        mode = static_cast <ctrl_params_t::Mode::mode_t> (atoi (lpszArg[i]+sizeof("-mode:")-sizeof(char)));
      }
      continue;
    } 
    
    if (!strnicmp(lpszArg[i], "-action:", sizeof("-action:")-sizeof(char)))
    {
      if (strlen(lpszArg[i]) >= sizeof("-action:"))
      {
        doAction = true;
        action = static_cast <ctrl_params_t::Action::action_t> (atoi (lpszArg[i]+sizeof("-action:")-sizeof(char)));
      }
      continue;
    } 
    
    if (!strnicmp(lpszArg[i], "-counter:", sizeof("-counter:")-sizeof(char)))
    {
      if (strlen(lpszArg[i]) >= sizeof("-counter:"))
      {
        doCounter = true;
        counter = atol (lpszArg[i]+sizeof("-counter:")-sizeof(char));
      }
      continue;
    } 
    
    if (!strnicmp(lpszArg[i], "-size:", sizeof("-size:")-sizeof(char)))
    {
      if (strlen(lpszArg[i]) >= sizeof("-size:"))
      {
        doSize = true;
        size = atol (lpszArg[i]+sizeof("-size:")-sizeof(char));
      }
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-read", sizeof("-read")-sizeof(char)))
    {
      doRead = true;
      continue;
    }  
      
    if (!strnicmp(lpszArg[i], "-write:", sizeof("-write:")-sizeof(char)))
    {
      if (strlen(lpszArg[i]) >= sizeof("-write:"))
      {
        doWrite = true;
        writeData = (lpszArg[i]+sizeof("-write:")-sizeof(char));
      }
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-password:", sizeof("-password:")-sizeof(char)))
    {
      if (strlen(lpszArg[i]) >= sizeof("-password:"))
      {
        doPassword = true;
        password = (lpszArg[i]+sizeof("-password:")-sizeof(char));
      }
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-new_password:", sizeof("-new_password:")-sizeof(char)))
    {
      if (strlen(lpszArg[i]) >= sizeof("-new_password:"))
      {
        doChangePassword = true;
        newPassword = (lpszArg[i]+sizeof("-new_password:")-sizeof(char));
      }
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-device_list", sizeof("-device_list")-sizeof(char)))
    {
      doDevList = true;
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-disk_id", sizeof("-disk_id")-sizeof(char)))
    {
      doGetDiskId = true;
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-install:", sizeof("-install:")-sizeof(char)))
    {
      if (strlen(lpszArg[i]) >= sizeof("-install:"))
      {
        doInstall   = true;
        infFilePath = (lpszArg[i]+sizeof("-install:")-sizeof(char));
      }
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-simple_install:", sizeof("-simple_install:")-sizeof(char)))
    {
      if (strlen(lpszArg[i]) >= sizeof("-simple_install:"))
      {
        doSimpleInstall   = true;
        infFilePath = (lpszArg[i]+sizeof("-simple_install:")-sizeof(char));
      }
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-test_read", sizeof("-test_read")-sizeof(char)))
    {
      doTestRead   = true;
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-safe_volume:", sizeof("-safe_volume:")-sizeof(char)))
    {
      if (strlen(lpszArg[i]) >= sizeof("-safe_volume:"))
        safeVolume = (lpszArg[i]+sizeof("-safe_volume:")-sizeof(char));
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-journal_volume:", sizeof("-journal_volume:")-sizeof(char)))
    {
      if (strlen(lpszArg[i]) >= sizeof("-journal_volume:"))
        journalVolume = (lpszArg[i]+sizeof("-journal_volume:")-sizeof(char));
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-journal_file:", sizeof("-journal_file:")-sizeof(char)))
    {
      if (strlen(lpszArg[i]) >= sizeof("-journal_file:"))
        journalFile = (lpszArg[i]+sizeof("-journal_file:")-sizeof(char));
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-safe_disk:", sizeof("-safe_disk:")-sizeof(char)))
    {
      if (strlen(lpszArg[i]) >= sizeof("-safe_disk:"))
        safeDisk = (lpszArg[i]+sizeof("-safe_disk:")-sizeof(char));
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-journal_disk:", sizeof("-journal_disk:")-sizeof(char)))
    {
      if (strlen(lpszArg[i]) >= sizeof("-journal_disk:"))
        journalDisk = (lpszArg[i]+sizeof("-journal_disk:")-sizeof(char));
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-journal_type:", sizeof("-journal_type:")-sizeof(char)))
    {
      if (strlen(lpszArg[i]) >= sizeof("-journal_type:"))
        journalType = (lpszArg[i]+sizeof("-journal_type:")-sizeof(char));
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-journal_size:", sizeof("-journal_size:")-sizeof(char)))
    {
      if (strlen(lpszArg[i]) >= sizeof("-journal_size:"))
        journalSize = (lpszArg[i]+sizeof("-journal_size:")-sizeof(char));
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-license:", sizeof("-license:")-sizeof(char)))
    {
      if (strlen(lpszArg[i]) >= sizeof("-license:"))
      {
        doSetLicense = true;
        license = (lpszArg[i]+sizeof("-license:")-sizeof(char));
      }
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-disk_name:", sizeof("-disk_name:")-sizeof(char)))
    {
      if (strlen(lpszArg[i]) >= sizeof("-disk_name:"))
        diskName = (lpszArg[i]+sizeof("-disk_name:")-sizeof(char));
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-silence", sizeof("-silence")-sizeof(char)))
    {
      silence = true;
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-online_commit", sizeof("-online_commit")-sizeof(char)))
    {
      doOnlineCommit = true;
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-commit_status", sizeof("-commit_status")-sizeof(char)))
    {
      doGetCommitStatus = true;
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-wait_commit_finished", sizeof("-wait_commit_finished")-sizeof(char)))
    {
      doWaitCommitFinished = true;
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-add_safe_volume", sizeof("-add_safe_volume")-sizeof(char)))
    {
      if (strlen(lpszArg[i]) >= sizeof("-add_safe_volume:"))
      {
        doAddSafeVolume = true;
        config_name     = (lpszArg[i]+sizeof("-add_safe_volume:")-sizeof(char));
      }
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-safe_volume_list", sizeof("-safe_volume_list")-sizeof(char)))
    {
      doSafeVolList = true;
      continue;
    }
    
    if (!strnicmp(lpszArg[i], "-show_clusters", sizeof("-show_clusters")-sizeof(char)))
    {
      doShowClusters = true;
      continue;
    }
  } // for (...)
  
  if (true == doShowClusters)
    show_journal_file_clusters (string ((NULL == journalFile) ? "" : journalFile));
  
  if (true == doPassword)
    SetPassword (diskCtl, password, (NULL == safeVolume) ? "" : safeVolume);
    
  if (true == doState)
    ShowState (diskCtl, (NULL == safeVolume) ? "" : safeVolume);
   
  if (true == doMode)  
    SetMode (diskCtl, mode, (NULL == safeVolume) ? "" : safeVolume);
    
  if (true == doAction)
    SetAction (diskCtl, action, (NULL == safeVolume) ? "" : safeVolume);
    
  if (true == doCounter)
    SetCounter (diskCtl, counter, (NULL == safeVolume) ? "" : safeVolume);
    
  if (true == doSize)
    SetSize (diskCtl, size, (NULL == safeVolume) ? "" : safeVolume);    
    
  if (true == doRead)
    ReadAdminArea (diskCtl, (NULL == safeVolume) ? "" : safeVolume);      
    
  if (true == doWrite)
    WriteAdminArea (diskCtl, writeData, (NULL == safeVolume) ? "" : safeVolume);
    
  if (true == doChangePassword)
    ChangePassword (diskCtl, newPassword, (NULL == safeVolume) ? "" : safeVolume);  
    
  if (true == doDevList)
    PrintDeviceNames ();
    
  if (true == doGetDiskId)
    PrintDiskId (diskName);
    
  if (true == doOnlineCommit)
    OnlineCommit (diskCtl, (NULL == safeVolume) ? "" : safeVolume);
    
  if (true == doGetCommitStatus)
    GetCommitStatus (diskCtl, (NULL == safeVolume) ? "" : safeVolume);
  
  if (true == doWaitCommitFinished)
    WaitCommitFinished (diskCtl, (NULL == safeVolume) ? "" : safeVolume);
  
  if (true == doSafeVolList)
    PrintSafeVolumeNames (diskCtl);
    
  if (true == doInstall)
  {
    if (NULL != infFilePath)
      InstallFilter (
                     string (infFilePath), 
                     string ((NULL == safeVolume) ? "" : safeVolume), 
                     string ((NULL == journalVolume) ? "" : journalVolume),
                     string ((NULL == safeDisk) ? "" : safeDisk), 
                     string ((NULL == journalDisk) ? "" : journalDisk),
                     string ((NULL == journalType) ? "" : journalType),
                     string ((NULL == journalSize) ? "" : journalSize),
                     string ((NULL == journalFile) ? "" : journalFile),
                     silence,
                     "132"
                    );
    else
      ShowHelp();
  }
  else if (true == doSimpleInstall)
  {
    if (NULL != infFilePath)
      simple_install_filter (
                     string (infFilePath),
                     silence,
                     "132"
                    );
    else
      ShowHelp();
  }
  else if (true == doAddSafeVolume)
  {
    bool add_res = 
            udisk::add_safe_volume (
                (NULL == config_name) ? "" : config_name,           // registry key name
                (NULL == safeVolume)  ? "" : safeVolume,            // safe volume name
                (NULL == journalFile) ? "" : journalFile,           // journal file name
                _atoi64 ((NULL == journalSize) ? "" : journalSize), // journal size into Mega bytes
                true
            );
    if (false == add_res) 
      printf("\nError: add_safe_volume () return false\n");
    else
      printf("\nSuccess: add_safe_volume () return true\n");       
  }
  
  
  if (true == doTestRead)
    test_journal_file_read (safeVolume);
    
  if (true == doSetLicense)  
    udisk::set_license_sign (std::string (license));
    
  return 0;
} // main

void ShowHelp ()
{
  printf(
  "\n\n"
  "Quick help:\n"
  " -state                   - show current state (default)\n"
  " -mode:N                  - set mode (restart OS needed)\n"
  "                            0 - Passive\n"
  "                            1 - Active\n"
  " -action:N                - set start up action\n"
  "                            0 - Continue\n"
  "                            1 - Rollback\n"
  "                            2 - Commit\n"
  "                            3 - PassiveProcessing\n"
  "                            4 - OnceCommit\n"
  "                            5 - OnceContinue\n"
  " -counter:N               - set passive counter\n"
  " -size:N                  - set size of admin area\n"
  " -read                    - read admin area\n"
  " -write:S                 - write admin area\n"
  " -password:S              - set password\n"
  " -new_password:S          - change password\n"
  " -device_list             - print device list\n"
  " -install:S               - install filter\n"
  "                            S - path to inf file\n"
  "                            this key required also sets keys -safe & -journal\n"
  " -simple_install:S        - install filter without setup safe volume\n"
  "                            S - path to inf file\n"
  " -safe_volume:S           - safe volume name\n"
  " -journal_volume:S        - journal volume name\n"
  " -journal_file:S          - journal file name (optionally for Limited_v2)\n"
  " -safe_disk:S             - safe disk name\n"
  " -journal_disk:S          - journal disk name\n"
  " -journal_type:N          - journal type\n"
  "                            1 - Mirror (deprecated)\n"
  "                            2 - Limited (deprecated)\n"
  "                            3 - Mirror_v1\n"
  "                            4 - Limited_v1\n"
  "                            5 - Limited_v2\n"
  " -journal_size:N          - journal size into MBytes \n"
  "                            (for journal_type = Limited)\n"
  " -disk_id                 - disk id (name of disk set in -disk_name:S )\n"
  " -disk_name:S             - disk name (\\device\\harddisk0\\partition0)\n"
  " -silence                 - do not question \"press any key\" at the install\n"
  " -online_commit           - start on-line commit and switch to passive mode\n"
  " -commit_status           - get status of on-line commit\n"
  " -wait_commit_finished    - wait on-line commit finished\n"
  " -add_safe_volume:S       - add new safe volume\n"
  "                            S - config name\n"
  " -safe_volume_list        - show safe volume list\n"
        );
} // ShowHelp

void ShowState (UDiskControl& diskCtl, const string& safe_volume)
{
  if (true == isDeviceOpened)
  {
    ctrl_params_t::Mode::mode_t     m0 = diskCtl.getCurrentMode (safe_volume);
    ctrl_params_t::Mode::mode_t     m  = diskCtl.getMode (safe_volume);
    ctrl_params_t::Action::action_t a  = diskCtl.getStartAction (safe_volume);
    
    volume_pair_t volumeInfo;
    diskCtl.getVolumeInfo (volumeInfo, safe_volume);
    
    journal_info_t journalInfo;
    diskCtl.getJournalInfo (journalInfo, safe_volume);
    
    ctrl_params_t params (-1);
    diskCtl.getCtrlParams (params, safe_volume);
    
    printf ("\nDriver version - %08x", diskCtl.getVersion ());
    printf ("\n license valid  - %s", (true == diskCtl.isLicenseValid (safe_volume)) ? "ok" : "trial");
    printf ("\n trialCounter   - %u", diskCtl.getTrialCounter (safe_volume));
    printf ("\n state          - %d (%d)", params.m_state, params.m_state_error);
    printf ("\n safeVolume     - %s", volumeInfo.m_safeVolume.m_name.c_str ());
    printf ("\n journalVolume  - %s", volumeInfo.m_journalVolume.m_name.c_str ());
    printf ("\n current mode   - %s", CtrlParamSupport::decodeMode (m0));
    printf ("\n mode           - %s", CtrlParamSupport::decodeMode (m));
    printf ("\n startAction    - %s", CtrlParamSupport::decodeAction (a));
    printf ("\n passiveCounter - %u", diskCtl.getPassiveCounter (safe_volume));
    printf ("\n sizeAdminArea  - %u", diskCtl.getSizeAdminArea (safe_volume));
    printf ("\n Journal information:");
    printf ("\n  type        - %s", JournalInfo::decodeType (journalInfo.m_type));
    printf ("\n  system size - %I64d bytes", journalInfo.m_systemSize);
    printf ("\n  size        - %I64d bytes", journalInfo.m_size);
    printf ("\n  free size   - %I64d bytes", journalInfo.m_freeSize);
    
  }
} // ShowState

void SetMode (UDiskControl& diskCtl, ctrl_params_t::Mode::mode_t mode, const string& safe_volume)
{
  if (true == isDeviceOpened)
  {
    if (false == diskCtl.setMode (mode, safe_volume))
      printf("\nError: setMode (%s) return false\n", CtrlParamSupport::decodeMode (mode));
    else
      printf("\nSuccess: setMode (%s) return true\n", CtrlParamSupport::decodeMode (mode));    
  }
} // SetMode

void SetAction (UDiskControl& diskCtl, ctrl_params_t::Action::action_t action, const string& safe_volume)
{
  if (true == isDeviceOpened)
  {
    if (false == diskCtl.setStartAction (action, safe_volume))
      printf("\nError: setStartAction (%s) return false\n", CtrlParamSupport::decodeAction (action));
    else
      printf("\nSuccess: setStartAction (%s) return true\n", CtrlParamSupport::decodeAction (action));  
  }
} // SetAction

void SetCounter (UDiskControl& diskCtl, unsigned long counter, const string& safe_volume)
{
  if (true == isDeviceOpened)
  {
    if (false == diskCtl.setPassiveCounter (counter, safe_volume))
      printf("\nError: setPassiveCounter (%u) return false\n", counter);
    else
      printf("\nSuccess: setPassiveCounter (%u) return true\n", counter);    
  }
} // SetCounter

void SetSize (UDiskControl& diskCtl, unsigned long size, const string& safe_volume)
{
  if (true == isDeviceOpened)
  {
    if (false == diskCtl.setSizeAdminArea (size, safe_volume))
      printf("\nError: setSizeAdminArea (%u) return false\n", size);
    else
      printf("\nSuccess: setSizeAdminArea (%u) return true\n", size);      
  }
} // SetSize

void ReadAdminArea (UDiskControl& diskCtl, const string& safe_volume)
{
  if (true == isDeviceOpened)
  {
    char          data [16384];
    unsigned long size = 0;
    
    if (0 == (size = diskCtl.readAdminArea (data, diskCtl.getSizeAdminArea (), safe_volume)))
    {
      printf("\nError: readAdminArea () return 0\n");
    }  
    else
    {
      data [size] = 0;
      printf("\nSuccess: readAdminArea () return %u, %s\n", size, data);
    }  
  }
} // ReadAdminArea

void WriteAdminArea (UDiskControl& diskCtl, char* writeData, const string& safe_volume)
{
  if (true == isDeviceOpened)
  {
    unsigned long size = static_cast <unsigned long> (strlen (writeData)) + sizeof (char);
    printf("\nInfor: writeAdminArea (%s) size = %u\n", writeData, size);
    if (0 == (size = diskCtl.writeAdminArea (writeData, size, safe_volume)))
    {
      printf("\nError: writeAdminArea (%s) return 0\n", writeData);
    }  
    else
    {
      printf("\nSuccess: writeAdminArea (%s) return %u\n", writeData, size);
    }  
  }
} // WriteAdminArea

void SetPassword (UDiskControl& diskCtl, char* password, const string& safe_volume)
{
  if (true == isDeviceOpened)
  {
    auth_info_t info;
    
    info.m_password = string (password);
    
    unsigned long size = static_cast <unsigned long> (strlen (password)) + sizeof (char);
    printf("\nInfo: SetPassword (%s) size = %u\n", password, size);
    if (false == diskCtl.setAuthenticationInfo (info))
    {
      printf("\nError: SetPassword (%s) return false\n", password);
    }  
    else
    {
      printf("\nSuccess: SetPassword (%s) return true\n", password);
    }  
  }
} // SetPassword

void ChangePassword (UDiskControl& diskCtl, char* password, const string& safe_volume)
{
  if (true == isDeviceOpened)
  {
    string strPassword = string (password);
    
    unsigned long size = static_cast <unsigned long> (strlen (password)) + sizeof (char);
    printf("\nInfo: ChangePassword (%s) size = %u\n", password, size);
    if (false == diskCtl.changePassword (strPassword, safe_volume))
    {
      printf("\nError: ChangePassword (%s) return false\n", password);
    }  
    else
    {
      printf("\nSuccess: ChangePassword (%s) return true\n", password);
      SetPassword (diskCtl, password, safe_volume);
    }  
  }
} // ChangePassword

void PrintDiskId (char* disk_name)
{
    string disk_id;
    
    if (0 < udisk::get_disk_id (disk_name, disk_id))
        printf("\nDisk ID: %s\n", disk_id.c_str ());  
    else
        printf("\nDisk ID: unknown\n");      
} // PrintDiskId

void OnlineCommit (UDiskControl& diskCtl, const string& safe_volume)
{
  if (true == isDeviceOpened)
  {
    if (false == diskCtl.onlineCommit (safe_volume))
      printf("\nError: onlineCommit () return false\n");
    else
      printf("\nSuccess: onlineCommit () return true\n");  
  }
} // OnlineCommit

void GetCommitStatus (UDiskControl& diskCtl, const string& safe_volume)
{
  if (true == isDeviceOpened)
  {
    online_commit::state_t state = online_commit::state::state_min;
    
    if (false == diskCtl.getCommitStatus (state, safe_volume))
      printf("\nError: getCommitStatus () return false\n");
    else
      printf("\nSuccess: getCommitStatus () return true, status = %u\n", state);  
  }
} // GetCommitStatus

void WaitCommitFinished (UDiskControl& diskCtl, const string& safe_volume)
{
  if (true == isDeviceOpened)
  {
    online_commit::state_t state = online_commit::state::state_min;
    
    if (false == diskCtl.waitCommitFinished (state, safe_volume))
      printf("\nError: waitCommitFinished () return false\n");
    else
      printf("\nSuccess: waitCommitFinished () return true, status = %u\n", state);  
  }
} // WaitCommitFinished

void PrintSafeVolumeNames (UDiskControl& diskCtl)
{
    if (true == isDeviceOpened)
    {
        UDiskControl::list_of_strings safe_volumes;
        
        if (true == diskCtl.getSafeVolumeNames (safe_volumes))
        {
            printf("\nSussess: getSafeVolumeNames () return true:\n");
            
            for (UDiskControl::list_of_strings::iterator i = safe_volumes.begin (); i != safe_volumes.end (); ++i)
            {
                printf("\n        %s", (*i).c_str ());
            }
        }
        else
        {
            printf("\nError: getSafeVolumeNames () return false\n");
        }
    }
} // PrintSafeVolumeNames

void show_journal_file_clusters (const string& journal_file)
{
    string             result_clusters;
    wstring            journal_file_path;    

    commonlib::string2wstring (journal_file_path, journal_file);

    file_space::file_clusters_t  file_clusters;
    unsigned __int64 clusters_count = file_space::get_file_clusters (string (journal_file_path.begin (), journal_file_path.end ()), file_clusters);
    
    unsigned __int64 clusters_size = 0;
    for (file_space::file_clusters_t::iterator i = file_clusters.begin (); i != file_clusters.end (); ++i)
    {
        clusters_size += (*i).m_size;
    }
    
    size_t result_array_size = 0;
    unsigned char* clusters_array = file_clusters2byte_array (file_clusters, result_array_size);
    
    size_t str_length = commonlib::bin2hex (clusters_array, result_array_size, result_clusters);
    
    printf("\nclusters start: size %i64\n\n", clusters_size);
    
    printf("%s", result_clusters.c_str ());
    
    printf("\n\nclusters end");
    
    
    return;    
} // create_journal_file
