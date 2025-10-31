
#ifndef _km_undoabledisk_license_h_
 #define _km_undoabledisk_license_h_

namespace license {

bool 
    is_license_valid (
        unsigned char* license, 
        size_t license_length, 
        unsigned char* disk_id, 
        size_t disk_id_length
    );

} // namespace license {

#endif // _km_undoabledisk_license_h_