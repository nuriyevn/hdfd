
#include "../commonlib/nt_native_support.h"
#include "file_space_support_nt.h"

namespace NT {

unsigned __int64 get_file_clusters (file_space::file_clusters_t& file_clusters, ::HANDLE file_handle, __int64 bytes_per_cluster, __int64 file_area_offset)
{
    unsigned __int64 size = file_clusters.size ();
    
    STARTING_VCN_INPUT_BUFFER input_vcn = { 0 };
    RETRIEVAL_POINTERS_BUFFER rp_buf    = { 0 };
    
    //NTFSCONTROLFILE NtFsControlFile = (NTFSCONTROLFILE) ::GetProcAddress (::GetModuleHandleW(L"ntdll.dll"), "NtFsControlFile");

    //if (NULL == NtFsControlFile)
    //    return 0;

    IO_STATUS_BLOCK  io_status;
    ULONG            status;
    
    while (
              0 == (status = ::NtFsControlFile (file_handle, NULL, NULL, 0, &io_status, FSCTL_GET_RETRIEVAL_POINTERS, &input_vcn, sizeof (input_vcn), &rp_buf, sizeof (rp_buf) ) )
           || STATUS_BUFFER_OVERFLOW == status 
           || STATUS_PENDING == status
          ) 
    {
        if (STATUS_PENDING == status) 
        {
            NtWaitForSingleObject (file_handle, TRUE, NULL); 

            //
            // Get the status from the status block
            //
            if (io_status.Status != STATUS_SUCCESS && io_status.Status != STATUS_BUFFER_OVERFLOW) 
                break;
        }
        
        input_vcn.StartingVcn = rp_buf.Extents[0].NextVcn;
        
        unsigned __int64 cluster_size = rp_buf.Extents[0].NextVcn.QuadPart - rp_buf.StartingVcn.QuadPart;
        cluster_size *= bytes_per_cluster;
        
        unsigned __int64 cluster_offset = rp_buf.Extents[0].Lcn.QuadPart * bytes_per_cluster + file_area_offset;

        if (0 < file_clusters.size ())
        {
            file_space::file_cluster_info_t& fci = file_clusters.back ();
        
            if ((fci.m_offset + fci.m_size) == cluster_offset)
                fci.m_size += cluster_size;
            else
                file_clusters.push_back (file_space::file_cluster_info_t (cluster_offset, cluster_size));
        }
        else
        {
            file_clusters.push_back (file_space::file_cluster_info_t (cluster_offset, cluster_size));
        }
    } // while
//debug_string ((L"get_file_clusters () [x]: status = %08x, file_clusters size = %u\n", status, file_clusters.size ()));

    return file_clusters.size () - size;
}

void adjust_privilege ()
{
    BOOLEAN  old_privilege_state = FALSE;
    NTSTATUS privilege_status    = RtlAdjustPrivilege (SE_MANAGE_VOLUME_PRIVILEGE, TRUE, FALSE, &old_privilege_state);
}

void validate_file_clusters (::HANDLE file_handle, ::LARGE_INTEGER file_size)
{
    FILE_VALID_DATA_LENGTH_INFORMATION file_length;
    
    file_length.ValidDataLength.QuadPart = file_size.QuadPart;
    
    IO_STATUS_BLOCK  io_status;
    
    NTSTATUS status = NtSetInformationFile (file_handle, &io_status, &file_length, sizeof (FILE_VALID_DATA_LENGTH_INFORMATION), FileValidDataLengthInformation);
} // validate_file_clusters

} // namespace NT {

