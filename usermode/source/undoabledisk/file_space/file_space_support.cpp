
#include "file_space_support.h"
#include "file_space_support_internal.h"

#include "../commonlib/commonlib.h"

#include "file_space_support_nt.h"

//#undef PSLIST_ENTRY
//#define PSLIST_ENTRY ::PSINGLE_LIST_ENTRY
//
//namespace NT {
//
//extern "C" {
//
//#pragma warning(disable: 4005)  // macro redefinition
////#include <ntddk.h> 
//#include <ntifs.h> 
//#pragma warning(default: 4005)
//
//NTSYSAPI
//NTSTATUS 
//NTAPI
//NtFsControlFile ( 
//    HANDLE FileHandle,
//    HANDLE Event,                   // optional
//    PIO_APC_ROUTINE ApcRoutine,     // optional
//    PVOID ApcContext,               // optional
//    PIO_STATUS_BLOCK IoStatusBlock, 
//    ULONG FsControlCode,
//    PVOID InputBuffer,              // optional
//    ULONG InputBufferLength,
//    PVOID OutputBuffer,             // optional
//    ULONG OutputBufferLength
//    );
//    
//NTSYSAPI
//NTSTATUS 
//NTAPI
//RtlAdjustPrivilege (
//    ULONG Privilege, 
//    BOOLEAN Enable, 
//    BOOLEAN CurrentThread, 
//    BOOLEAN* Enabled
//    );   
//    
//NTSYSAPI
//NTSTATUS
//NTAPI
//ZwOpenProcessToken (
//    IN HANDLE ProcessHandle,
//    IN ACCESS_MASK DesiredAccess,
//    OUT PHANDLE TokenHandle
//    );
//     
//}// extern "C"
//
//unsigned __int64 get_file_clusters(file_space::file_clusters_t& file_clusters, ::HANDLE file_handle, __int64 bytes_per_cluster, __int64 file_area_offset)
//{
//    unsigned __int64 size = file_clusters.size ();
//    
//    STARTING_VCN_INPUT_BUFFER input_vcn = { 0 };
//    RETRIEVAL_POINTERS_BUFFER rp_buf    = { 0 };
//    
//    //NTFSCONTROLFILE NtFsControlFile = (NTFSCONTROLFILE) ::GetProcAddress (::GetModuleHandleW(L"ntdll.dll"), "NtFsControlFile");
//
//    //if (NULL == NtFsControlFile)
//    //    return 0;
//
//    NT::IO_STATUS_BLOCK  io_status;
//    DWORD                status;
//    
//    while (
//              0 == (status = NT::NtFsControlFile (file_handle, NULL, NULL, 0, &io_status, FSCTL_GET_RETRIEVAL_POINTERS, &input_vcn, sizeof (input_vcn), &rp_buf, sizeof (rp_buf) ) )
//           || STATUS_BUFFER_OVERFLOW == status 
//           || STATUS_PENDING == status
//          ) 
//    {
//        if (STATUS_PENDING == status) 
//        {
//            ::WaitForSingleObject (file_handle, INFINITE); 
//
//            //
//            // Get the status from the status block
//            //
//            if (io_status.Status != STATUS_SUCCESS && io_status.Status != STATUS_BUFFER_OVERFLOW) 
//                break;
//        }
//        
//        input_vcn.StartingVcn = rp_buf.Extents[0].NextVcn;
//        
//        unsigned __int64 cluster_size = rp_buf.Extents[0].NextVcn.QuadPart - rp_buf.StartingVcn.QuadPart;
//        cluster_size *= bytes_per_cluster;
//        
//        unsigned __int64 cluster_offset = rp_buf.Extents[0].Lcn.QuadPart * bytes_per_cluster + file_area_offset;
//
//        if (0 < file_clusters.size ())
//        {
//            file_space::file_cluster_info_t& fci = file_clusters.back ();
//        
//            if ((fci.m_offset + fci.m_size) == cluster_offset)
//                fci.m_size += cluster_size;
//            else
//                file_clusters.push_back (file_space::file_cluster_info_t (cluster_offset, cluster_size));
//        }
//        else
//        {
//            file_clusters.push_back (file_space::file_cluster_info_t (cluster_offset, cluster_size));
//        }
//    } // while
//debug_string ((L"get_file_clusters () [x]: status = %08x, file_clusters size = %u\n", status, file_clusters.size ()));
//
//    return file_clusters.size () - size;
//}
//
//NTSTATUS adjust_privilege (ULONG Privilege, BOOLEAN Enable)
//{
//
//    NTSTATUS status;
//    TOKEN_PRIVILEGES privSet;
//    HANDLE tokenHandle;
////    TOKEN_PRIVILEGES tokenPriv;
//
//    // Open current process token
//    status = NT::ZwOpenProcessToken (NtCurrentProcess(), TOKEN_ALL_ACCESS, &tokenHandle);
//
//    if (!NT_SUCCESS(status))
//        return status;
//
//    // Set up the information about the privilege we are adjusting
//    privSet.PrivilegeCount = 1;
//    privSet.Privileges[0].Luid = NT::RtlConvertUlongToLuid (Privilege);
//    
//    if (Enable)
//        privSet.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
//    else
//        privSet.Privileges[0].Attributes = 0;
//
//    status = NT::NtAdjustPrivilegesToken(tokenHandle,
//                                     FALSE, // don't disable all privileges
//                                     &privSet,
//                                     sizeof(privSet),
//                                     NULL, // old privileges - don't care
//                                     NULL); // returned length
//
//    // Close the process token handle
//    (void) ZwClose(tokenHandle);
//    return status;
//} // adjust_privilege
//
//void adjust_privilege ()
//{
//    BOOLEAN  old_privilege_state = FALSE;
//    NTSTATUS privilege_status    = NT::RtlAdjustPrivilege (SE_MANAGE_VOLUME_PRIVILEGE, TRUE, FALSE, &old_privilege_state);
//}
//
//void validate_file_clusters (::HANDLE file_handle, LARGE_INTEGER file_size)
//{
//    FILE_VALID_DATA_LENGTH_INFORMATION file_length;
//    
//    file_length.ValidDataLength.QuadPart = file_size.QuadPart;
//    
//    NT::IO_STATUS_BLOCK  io_status;
//    
//    NTSTATUS status = NT::NtSetInformationFile (file_handle, &io_status, &file_length, sizeof (FILE_VALID_DATA_LENGTH_INFORMATION), FileValidDataLengthInformation);
//} // validate_file_clusters
//
//} // namespace NT {
//#pragma comment(lib, "ntdll.lib")

