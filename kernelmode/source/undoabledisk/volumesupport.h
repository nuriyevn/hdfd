//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     volumesupport.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:13:35 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_VOLUME_SUPPORT_H_
 #define _KERNEL_MODE_VOLUME_SUPPORT_H_

#include <string>
#include <kclass/kbase.h>
#include <kclass/kutils.h>

#pragma warning(push, 3)
#include <ntdddisk.h>
#pragma warning(pop)

using namespace kclass;
using namespace std;

//******************************************************************//

#if (NTDDI_VERSION >= NTDDI_VISTA) || (_WIN32_WINNT >= _WIN32_WINNT_VISTA)
#pragma message (__WARNING__  "WARNING - THIS IS VISTA! __ADVANCED_DISK_FORMAT__ enabled")
//#define __ADVANCED_DISK_FORMAT__
#endif

namespace volume_support
{
  //
  // type definitions
  //
    #define FILTER_DEVICE_PROPOGATE_FLAGS            0
    #define FILTER_DEVICE_PROPOGATE_CHARACTERISTICS (FILE_REMOVABLE_MEDIA |  \
                                                     FILE_READ_ONLY_DEVICE | \
                                                     FILE_FLOPPY_DISKETTE    \
                                                    )
  
  
    typedef 
        s_ptr<PARTITION_INFORMATION_EX>     
            ptr_to_partition_info_ex;
    typedef 
        s_ptr<DISK_GEOMETRY_EX, alloc_new_as_array<DISK_GEOMETRY_EX, unsigned char> >
            ptr_to_disk_geometry_ex;


#ifdef __ADVANCED_DISK_FORMAT__
	typedef
		s_ptr<STORAGE_ACCESS_ALIGNMENT_DESCRIPTOR>
			ptr_to_alignment_descriptor;
#endif

    ptr_to_disk_geometry_ex			queryVolumeGeometry (PDEVICE_OBJECT volumeDevice);                   
    ptr_to_partition_info_ex		queryPartitionInfo (PDEVICE_OBJECT volumeDevice);
#ifdef __ADVANCED_DISK_FORMAT__
	ptr_to_alignment_descriptor queryAlignmentDescriptor (PDEVICE_OBJECT volumeDevice);
	ptr_to_alignment_descriptor get_alignment_descriptor_by_storage_property (PDEVICE_OBJECT disk_device_object);
#endif

    ptr_to_byte_array         get_disk_id (PDEVICE_OBJECT disk_device_object, size_t& result_length);
    ptr_to_byte_array         get_disk_id_by_smart (PDEVICE_OBJECT disk_device_object, size_t& result_length);
    ptr_to_byte_array         get_disk_id_by_storage_property (PDEVICE_OBJECT disk_device_object, size_t& result_length);

    bool                      get_file_area_info (const wstring& volume_name, __int64& file_area_offset, __int64& sectors_per_cluster, __int64& bytes_per_sector);

} // namespace volume_support


#endif // _KERNEL_MODE_VOLUME_SUPPORT_H_



