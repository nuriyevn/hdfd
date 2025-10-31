
#ifndef _km_undoabledisk_file_space__support_h_
 #define _km_undoabledisk_file_space__support_h_
 
#include <string>

#include "file_space.h"

namespace file_space {

unsigned __int64 
    get_file_clusters (
        const std::wstring& volume_name, 
        const std::wstring& file_name, 
        file_clusters_t& file_clusters
    );

} // namespace file_space

#endif // _km_undoabledisk_file_space__support_h_
