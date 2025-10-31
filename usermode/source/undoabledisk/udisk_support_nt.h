
#ifndef _um_undoabledisk_support_nt_h_
 #define _um_undoabledisk_support_nt_h_
 
namespace udisk { 
namespace NT {

void            adjust_privilege ();
::HANDLE        open_disk (const wchar_t* disk_name);

bool            get_disk_id_by_storage_property (::HANDLE disk_handle, unsigned char* buffer, size_t& buffer_length);
void            get_storage_property_info (unsigned char* buffer, char*& serial_number, char*& product_revision, char*& product_id);
bool            is_storage_property_serial_number_valid (unsigned char* buffer);

bool            get_disk_id_by_smart (::HANDLE disk_handle, unsigned char* buffer, size_t& buffer_length);
void            get_smart_info (unsigned char*  buffer, char*& serial_number, char*& product_revision, char*& product_id, size_t& serial_number_length, size_t& product_revision_length, size_t& product_id_length);
    
} // namespace NT
} // namespace udisk { 

#endif // _um_undoabledisk_support_nt_h_
