//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     addfilter.cpp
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

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <conio.h>
#include <io.h>

// defines GUID
#include <initguid.h>

// the SetupDiXXX api (from the DDK)
#include <setupapi.h>

// defines guids for device classes (DiskClassGuid, etc)
#include <devioctl.h>
#include <ntddstor.h>

#include "addfilter.h"
#include "queryobjectstree.h"
#include "../../../kernelmode/source/undoabledisk/journalinfo.h"
#include "../../../kernelmode/source/kclass/kstreams.h"

#include "commonlib/commonlib.h"
#include "commonlib/config/w32registrynode.h"
#include "file_space/file_space_support.h"
#include "udisk_support.h"

#include <string>
#include <algorithm>
#include <hash_map>

using namespace std;
using namespace kstream;

typedef stdext::hash_map <wstring, wstring> device_names_map_t;

using commonlib::sguard::scope_guard;
using commonlib::sguard::make_guard;
using commonlib::ptr_to_byte_array;
using commonlib::ptr_to_char_array;

static const GUID GUID_STORAGE_VOLUME = { 0x71a27cdd, 0x812a, 0x11d0, 0xbe,0xc7, 0x08, 0x00, 0x2b, 0xe2, 0x09, 0x2f };
static const GUID GUID_STORAGE_DISK   = { 0x4D36E967, 0xE325, 0x11CE, 0xBF,0xC1, 0x08, 0x00, 0x2B, 0xE1, 0x03, 0x18 };

static const GUID * deviceGuids[] = 
{
  //&GUID_DEVINTERFACE_DISK,
  &GUID_DEVINTERFACE_VOLUME//,
  //&GUID_DEVINTERFACE_PARTITION,
};
static const int  numdeviceGuids      = sizeof (deviceGuids) / sizeof (LPGUID);

#define FILTERS_TYPE_NAME "LowerFilters"
                                       
static const char* CLASS_NODE_NAME   = "HKLM\\SYSTEM\\CurrentControlSet\\Control\\Class\\{71A27CDD-812A-11D0-BEC7-08002BE2092F}";

static const char* AddRegSectionName = "[undoablevolume.AddReg]";
static const char* FiltersName       = "HKLM, System\\CurrentControlSet\\Control\\Class\\{71A27CDD-812A-11D0-BEC7-08002BE2092F}, " FILTERS_TYPE_NAME ", 0x00010000, ";
static const char* FiltersName1      = "HKLM, System\\CurrentControlSet\\Control\\Class\\{71A27CDD-812A-11D0-BEC7-08002BE2092F}, " FILTERS_TYPE_NAME ", 0x00010008, ";

static const char* ParamSectionName  = "[undoablevolume.Service.Parameters]";
static const char* SafeVolumeName    = "HKR, Parameters, SafeVolumeName, 0x00000000, ";    //\Device\HarddiskVolume2
static const char* JournalVolumeName = "HKR, Parameters, JournalVolumeName, 0x00000000, "; //\Device\HarddiskVolume3
static const char* SafeDiskName      = "HKR, Parameters, SafeDiskName, 0x00000000, ";      //\Device\HarddiskVolume2
static const char* JournalDiskName   = "HKR, Parameters, JournalDiskName, 0x00000000, ";   //\Device\HarddiskVolume3
static const char* JournalType       = "HKR, Parameters, JournalType, 0x00010001, ";       //0 - Unknown, 1 - Mirror, 2 - Limited, 3 - Mirror_v1, 4 - Limited_v1, 5 - Limited_v2
static const char* JournalSize       = "HKR, Parameters, JournalSize, 0x00010001, ";       //size into MBytes
static const char* JournalClusters   = "HKR, Parameters, JournalClusters, 0x00000000, ";   //hex string contained journal file cluster for Limited_v2
static const char* JournalFileName   = "HKR, Parameters, JournalFileName, 0x00000000, ";   // journal file name without path for Limited_v2

static const char* InstallServiceCmd = "RUNDLL32.EXE SETUPAPI.DLL,InstallHinfSection DefaultInstall";

static 
void 
PrintDeviceNameEx (
    HDEVINFO devInfo, 
    SP_DEVINFO_DATA& devInfoData, 
    const GUID* guid
);

static 
void 
PrintDeviceName (
    HDEVINFO deviceInfoSet, 
    SP_DEVINFO_DATA& deviceInfoData
);
  
static
PBYTE
GetDeviceRegistryProperty (
    IN HDEVINFO DeviceInfoSet,
    IN PSP_DEVINFO_DATA DeviceInfoData,
    IN DWORD Property,
    OUT PDWORD PropertyRegDataType
);

void
GetNewInfFile (
    const string& infFileName, 
    string& newInfFilePath
);
  
void 
CreateAddRegSection (
    string& section, 
    const string& safeVolume, 
    const string& journalVolume, 
    const string& safeDisk, 
    const string& journalDisk,
    const string& journalType, 
    const string& journalSize,
    const string& journal_file_clusters,
    const string& journal_file_name
);
  
bool
create_filters_string (
    string& _filters_string
);

string 
create_journal_file (
    const string& safe_volume, 
    unsigned __int64 file_size,
    const string& journal_file_name,
    unsigned __int64& file_clusters_count
);
  
