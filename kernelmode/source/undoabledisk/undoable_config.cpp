
#include "undoable_config.h"

namespace config {

size_t get_user_id_byte_array (const std::wstring& user_id, unsigned __int64 last_write_time, ptr_to_byte_array& result_array)
{
    string user_id_a;
    kclass::wstring2string (user_id_a, user_id);

    if (0 >= user_id_a.size ())
        return 0;

    size_t array_size = user_id_a.size () + 20 * sizeof (char); //"-{55aa55aa55aa55aa}"
    
    result_array = ptr_to_byte_array (new byte [array_size]);
    if (NULL == result_array.get ())
        return 0;
    
    result_array.get () [0] = '\0';
    
    int result_size;
    if (0 > (result_size = sprintf ((char*) result_array.get (), "%s-{%016I64x}", user_id_a.c_str (), last_write_time)))
        return 0;
    
    return result_size;
} // get_user_id_byte_array

} // namespace config {
    