namespace file_space {

using commonlib::sguard::scope_guard;
using commonlib::sguard::make_guard;

unsigned __int64 get_file_clusters (const string& file_name, file_clusters_t& file_clusters)
{
    DWORD attributes = ::GetFileAttributes (file_name.c_str ());
    
    if (
           attributes == INVALID_FILE_ATTRIBUTES
        || 0 != (attributes & (FILE_ATTRIBUTE_COMPRESSED | FILE_ATTRIBUTE_ENCRYPTED))
       )
        return 0;
        
    NT::adjust_privilege ();
    
    HANDLE file_handle = 
        ::CreateFile (
            file_name.c_str (),
            FILE_WRITE_DATA | GENERIC_WRITE, // GENERIC_READ, // : FILE_READ_ATTRIBUTES,
            FILE_SHARE_READ|FILE_SHARE_WRITE,
            0,
            OPEN_EXISTING,
            FILE_FLAG_NO_BUFFERING, // use FILE_FLAG_NO_BUFFERING
            0
        );
        
    if (INVALID_HANDLE_VALUE == file_handle)
        return 0;
    scope_guard file_handle_guard = make_guard (file_handle, &::CloseHandle);
    
    char volume_name[MAX_PATH];        
    BOOL result = GetVolumePathName (file_name.c_str (), volume_name, sizeof (volume_name) - sizeof (volume_name[0]));
    
    if (FALSE == result)
        return 0;
        
    DWORD sectors_per_cluster;
    DWORD number_of_free_clusters;
    DWORD total_number_of_clusters;
    NTFS_VOLUME_DATA_BUFFER volume_data;
    
    result = 
        ::GetDiskFreeSpace (
            volume_name, 
            &sectors_per_cluster,
            &volume_data.BytesPerSector,
            &number_of_free_clusters,
            &total_number_of_clusters
        );
        
    volume_data.BytesPerCluster        = volume_data.BytesPerSector * sectors_per_cluster;
    volume_data.NumberSectors.QuadPart = total_number_of_clusters;
    volume_data.NumberSectors.QuadPart *= sectors_per_cluster;
    
    fs_type_t fs_type = get_fs_type (volume_name);
    if (fs_types::unknown == fs_type)
        return 0;
    
    char* last_slash = strrchr (volume_name, '\\');
        
    if (NULL != last_slash)
        *last_slash = '\0';
        
    char full_vol_name[MAX_PATH];
    _snprintf (full_vol_name, sizeof(full_vol_name) - sizeof (full_vol_name[0]), "\\\\.\\%s", volume_name);    
    
    HANDLE volume_handle = 
        ::CreateFile (
            full_vol_name,
            GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            NULL, OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL, NULL
        );
        
    if (INVALID_HANDLE_VALUE == volume_handle)
        return 0;
    scope_guard volume_handle_guard = make_guard (volume_handle, &::CloseHandle);    
    
    
    __int64 file_area_offset = 0;
    switch (fs_type)
    {
        case fs_types::fat:
            file_area_offset = get_fat_offsets (volume_handle);
            break;
        case fs_types::fat32:
            file_area_offset = get_fat32_offsets (volume_handle);
            break;
    }
    
    if (0 != file_area_offset)
        return 0;
    
    ::LARGE_INTEGER file_size = { 0 };
    DWORD             high_part;
    
    file_size.LowPart  = ::GetFileSize (file_handle, &high_part);
    file_size.HighPart = high_part;
    
    NT::validate_file_clusters (file_handle, file_size);
    
    return NT::get_file_clusters (file_clusters, file_handle, volume_data.BytesPerCluster, file_area_offset);
    
    //unsigned __int64 a = get_file_clusters (file_clusters, file_handle, volume_data.BytesPerCluster, file_area_offset);
    //
    //file_clusters.clear ();
    //
    //unsigned __int64 a1 = NT::get_file_clusters1 (file_clusters, file_handle, volume_data.BytesPerCluster, file_area_offset);
    //
    //return a;
} // get_file_clusters

unsigned __int64 get_file_clusters (file_clusters_t& file_clusters, HANDLE file_handle, __int64 bytes_per_cluster, __int64 file_area_offset)
{
    unsigned __int64 size = file_clusters.size ();
    
    STARTING_VCN_INPUT_BUFFER input_vcn = { 0 };
    RETRIEVAL_POINTERS_BUFFER rp_buf    = { 0 };
    
    DWORD dwBytesReturned;
    DWORD error;
debug_string ((L"get_file_clusters () [0]: file_handle = %08x\n", file_handle));
    
    do
    {
        dwBytesReturned = 0;
        
        BOOL result = 
            ::DeviceIoControl (
                file_handle,
                FSCTL_GET_RETRIEVAL_POINTERS,
                &input_vcn,
                sizeof (STARTING_VCN_INPUT_BUFFER),
                &rp_buf,
                sizeof (RETRIEVAL_POINTERS_BUFFER),
                &dwBytesReturned,
                NULL
            );

        error = ::GetLastError ();
        
debug_string ((L"get_file_clusters () [1]: result = %08x, error = %08x\n", result, error));
        
        switch (error)
        {
            case ERROR_HANDLE_EOF:
                //
                // UNDOCUMENTED: this indicates, when parsing the extents
                // one record at a time, that there are no more records.
                // Data returned is invalid.
                //
                break;
            
            //case ERROR_FILE_NOT_FOUND: ///?????
            case ERROR_MORE_DATA:
                input_vcn.StartingVcn = rp_buf.Extents[0].NextVcn;
                //
                // fall through
                //
            case NO_ERROR:
                //
                // this has to be scaled by the cluster factor and offset by
                // the volume extent starting offset, and everything normalized
                // to sectors.
                //
                //__int64 
debug_string ((L"get_file_clusters () [2]:\n"));
                unsigned __int64 cluster_size = rp_buf.Extents[0].NextVcn.QuadPart - rp_buf.StartingVcn.QuadPart;
                cluster_size *= bytes_per_cluster;
                
                unsigned __int64 cluster_offset = rp_buf.Extents[0].Lcn.QuadPart * bytes_per_cluster + file_area_offset;

                if (0 < file_clusters.size ())
                {
                    file_cluster_info_t& fci = file_clusters.back ();
                
                    if ((fci.m_offset + fci.m_size) == cluster_offset)
                        fci.m_size += cluster_size;
                    else
                        file_clusters.push_back (file_cluster_info_t (cluster_offset, cluster_size));
                }
                else
                {
                    file_clusters.push_back (file_cluster_info_t (cluster_offset, cluster_size));
                }
debug_string ((L"get_file_clusters () [3]\n"));
                break;
        }
    }
    while (ERROR_MORE_DATA == error || NO_ERROR == error);

debug_string ((L"get_file_clusters () [x]: file_clusters size = %u\n", file_clusters.size ()));
    return file_clusters.size () - size;
} // get_file_clusters

fs_type_t get_fs_type (const string& volume_name)
{
    fs_type_t fs_type = fs_types::unknown;
    
    char  file_system_name[MAX_PATH + 1];
    DWORD max_name_length;
    DWORD file_system_flags;
    
    BOOL  result =  
        GetVolumeInformation(
            volume_name.c_str (),
            NULL, 0,    // don't care about volume name
            NULL,
            &max_name_length,
            &file_system_flags,
            file_system_name,
            sizeof(file_system_name) - sizeof (file_system_name[0])
        );
        
    if (FALSE == result)
        return fs_type;
        
    if (0 == _stricmp(file_system_name, "FAT")) 
    {
        fs_type = fs_types::fat;
    } 
    else if (0 == _stricmp(file_system_name, "FAT32")) 
    {
        fs_type = fs_types::fat32;
    } 
    else if (0 == _stricmp (file_system_name, "NTFS")) 
    {
        fs_type = fs_types::ntfs;
    } 
    
    return fs_type;
} // get_fs_type

__int64 get_fat32_offsets (HANDLE volume_handle)
{
    __int64 result = -1;
    
    LARGE_INTEGER offset;
    offset.QuadPart = 0;
    
    if (FALSE == ::SetFilePointerEx (volume_handle, offset, NULL, FILE_BEGIN))
        return result;

    FAT32_BOOT_SECTOR bootSector;
    DWORD bytesRead = 0;
    
    if (FALSE == ::ReadFile (volume_handle, &bootSector, sizeof(bootSector), &bytesRead, NULL))
        return result;
        
    Fat32Bpb bpb (bootSector.bpb.ondiskBpb);
    
    result = bpb.ReservedSectors + (bpb.NumberOfFats * bpb.BigSectorsPerFat);
    result = result + ((bpb.RootEntries * 32) / 512);
    
    if ((bpb.RootEntries * 32) % 512)
        ++result;
        
    result *= bpb.BytesPerSector; 

    return result;
} // get_fat32_offsets

__int64 get_fat_offsets (HANDLE volume_handle)
{
    __int64 result = -1;
    
    LARGE_INTEGER offset;
    offset.QuadPart = 0;
    
    if (FALSE == ::SetFilePointerEx (volume_handle, offset, NULL, FILE_BEGIN))
        return result;

    FAT_BOOT_SECTOR bootSector;
    DWORD bytesRead = 0;
    
    if (FALSE == ::ReadFile (volume_handle, &bootSector, sizeof(bootSector), &bytesRead, NULL))
        return result;
        
    FatBpb bpb (bootSector.bpb.ondiskBpb);
    
    result = bpb.ReservedSectors + (bpb.NumberOfFats * bpb.SectorsPerFat);
    result = result + ((bpb.RootEntries * 32) / 512);
    
    if ((bpb.RootEntries * 32) % 512)
        ++result;
        
    result *= bpb.BytesPerSector; 

    return result;
} // get_fat_offsets

} // namespace file_space