bool 
StartWin32Process (
    const char* szCommandLine
);

void 
fill_device_names_map (
    device_names_map_t& device_names_map
);

////////////////////////////////////////////////////////////////////////////////////////////////////////  
////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////

//
// default param = "132"
//
string get_install_command (const string& param)
{
    return std::string (InstallServiceCmd).append (" ").append (param).append (" ");
} //  get_install_command

void PrintDeviceNames ()
{
/*
  HDEVINFO                 devInfo = INVALID_HANDLE_VALUE;
  SP_DEVINFO_DATA          devInfoData;

  for (int devGuidIndex = 0; devGuidIndex<numdeviceGuids; ++devGuidIndex) 
  {
    devInfo = SetupDiGetClassDevs (deviceGuids[devGuidIndex], NULL, NULL, DIGCF_PROFILE | DIGCF_DEVICEINTERFACE | DIGCF_PRESENT);
    //devInfo = SetupDiGetClassDevs (NULL, NULL, NULL, DIGCF_ALLCLASSES);

    if (devInfo == INVALID_HANDLE_VALUE) 
    {
      printf ("\ngot INVALID_HANDLE_VALUE!\n");
      return;
    }
    
    devInfoData.cbSize = sizeof (SP_DEVINFO_DATA);

    for (int deviceIndex = 0; SetupDiEnumDeviceInfo (devInfo, deviceIndex, &devInfoData); ++deviceIndex)
    {
      if (0 == deviceIndex)
        printf ("\nVolumes:\n");
      //PrintDeviceNameEx (devInfo, devInfoData, deviceGuids[devGuidIndex]);
      //printf ("\n");
      
      if (
             FALSE == IsEqualGUID (GUID_STORAGE_VOLUME, devInfoData.ClassGuid)
          //&& FALSE == IsEqualGUID (GUID_STORAGE_DISK, devInfoData.ClassGuid)  
         )
        continue;
      
      PrintDeviceName (devInfo, devInfoData);
      printf ("\n");
    }
    DWORD lastError = GetLastError ();
    if (ERROR_NO_MORE_ITEMS != lastError)
      printf ("\nlastError = %u", lastError);
  }

  static const wchar_t* rootDir = L"\\Device\\Harddisk";
  wchar_t           number [16];
  ntobj::StringList deviceList;
  
  for (int ind=0; ; ++ind)
  {
    swprintf (number, L"%u", ind);
    deviceList.clear ();
    size_t result = ntobj::QueryXxx (wstring (rootDir) + wstring (number), deviceList, ntobj::Device);
    if (0 != result)
    {
      if (0 == ind)
        wprintf (L"\nDisks:");
      for (ntobj::StringList::iterator i = deviceList.begin (); i != deviceList.end (); ++i)
      {
        if (-1 != (*i).find (L"\\DR"))
          wprintf (L"\n%s", (*i).c_str ());
      }
    }
    else
    {
      break;
    }
  }
*/ 
  static const wchar_t* rootDir = L"\\Device\\Harddisk";
  wchar_t           number [16];
  ntobj::StringList deviceList;
  
  for (int ind=0; ; ++ind)
  {
    swprintf (number, L"%u", ind);
    deviceList.clear ();
    size_t result = ntobj::QueryXxx (wstring (rootDir) + wstring (number), deviceList, ntobj::SymbolicLink);
    if (0 != result)
    {
      if (0 == ind)
        wprintf (L"\nVolumes:");
      for (ntobj::StringList::iterator i = deviceList.begin (); i != deviceList.end (); ++i)
      {
        if (-1 == (*i).find (L"\\Partition0"))
        {
          wstring targetName = ntobj::QuerySymLinkTarget ((*i));
          wprintf (L"\n%s => %s", (*i).c_str (), targetName.c_str ());
        }  
      }
    }
    else
    {
      break;
    }
  }   
  
  static const wchar_t* dos2kRootDir = L"\\GLOBAL??";
  static const wchar_t* dosNtRootDir = L"\\??";
  ntobj::StringList dosDeviceList;
  
  ntobj::QueryXxx (wstring (dos2kRootDir), dosDeviceList, ntobj::SymbolicLink);
  //ntobj::QueryXxx (wstring (dosNtRootDir), dosDeviceList, ntobj::SymbolicLink);
  if (0 < dosDeviceList.size ())
  {
    for (int ind='a'; ind <= 'z'; ++ind)
    {
      swprintf (number, L"%c:", ind);
      for (ntobj::StringList::iterator i = dosDeviceList.begin (); i != dosDeviceList.end (); ++i)
      {
        if (-1 != (*i).find (number) || -1 != (*i).find (_wcsupr (number))) 
        {
          wstring targetName = ntobj::QuerySymLinkTarget ((*i));
          if (-1 != (*i).find (L"\\GLOBAL??\\"))
            wprintf (L"\n%s => %s", (*i).c_str () + (sizeof (L"\\GLOBAL??\\") - sizeof (wchar_t)) / sizeof (wchar_t), targetName.c_str ());
          else
            wprintf (L"\n%s => %s", (*i).c_str (), targetName.c_str ());
        }  
      }
    }
  }
  
  for (int ind=0; ; ++ind)
  {
    swprintf (number, L"%u", ind);
    deviceList.clear ();
    size_t result = ntobj::QueryXxx (wstring (rootDir) + wstring (number), deviceList, ntobj::SymbolicLink);
    if (0 != result)
    {
      if (0 == ind)
        wprintf (L"\n\nDisks:");
      for (ntobj::StringList::iterator i = deviceList.begin (); i != deviceList.end (); ++i)
      {
        if (-1 != (*i).find (L"\\Partition0"))
        {
          wstring targetName = ntobj::QuerySymLinkTarget ((*i));
          wprintf (L"\n%s => %s", (*i).c_str (), targetName.c_str ());
        }  
      }
    }
    else
    {
      break;
    }
  }
} // printDevices

