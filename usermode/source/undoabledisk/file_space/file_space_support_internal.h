
#ifndef _um_undoabledisk_file_space_internal_h_
 #define _um_undoabledisk_file_space_internal_h_

#include <windows.h>
#include <winioctl.h>

#include "../commonlib/commondefs.h"

#include "../../../../kernelmode/source/undoabledisk/file_space/file_space_internal.h"
 
namespace file_space {

unsigned __int64 get_file_clusters (file_clusters_t& file_clusters, HANDLE file_handle, __int64 bytes_per_cluster, __int64 file_area_offset);
fs_type_t        get_fs_type (const string& volume_name);

} // namespace file_space

#endif // _um_undoabledisk_file_space_internal_h_
