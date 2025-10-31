
#ifndef _um_undoabledisk_file_space_h_
 #define _um_undoabledisk_file_space_h_
 
#include <string>

#include "../../../../kernelmode/source/undoabledisk/file_space/file_space.h"

namespace file_space {

typedef std::wstring  wstring;
typedef std::string   string;

unsigned __int64 get_file_clusters (const string& file_name, file_clusters_t& file_clusters);

} // namespace file_space

#endif // _um_undoabledisk_file_space_h_