void PrintDeviceNameEx (HDEVINFO devInfo, SP_DEVINFO_DATA& devInfoData, const GUID* guid)
{
  SP_INTERFACE_DEVICE_DATA ifdata;  
  
  ifdata.cbSize = sizeof(ifdata);  
  for (int i=0; TRUE == SetupDiEnumDeviceInterfaces(devInfo, &devInfoData, guid, i, &ifdata); ++i)  
  {  
    DWORD ReqLen;  
  
    SetupDiGetDeviceInterfaceDetail (devInfo, &ifdata, NULL, 0, &ReqLen, NULL);  
  
    PSP_INTERFACE_DEVICE_DETAIL_DATA ifDetail = (PSP_INTERFACE_DEVICE_DETAIL_DATA)(new char[ReqLen]);  
  
    ifDetail->cbSize = sizeof(SP_INTERFACE_DEVICE_DETAIL_DATA);  
  
    if (TRUE == SetupDiGetDeviceInterfaceDetail(devInfo, &ifdata, ifDetail, ReqLen, NULL, NULL))
    {
      printf("%s", ifDetail->DevicePath);  
    }
  
    delete[] (char*) ifDetail;
  } // if (TRUE == SetupDiEnumDeviceInterfaces(devInfo, &devInfoData, &GUID_DEVINTERFACE_DISK, 0, &ifdata))}
}  

void PrintDeviceName (HDEVINFO deviceInfoSet, SP_DEVINFO_DATA& deviceInfoData)
{
  DWORD  regDataType;
  LPTSTR deviceName;
  
  deviceName = (LPTSTR) GetDeviceRegistryProperty (deviceInfoSet, &deviceInfoData, SPDRP_PHYSICAL_DEVICE_OBJECT_NAME, &regDataType);
  if (NULL != deviceName)
  {
    if (regDataType != REG_SZ)
    {
      printf ("PrintDeviceName(): registry key is not an SZ!");
    }
    else
    {
      if (0 != _strnicmp (deviceName, "\\Device", (sizeof ("\\Device") / sizeof (char)) - 1))
        printf ("\\Device\\");

      printf ("%s", deviceName);
    }
    
    delete[] deviceName;
  }
  else
  {
    printf ("PrintDeviceName (): registry key is NULL! error: %u", GetLastError());
  }
} // PrintDeviceName

PBYTE
GetDeviceRegistryProperty (
  IN HDEVINFO DeviceInfoSet,
  IN PSP_DEVINFO_DATA DeviceInfoData,
  IN DWORD Property,
  OUT PDWORD PropertyRegDataType
  )
{
  DWORD length = 0;
  PBYTE buffer = NULL;

    // get the required length of the buffer
  if (SetupDiGetDeviceRegistryProperty( DeviceInfoSet,
                                        DeviceInfoData,
                                        Property,
                                        NULL,   // registry data type
                                        NULL,   // buffer
                                        0,      // buffer size
                                        &length // required size
                                      ) 
     )
  {
    printf("in GetDeviceRegistryProperty(): "
           "call SetupDiGetDeviceRegistryProperty did not fail? (%x)\n",
           GetLastError());
    return (NULL);
  }

  if (GetLastError() != ERROR_INSUFFICIENT_BUFFER)
    return (NULL);

  buffer = (PBYTE) new BYTE [length];
  if (buffer == NULL)
  {
    printf("in GetDeviceRegistryProperty(): unable to allocate memory!\n");
    return (NULL);
  }
  
  if (!SetupDiGetDeviceRegistryProperty (DeviceInfoSet,
                                         DeviceInfoData,
                                         Property,
                                         PropertyRegDataType,
                                         buffer,
                                         length,
                                         NULL // required size
                                        ) 
      )
  {
    printf("in GetDeviceRegistryProperty(): "
           "couldn't get registry property! error: %i\n",
           GetLastError());
    delete[] buffer;
    return (NULL);
  }

  return (buffer);
} // GetDeviceRegistryProperty

wstring searchLinkToVolume (ntobj::StringList partitionList, const wstring& objectName)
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
} // searchLinkToVolume

