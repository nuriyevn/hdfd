
#ifndef _kernel_crypto_crypto_h_
 #define _kernel_crypto_crypto_h_

#include <kclass/kbase.h>

#include <string>
#include <tomcrypt.h>

namespace kernel {
namespace crypto {

typedef std::wstring                    wstring;
typedef ::rsa_key                       key;
typedef s_ptr<key>                      ptr_to_key;

enum key_type
{
    private_key,
    public_key
};

ptr_to_key          import_key (const unsigned char* buffer, const unsigned long bufferLen, size_t& keyLength);
ptr_to_key          import_key (const ptr_to_byte_array& buffer, const unsigned long bufferLen, size_t& keyLength);
ptr_to_byte_array   export_key (ptr_to_key& key, key_type type, size_t& output_buffer_length);

ptr_to_key          make_key (size_t keyLength);
void                free_key (ptr_to_key& key);

ptr_to_byte_array   encrypt_data (const unsigned char* input_buffer, size_t input_buffer_length, size_t& output_buffer_length, ptr_to_key& key);
ptr_to_byte_array   encrypt_data (const ptr_to_byte_array& input_buffer, size_t input_buffer_length, size_t& output_buffer_length, ptr_to_key& key);

ptr_to_byte_array   decrypt_data (const unsigned char* input_buffer, size_t input_buffer_length, size_t& output_buffer_length, ptr_to_key& key);
ptr_to_byte_array   decrypt_data (const ptr_to_byte_array& input_buffer, size_t input_buffer_length, size_t& output_buffer_length, ptr_to_key& key);


ptr_to_byte_array   sign_data (const unsigned char* input_buffer, size_t input_buffer_length, size_t& output_buffer_length, ptr_to_key& key);
ptr_to_byte_array   sign_data (const ptr_to_byte_array& input_buffer, size_t input_buffer_length, size_t& output_buffer_length, ptr_to_key& key);

bool                verify_data (const unsigned char* input_buffer, size_t input_buffer_length, const unsigned char* input_hash, size_t input_hash_length, ptr_to_key& key);
bool                verify_data (const ptr_to_byte_array& input_buffer, size_t input_buffer_length, const ptr_to_byte_array& input_hash, size_t input_hash_length, ptr_to_key& key);

ptr_to_byte_array   get_md5_hash (const unsigned char* input_buffer, size_t input_buffer_length, size_t& output_buffer_length);
ptr_to_byte_array   get_md5_hash (const ptr_to_byte_array& input_buffer, size_t input_buffer_length, size_t& output_buffer_length);
} // namespace crypto {
} // namespace kernel {

#endif // _kernel_crypto_crypto_h_