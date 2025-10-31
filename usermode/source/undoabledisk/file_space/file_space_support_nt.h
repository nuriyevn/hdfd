
#ifndef _um_undoabledisk_file_space_nt_h_
 #define _um_undoabledisk_file_space_nt_h_
 
#include "../../../../kernelmode/source/undoabledisk/file_space/file_space.h"

namespace NT {

unsigned __int64 get_file_clusters (file_space::file_clusters_t& file_clusters, ::HANDLE file_handle, __int64 bytes_per_cluster, __int64 file_area_offset);
void             adjust_privilege ();
void             validate_file_clusters (::HANDLE file_handle, ::LARGE_INTEGER file_size);

} // namespace NT

#endif // _um_undoabledisk_file_space_nt_h_