string convertObjectName (const string& objectName)
{
  string convertedObjectName;
  
  wstring w_objectName;
  wstring w_convertedObjectName;
  
  for (size_t i=0; i < objectName.size (); ++i)
  {
    w_objectName += objectName [i];
  }
  
  transform (w_objectName.begin (), w_objectName.end (), w_objectName.begin (), tolower);
  
  static const wchar_t* hddRootDir = L"\\Device\\Harddisk";
  static const wchar_t* dos2kRootDir = L"\\GLOBAL??";
  static const wchar_t* dosRootDir = L"\\??";
  wchar_t           number [16];
  ntobj::StringList hddDeviceList;
  ntobj::StringList dosDeviceList;
  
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
          w_convertedObjectName = searchLinkToVolume (hddDeviceList, ntobj::QuerySymLinkTarget ((*i), ntobj::Tolower));
          if (0 < w_convertedObjectName.size ())
          {
            for (size_t j=0; j < w_convertedObjectName.size (); ++j)
            {
              convertedObjectName += static_cast <char> (w_convertedObjectName [j]);
            }
            break;
          }
        }  
      }
    }
  }
  
  if (0 >= convertedObjectName.size ())
  {
    w_convertedObjectName = searchLinkToVolume (hddDeviceList, w_objectName);
    if (0 < w_convertedObjectName.size ())
    {
      for (size_t j=0; j < w_convertedObjectName.size (); ++j)
      {
        convertedObjectName += static_cast <char> (w_convertedObjectName [j]);
      }
    }
  } // if (0 >= convertedObjectName.size ())
 
  return convertedObjectName;
} // convertObjectName

bool simple_install_filter (const string& infFilePath, bool silence, const string& param)
{
    bool   install_result = false;
    bool   invalidParams  = (0 >= infFilePath.size ());
    
    if (true == invalidParams)
    {
#if !(__UDC_EXPORT__ && _WINDLL)
        printf ("\ninstall_multivolume_filter (): invalid path to inf file\n");
#endif    
        return install_result;
    }
    
    ///////////////////////////////////////////////////////////////
    ///////////////////////////////////////////////////////////////
    ///////////////////////////////////////////////////////////////
    string _filters_string;
    if (false == create_filters_string (_filters_string))
    {
#if !(__UDC_EXPORT__ && _WINDLL)    
        printf ("\nInstallFilter (): error get filters from registry\n");
#endif        
        return install_result;
    }
    
    long   file_size    = 0;
    FILE*  inf_file     = fopen (infFilePath.c_str (), "rb");  
    if (NULL == inf_file)
    {
#if !(__UDC_EXPORT__ && _WINDLL)    
        printf ("\nInstallFilter (): error open inf file\n");
#endif        
        return install_result;
    }
    scope_guard file_guard = make_guard (inf_file, &::fclose);    
    
    fseek (inf_file, 0, SEEK_END);
    file_size = ftell (inf_file);
    fseek (inf_file, 0, SEEK_SET);
    
    if (0 == file_size)
    {
#if !(__UDC_EXPORT__ && _WINDLL)    
        printf ("\nInstallFilter (): inf file is empty\n");
#endif        
        return install_result;
    }
    
    ptr_to_char_array buffer (new char[file_size + 1]);
    if (NULL == buffer.get ())
    {
#if !(__UDC_EXPORT__ && _WINDLL)    
        printf ("\nInstallFilter (): no memory\n");
#endif        
        return install_result;
    }
    
    buffer.get () [file_size] = 0;
    if (file_size != fread (buffer.get (), sizeof (char), file_size, inf_file))
    {
#if !(__UDC_EXPORT__ && _WINDLL)    
        printf ("\nInstallFilter (): error reading if file\n");
#endif        
        return install_result;
    }
    
    file_guard.free ();
    
    string newInfFilePath;
            
    GetNewInfFile (infFilePath, newInfFilePath);
    if (0 >= newInfFilePath.size ())
    {
#if !(__UDC_EXPORT__ && _WINDLL)    
        printf ("\nInstallFilter (): error creating temporary name for inf file\n");
#endif        
        return install_result;
    }
    
    FILE* new_file = fopen (newInfFilePath.c_str (), "wb");
    if (NULL == new_file)
    {
#if !(__UDC_EXPORT__ && _WINDLL)    
        printf ("\nInstallFilter (): error creating temporary inf file\n");
#endif        
        return install_result;
    }
    scope_guard new_file_guard = make_guard (new_file, &::fclose);    
    
    fwrite (buffer.get (), sizeof (char), file_size, new_file);
    fwrite (_filters_string.c_str (), sizeof (char), _filters_string.size (), new_file);
    
    new_file_guard.free ();
    /////////////////////////////////////////////////////////////
    /////////////////////////////////////////////////////////////
    /////////////////////////////////////////////////////////////
    
    string installString;
    
    //installString.append ("RUNDLL32.EXE SETUPAPI.DLL,InstallHinfSection DefaultInstall 132 ");
    installString.append (get_install_command (param));
    installString.append (/*infFilePath*/ newInfFilePath);
                
#if !(__UDC_EXPORT__ && _WINDLL)
    if (false == silence)
    {
        printf ("\nInstall file:      %s", installString.c_str ());
        printf ("\nPress any key for continue install or press 'Esc' for break.");
        int sym = getch ();
        
        if (0x1b == sym)
        {
            printf ("\nInstallation cancelled.\n");
            return install_result;
        }
    }
#endif
                
    install_result = StartWin32Process (installString.c_str ());
    
    return install_result;
} // install_multivolume_filter

