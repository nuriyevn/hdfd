
#include <kclass/kbase.h>
#include <kclass/kutils.h>
#include <kclass/klogging.h>

#include "file_space_support.h"
#include "file_space_internal.h"
#include "../volumesupport.h"

namespace file_space {

unsigned __int64 
    get_file_clusters (
        const std::wstring& volume_name, 
        const std::wstring& file_name, 
        file_clusters_t&    file_clusters
    )
{
    KFile           file;
    NTSTATUS        status;
    IO_STATUS_BLOCK io_status;
    
    status = 
        file.create (
            file_name.c_str (), 
            NULL, 
            FILE_READ_ACCESS, 
            OBJ_CASE_INSENSITIVE, 
            FILE_ATTRIBUTE_NORMAL, 
            FILE_SHARE_READ | FILE_SHARE_WRITE, // sharing
            FILE_OPEN,
            FILE_SYNCHRONOUS_IO_NONALERT,
            NULL
        );
    kassert (STATUS_SUCCESS == status);
    if (STATUS_SUCCESS == status)
    {
        if (NULL != KLogger::Instance ().get ())
            KLogger::Instance ()->log (Severe, 0, L"file_space::get_file_clusters () - SUCCESS file creation");
    }
    else
    {
        if (NULL != KLogger::Instance ().get ())
            KLogger::Instance ()->log (Severe, 0, L"file_space::get_file_clusters (): - ERROR file creation: %08x", status);
        return 0;
    }
    
    FILE_ATTRIBUTE_TAG_INFORMATION file_attr = { 0 };
    
    status = 
        ZwQueryInformationFile (
            file.handle (),
            &io_status,
            &file_attr,
            sizeof (file_attr),
            FileAttributeTagInformation
        );
    if (
        STATUS_SUCCESS != status 
        || 0 != (file_attr.FileAttributes & (FILE_ATTRIBUTE_COMPRESSED | FILE_ATTRIBUTE_ENCRYPTED))
       )
    {
        if (NULL != KLogger::Instance ().get ())
            KLogger::Instance ()->log (Severe, 0, L"file_space::get_file_clusters (): - ERROR get file attr: %08x", status);
        return 0;
    }
    
    __int64 fs_offset;
    __int64 sectors_per_cluster;
    __int64 bytes_per_sector;

    if (false == volume_support::get_file_area_info (volume_name, fs_offset, sectors_per_cluster, bytes_per_sector))
    {
        if (NULL != KLogger::Instance ().get ())
            KLogger::Instance ()->log (Severe, 0, L"file_space::get_file_clusters (): - fs offset error");
        return 0;
    }
    
    __int64   bytes_per_cluster   = bytes_per_sector * sectors_per_cluster;
    size_t    size                = file_clusters.size ();

    STARTING_VCN_INPUT_BUFFER input_vcn = { 0 };
    RETRIEVAL_POINTERS_BUFFER rp_buf    = { 0 };
    
    while (
              0 == (status = ::ZwFsControlFile (file.handle (), NULL, NULL, 0, &io_status, FSCTL_GET_RETRIEVAL_POINTERS, &input_vcn, sizeof (input_vcn), &rp_buf, sizeof (rp_buf) ) )
           || STATUS_BUFFER_OVERFLOW == status 
           || STATUS_PENDING == status
          ) 
    {
        if (STATUS_PENDING == status) 
        {
            ZwWaitForSingleObject (file.handle (), TRUE, NULL); 

            //
            // Get the status from the status block
            //
            if (io_status.Status != STATUS_SUCCESS && io_status.Status != STATUS_BUFFER_OVERFLOW) 
                break;
        }
        
        input_vcn.StartingVcn = rp_buf.Extents[0].NextVcn;
        
        unsigned __int64 cluster_size = rp_buf.Extents[0].NextVcn.QuadPart - rp_buf.StartingVcn.QuadPart;
        cluster_size *= bytes_per_cluster;
        
        unsigned __int64 cluster_offset = rp_buf.Extents[0].Lcn.QuadPart * bytes_per_cluster + fs_offset;

        if (NULL != KLogger::Instance ().get ())
            KLogger::Instance ()->log (Severe, 0, L"file_space::get_file_clusters (): clust_offset = %I64d, clust_size = %I64d", cluster_offset, cluster_size);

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

    file.close ();
    
    if (NULL != KLogger::Instance ().get ())
        KLogger::Instance ()->log (Severe, 0, L"file_space::get_file_clusters (): file_clusters.size () = %u", file_clusters.size ());
        
    return file_clusters.size () - size;
} // get_file_clusters

} // namespace file_space {