bool 
    InstallFilter (
        const string& infFilePath, 
        const string& _safeVolume, 
        const string& _journalVolume, 
        const string& _safeDisk, 
        const string& _journalDisk, 
        const string& journalType, 
        const string& journalSize, 
        const string& journal_file_name, 
        bool silence,
        const string& param
    )
{
  bool   install_result = false;
  bool   invalidParams  = (0 >= infFilePath.size ());
  
  string safeVolume;
  string journalVolume;
  string safeDisk;
  string journalDisk;
  string journal_file_clusters;
  
  JournalInfo::JournalType::journal_type_t journal_type = JournalInfo::JournalType::Unknown;
  unsigned __int64                         journal_size = 0;
  unsigned __int64                         journal_volume_size = 0;
  
  if (0 < _safeVolume.size ())
  {
    safeVolume = convertObjectName (_safeVolume);
    invalidParams = (0 >= safeVolume.size ());
#ifdef __DEBUG__
	if (invalidParams)
 		printf ("\nInstallFilter (): invalid safe volume size\n");
#endif
  }  
  
  if (0 < _journalVolume.size ())
  {
    journalVolume = convertObjectName (_journalVolume);
    invalidParams = (0 >= journalVolume.size ());
#ifdef __DEBUG__
	if (invalidParams)
		printf ("\nInstallFilter (): invalid _journalVolume.size\n");
#endif
  }  
  
  if (0 < _safeDisk.size ())
  {
    safeDisk = convertObjectName (_safeDisk);
    invalidParams = (0 >= safeDisk.size ());
#ifdef __DEBUG__
	if (invalidParams)
	   printf ("\nInstallFilter (): invalid _safeDisk.size\n");
#endif
  }  
  
  if (0 < _journalDisk.size ())
  {
    journalDisk = convertObjectName (_journalDisk);
    invalidParams = (0 >= journalDisk.size ());
#ifdef __DEBUG__
	if (invalidParams)
		printf ("\nInstallFilter (): invalid _journalDisk.size\n");
#endif
  }  
  
  if (0 >= journalType.size ())
  {
    invalidParams = true;
#ifdef __DEBUG__
	if (invalidParams)
		printf ("\nInstallFilter (): invalid journalType.size\n");
#endif
  }
  else
  {
    journal_type = static_cast <JournalInfo::JournalType::journal_type_t> (atoi (journalType.c_str ()));
    if (JournalInfo::JournalType::Unknown >= journal_type || JournalInfo::JournalType::TypeMax <= journal_type)
        invalidParams = true;
  }
  
#pragma message (__WARNING__ "WARNINIG - journal volume size must be above max journal size on 32Mb")
  
  if (
         JournalInfo::JournalType::Limited == journal_type
      || JournalInfo::JournalType::Limited_v1 == journal_type
      || JournalInfo::JournalType::Limited_v2 == journal_type
     )
  {
    if (0 < journalSize.size ())
        journal_size = _atoi64 (journalSize.c_str ()) * (1024UI64 * 1024UI64);
    
    if ((32UI64 * (1024UI64 * 1024UI64)) >= journal_size)
        invalidParams = true;
        
    journal_volume_size = journal_size + (32UI64 * (1024UI64 * 1024UI64));
  }
  
  if (true == invalidParams)
  {
#if !(__UDC_EXPORT__ && _WINDLL)
    printf ("\nInstallFilter (): invalid parameters\n");
#endif    
    return install_result;
  }
  
  if (JournalInfo::JournalType::Limited_v2 == journal_type)
  {
#pragma message (__WARNING__ "WARNINIG - 32Mb from journal size reserved for system usage")

    unsigned __int64 file_clusters_count = 0;
    journal_file_clusters = create_journal_file (safeVolume, journal_volume_size, journal_file_name, file_clusters_count);
    if (0 >= file_clusters_count || 0 >= journal_file_clusters.size ())
    {
#if !(__UDC_EXPORT__ && _WINDLL)    
        printf ("\nInstallFilter (): invalid journal file creation\n");
#endif        
        return install_result;
    }
  }
  
  string _filters_string;
  if (false == create_filters_string (_filters_string))
  {
#if !(__UDC_EXPORT__ && _WINDLL)    
        printf ("\nInstallFilter (): error get filters from registry\n");
#endif        
        return install_result;
  }
  
  //if (false == silence)
  //{
  //  printf ("\nsafe volume:       %s", safeVolume.c_str ());
  //  printf ("\njournal volume:    %s", journalVolume.c_str ());
  //  printf ("\njournal type:      %s", JournalInfo::decodeType (journal_type));
  //  printf ("\njournal size (Mb): %s", journalSize.c_str ());
  //  printf ("\nsafe disk:         %s", safeDisk.c_str ());
  //  printf ("\njournal disk:      %s", journalDisk.c_str ());
  //  printf ("\nPress any key for continue install or press 'Esc' for break.");
  //  int sym = getch ();
  //  
  //  if (0x1b == sym)
  //  {
  //    printf ("\nInstallation cancelled.\n");
  //    return install_result;
  //  }
  //}
  
  long   fileSize = 0;;
  FILE*  infFile  = fopen (infFilePath.c_str (), "rb");  
  if (NULL != infFile)
  {
    fseek (infFile, 0, SEEK_END);
    fileSize = ftell (infFile);
    fseek (infFile, 0, SEEK_SET);
    
    if (0 != fileSize)
    {
      char* buffer = new char [fileSize + sizeof (char)];
      char* endOfFirstPart    = buffer;
      char* startOfSecondPart = buffer + fileSize;
      if (NULL != buffer)
      {
        buffer [fileSize] = 0;
        if (fileSize == fread (buffer, sizeof (char), fileSize, infFile))
        {
          endOfFirstPart = strstr (buffer, ParamSectionName);
          if (NULL != endOfFirstPart)
          {
            startOfSecondPart = strchr (endOfFirstPart + sizeof (ParamSectionName) - sizeof (char), '[');
            if (NULL == startOfSecondPart)
              startOfSecondPart = buffer + fileSize;
              
            string _str;  
            CreateAddRegSection (
                _str, 
                safeVolume, 
                journalVolume, 
                safeDisk, 
                journalDisk, 
                journalType, 
                journalSize, 
                "" /*journal_file_clusters*/, 
                "" /*journal_file_name*/
            );
            
            string newInfFilePath;
            
            GetNewInfFile (infFilePath, newInfFilePath);
            if (0 < newInfFilePath.size ())
            {
              FILE* newFile = fopen (newInfFilePath.c_str (), "wb");
              if (NULL != newFile)
              {
                if (0 < (endOfFirstPart - buffer))
                  fwrite (buffer, sizeof (char), endOfFirstPart - buffer, newFile);
                
                fwrite (_str.c_str (), sizeof (char), _str.size (), newFile);  
                
                if (0 < (fileSize - (startOfSecondPart - buffer)))
                  fwrite (startOfSecondPart, sizeof (char), fileSize - (startOfSecondPart - buffer), newFile);
                
                fwrite (_filters_string.c_str (), sizeof (char), _filters_string.size (), newFile);
                
                fclose (newFile);
                
                if (JournalInfo::JournalType::Limited_v2 == journal_type)
                    udisk::set_journal_file_info ("", journal_file_name, journal_file_clusters);    
                
                string installString;
                //installString.append ("DefaultInstall 132 ");
                //installString.append ("RUNDLL32.EXE SETUPAPI.DLL,InstallHinfSection DefaultInstall 132 ");
                installString.append (get_install_command (param));
                installString.append (newInfFilePath);
                
#if !(__UDC_EXPORT__ && _WINDLL)
                if (false == silence)
                {
                    printf ("\nsafe volume:       %s", safeVolume.c_str ());
                    printf ("\njournal volume:    %s", journalVolume.c_str ());
                    printf ("\njournal type:      %s", JournalInfo::decodeType (journal_type));
                    printf ("\njournal size (Mb): %s", journalSize.c_str ());
                    printf ("\nsafe disk:         %s", safeDisk.c_str ());
                    printf ("\njournal disk:      %s", journalDisk.c_str ());
                    printf ("\njournal file name: %s", journal_file_name.c_str ());
                    printf ("\nInstall file:      %s", installString.c_str ());
                    printf ("\nPress any key for continue install or press 'Esc' for break.");
                    int sym = getch ();
                    
                    if (0x1b == sym)
                    {
                        printf ("\nInstallation cancelled.\n");
                        delete[] buffer;
                        return install_result;
                    }
                }
#endif
                
                install_result = StartWin32Process (installString.c_str ());
                //InstallHinfSection (NULL, NULL, installString.c_str (), 0); 
                
                //DeleteFile (newInfFilePath.c_str ());
              } // if (NULL != newFile)
            } // if (0 < newInfFilePath.size ())
          } // if (NULL != endOfFirstPart)
        } // if (fileSize == fread (buffer, sizeof (char), fileSize, infFile))
        else
        {
#if !(__UDC_EXPORT__ && _WINDLL)        
          printf ("\nInstallFilter (): read error\n");
#endif          
          ;
        }

        delete[] buffer;
      }
    } // if (0 != fileSize)

    fclose (infFile);
  } // if (NULL != infFile)
  else
  {
#if !(__UDC_EXPORT__ && _WINDLL)  
    printf ("\nInstallFilter (): error file inf open - %s\n", infFilePath.c_str ());
#endif
    ;
  }
  
  return install_result;
} // InstallFilter

void GetNewInfFile (const string& infFilePath, string& newInfFilePath)
{
  char newFilePath [_MAX_PATH];
  char drive[_MAX_DRIVE];
  char dir[_MAX_DIR];
  char fname[_MAX_FNAME];
  char ext[_MAX_EXT];

  _splitpath (infFilePath.c_str (), drive, dir, fname, ext);
  
  size_t size   = _MAX_PATH - strlen (fname) - strlen (ext) - sizeof (char);
  DWORD  result = GetTempPath ((DWORD) size, newFilePath);
  if (0 == result || result > size)
    return;
    
  strcat (newFilePath, fname);
  strcat (newFilePath, ext);
  newInfFilePath.append (newFilePath);
} // GetNewInfFile

void CreateAddRegSection (string& section, const string& safeVolume, const string& journalVolume, const string& safeDisk, const string& journalDisk, const string& journalType, const string& journalSize, const string& journal_file_clusters, const string& journal_file_name)
{
  section.append (ParamSectionName);
  section.append ("\n");
  
  if (0 < safeVolume.size ())
  {
    section.append (SafeVolumeName);
    section.append (safeVolume);
    section.append ("\n");
  } 
  
  if (0 < journalVolume.size ())
  {
    section.append (JournalVolumeName);
    section.append (journalVolume);  
    section.append ("\n");
  }  
  
  if (0 < safeDisk.size ())
  {
    section.append (SafeDiskName);
    section.append (safeDisk);
    section.append ("\n");
  } 
  
  if (0 < journalDisk.size ())
  {
    section.append (JournalDiskName);
    section.append (journalDisk);  
    section.append ("\n");
  }  
  
  if (0 < journalType.size ())
  {
    section.append (JournalType);
    section.append (journalType);  
    section.append ("\n");
  }
  
  if (0 < journalSize.size ())
  {
    section.append (JournalSize);
    section.append (journalSize);  
    section.append ("\n");
  }
  
  if (0 < journal_file_clusters.size ())
  {
    section.append (JournalClusters);
    section.append (journal_file_clusters);  
    section.append ("\n");
  }
  
  if (0 < journal_file_name.size ())
  {
    section.append (JournalFileName);
    section.append (journal_file_name);  
    section.append ("\n");
  }
  
  section.append ("\n");

#define FIX_NEWLINE_ISSUE
#ifdef FIX_NEWLINE_ISSUE
	FILE *file = fopen("$$$fix_newline_issue$$$.txt", "wb");
	fwrite(section.c_str(), section.size(), 1, file);
	fclose(file);
#endif
} // CreateAddRegSection

bool create_filters_string (string& _filters_string)
{
    string filters;
    
    try
    {
        commonlib::config::w32_registry_node w32_registry_node (CLASS_NODE_NAME, false);
        
        filters = w32_registry_node.getString (FILTERS_TYPE_NAME);
    }
    catch (std::exception&)
    {
        return false;
    }

    _filters_string.append ("\n").append (AddRegSectionName);

    _filters_string.append ("\n").append (FiltersName);
    _filters_string.append ("undoablevolume");

    for (string::iterator i = filters.begin (); i != filters.end (); )
    {
        if (0 != *i)
        {
            _filters_string.append ("\n").append (FiltersName1);
            _filters_string.append (&(*i));
        }
        
        while (0 != *i++);
    }
    
    //_filters_string.append ("\n").append (AddRegSectionName);
    //_filters_string.append ("\n").append (FiltersName);
    //
    //_filters_string.append ("\"").append ("undoablevolume\\0");
    //
    //for (string::iterator i = filters.begin (); i != filters.end (); )
    //{
    //    _filters_string.append (&(*i));
    //    _filters_string.append ("\\0");
    //    
    //    while (0 != *i++);
    //}

    //_filters_string.append ("\"");

    _filters_string.append ("\n");
    
    return true;
} // create_filters_string


void test_journal_file_read (const string& safe_volume)
{
    printf ("\nStart test_journal_file_read ().");
    
    wstring            journal_file_name (L"$udjour$.$$$");
    
    wstring            w_safe_volume;
    device_names_map_t device_names_map;
    wstring            dos_safe_volume;
    
    commonlib::string2wstring (w_safe_volume, safe_volume);
    transform (w_safe_volume.begin (), w_safe_volume.end (), w_safe_volume.begin (), tolower);
    
    fill_device_names_map (device_names_map);
    
    if (device_names_map.find (w_safe_volume) != device_names_map.end ())
        dos_safe_volume = device_names_map [w_safe_volume];
        
    if (0 >= dos_safe_volume.size ())
    {
        printf ("\nERROR - (0 >= dos_safe_volume.size ()).");
        return;
    }    
        
    wstring            journal_file_path;    
    
    journal_file_path.append (dos_safe_volume).append (L"/").append (journal_file_name);
    
    printf ("\nfile_name: %S", journal_file_path.c_str ());
    
    HANDLE file_handle = 
        ::CreateFileW (
            journal_file_path.c_str (),
            GENERIC_READ,
            0, // sharing
            0,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL | FILE_FLAG_NO_BUFFERING, // use FILE_FLAG_NO_BUFFERING
            0
        );
    if (INVALID_HANDLE_VALUE == file_handle)
    {
        printf ("\nERROR - (INVALID_HANDLE_VALUE == file_handle).");
        return;
    }
    
    scope_guard file_handle_guard = make_guard (file_handle, &::CloseHandle);        
    
    LARGE_INTEGER file_offset;
    
    file_offset.QuadPart = 0;
    
    if (FALSE == ::SetFilePointerEx (file_handle, file_offset, NULL, FILE_BEGIN))
    {
        printf ("\nERROR - (FALSE == ::SetFilePointerEx ()).");
        return;
    }    
        
    unsigned char buf [512];
    for (int i = 0; i < 20; ++i)
    {
        printf ("\nPress any key for read block.");
        int sym = getch ();
                    
        DWORD bytes_read;
        ReadFile (file_handle, buf, sizeof (buf), &bytes_read, NULL);    
    }
} // test_journal_file_read

string create_journal_file (const string& safe_volume, unsigned __int64 file_size, const string& _journal_file_name, unsigned __int64& file_clusters_count)
{
    wstring journal_file_name;
    
    commonlib::string2wstring (journal_file_name, _journal_file_name);
    if (0 >= journal_file_name.size ())
        journal_file_name.assign (L"$udjour$.$$$");
    
    string             result_clusters;
    
    wstring            w_safe_volume;
    device_names_map_t device_names_map;
    wstring            dos_safe_volume;
    
    file_clusters_count = 0;
    
    commonlib::string2wstring (w_safe_volume, safe_volume);
    transform (w_safe_volume.begin (), w_safe_volume.end (), w_safe_volume.begin (), tolower);
    
    fill_device_names_map (device_names_map);
    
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
    unsigned char* clusters_array = file_clusters2byte_array (file_clusters, result_array_size);
    
    size_t str_length = commonlib::bin2hex (clusters_array, result_array_size, result_clusters);
    
    if (0 < str_length)
    {
        file_guard.release ();
        file_clusters_count = clusters_count;
    }
        
    return result_clusters;    
} // create_journal_file

bool StartWin32Process(const char* szCommandLine) 
{   
  STARTUPINFO si;
  PROCESS_INFORMATION pi;

  ZeroMemory(&si, sizeof(STARTUPINFO));
  si.cb = sizeof(STARTUPINFO);

  if (CreateProcess (NULL, (LPSTR) szCommandLine, NULL, NULL, FALSE, CREATE_SUSPENDED, NULL, NULL, &si, &pi))
  {
    ResumeThread(pi.hThread);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return true;
  } 
  return false;
}

void fill_device_names_map (device_names_map_t& device_names_map)
{
    static const wchar_t* rootDir = L"\\Device\\Harddisk";
    wchar_t               number [16];
    ntobj::StringList     deviceList;
    
    device_names_map_t    device_names_map_tmp;

    for (int ind=0; ; ++ind)
    {
        swprintf (number, L"%u", ind);
        deviceList.clear ();
        size_t result = ntobj::QueryXxx (wstring (rootDir) + wstring (number), deviceList, ntobj::SymbolicLink);
        if (0 != result)
        {
//            if (0 == ind)
//                wprintf (L"\nVolumes:");
            for (ntobj::StringList::iterator i = deviceList.begin (); i != deviceList.end (); ++i)
            {
                if (-1 == (*i).find (L"\\Partition0"))
                {
                    wstring targetName = ntobj::QuerySymLinkTarget ((*i));
                    transform (targetName.begin (), targetName.end (), targetName.begin (), tolower);
                    
                    wstring tmp_str ((*i));
                    transform (tmp_str.begin (), tmp_str.end (), tmp_str.begin (), tolower);
                    
                    device_names_map_tmp [tmp_str]    = targetName;
                    device_names_map_tmp [targetName] = tmp_str;
                }  
            }
        }
        else
        {
            break;
        }
    }   

    static const wchar_t* dos2kRootDir = L"\\GLOBAL??";
    static const wchar_t* dosNtRootDir = L"\\??";
    ntobj::StringList dosDeviceList;

    ntobj::QueryXxx (wstring (dos2kRootDir), dosDeviceList, ntobj::SymbolicLink);
    //ntobj::QueryXxx (wstring (dosNtRootDir), dosDeviceList, ntobj::SymbolicLink);
    if (0 < dosDeviceList.size ())
    {
        for (int ind='a'; ind <= 'z'; ++ind)
        {
            swprintf (number, L"%c:", ind);
            for (ntobj::StringList::iterator i = dosDeviceList.begin (); i != dosDeviceList.end (); ++i)
            {
                if (-1 != (*i).find (number) || -1 != (*i).find (_wcsupr (number))) 
                {
                    wstring targetName = ntobj::QuerySymLinkTarget ((*i));
                    transform (targetName.begin (), targetName.end (), targetName.begin (), tolower);
                    if (-1 != (*i).find (L"\\GLOBAL??\\"))
                    {
                        //wprintf (L"\n%s => %s", (*i).c_str () + (sizeof (L"\\GLOBAL??\\") - sizeof (wchar_t)) / sizeof (wchar_t), targetName.c_str ());
                        wstring dos_name_short ((*i).c_str () + (sizeof (L"\\GLOBAL??\\") - sizeof (wchar_t)) / sizeof (wchar_t));
                        transform (dos_name_short.begin (), dos_name_short.end (), dos_name_short.begin (), tolower);
                        
                        device_names_map [targetName] = dos_name_short;
                        device_names_map [dos_name_short] = dos_name_short;
                        
                        if (device_names_map_tmp.find (targetName) != device_names_map_tmp.end ())
                            device_names_map [device_names_map_tmp [targetName]] = dos_name_short;
                        //device_names_map [device_names_map_tmp [targetName]] = dos_name_short;
                    }    
                    else
                    {
                        //wprintf (L"\n%s => %s", (*i).c_str (), targetName.c_str ());
                        wstring dos_name_short ((*i));
                        transform (dos_name_short.begin (), dos_name_short.end (), dos_name_short.begin (), tolower);
                        
                        device_names_map [targetName] = dos_name_short;
                        device_names_map [dos_name_short] = dos_name_short;
                        
                        if (device_names_map_tmp.find (targetName) != device_names_map_tmp.end ())
                            device_names_map [device_names_map_tmp [targetName]] = dos_name_short;
                    }    
                }  
            }
        }
    }
} // fill_device_names_map
