
#include "crypto.h"

namespace kernel {
namespace crypto {

typedef ltc_prng_descriptor             prng_descriptor;
typedef ltc_hash_descriptor             hash_descriptor;
typedef s_ptr<prng_state>               ptr_to_prng_state;
typedef s_ptr<hash_state>               ptr_to_hash_state;

using kclass::sguard::scope_guard;
using kclass::sguard::make_guard;

#define CRYPT_LPARAM      "kernel::crypto"
#define CRYPT_LPARAM_SIZE (sizeof (CRYPT_LPARAM) - 1)

ptr_to_key import_key (const unsigned char* buffer, const unsigned long bufferLen, size_t& keyLength)
{
    ptr_to_key key (new key ());
    
    if (NULL == key.get () || NULL == buffer || CRYPT_OK != rsa_import (buffer, bufferLen, key.get ()))
        return ptr_to_key ();
    //
    // import key from buffer end
    //  

    keyLength = ::mp_count_bits (&key->N) / 8;

    return key;
} // import_key

ptr_to_key import_key (const ptr_to_byte_array& buffer, const unsigned long bufferLen, size_t& keyLength)
{
    return import_key (buffer.get (), bufferLen, keyLength);
} // import_key

ptr_to_byte_array export_key (ptr_to_key& key, key_type type, size_t& output_buffer_length)
{
    ptr_to_byte_array buffer;
    
    int pk_type = PK_PRIVATE;
  
    if (public_key == type)
        pk_type = PK_PUBLIC;
        
    unsigned long   bufLen = ::mp_unsigned_bin_size (&(key->N));
    int             res;

    do
    {
        buffer = ptr_to_byte_array (new byte [bufLen]);
        if (NULL == buffer.get ())
            return ptr_to_byte_array ();

        unsigned long len = bufLen;
        res = ::rsa_export (buffer.get (), &len, pk_type, key.get ());
        if (CRYPT_BUFFER_OVERFLOW == res)
            bufLen = bufLen * 2;
        else
            bufLen = len;
    }
    while (CRYPT_BUFFER_OVERFLOW == res);    
    
    if (CRYPT_OK != res)
        return ptr_to_byte_array ();
        
    output_buffer_length = bufLen;
    return buffer;
} // export_key

ptr_to_key make_key (size_t keyLength)
{
    int        prng_idx = -1;
    int        hash_idx = -1;

    if (-1 == (prng_idx = register_prng (&sprng_desc)))
        return ptr_to_key ();

    scope_guard hprng = make_guard (&sprng_desc, &::unregister_prng);
    static_cast<void> (hprng); // disable C4189 warning

    if (-1 == (hash_idx = ::register_hash (&sha1_desc)))
        return ptr_to_key ();

    scope_guard hhash = make_guard (&sha1_desc, &::unregister_hash);
    static_cast<void> (hhash); // disable C4189 warning

    ptr_to_prng_state sprng_prng (new prng_state ());
    if (NULL == sprng_prng.get ())
        return ptr_to_key ();
        
    ptr_to_key key (new key ());
    if (NULL == key.get ())
        return ptr_to_key ();

    if (CRYPT_OK != ::rsa_make_key (sprng_prng.get (), prng_idx, static_cast <int> (keyLength)/8, 65537, key.get ()))
        return ptr_to_key ();

    scope_guard hey_guard = make_guard (key.get (), &::rsa_free);

    if (keyLength != static_cast <size_t> (mp_count_bits (&key->N)))
        return ptr_to_key ();

    hey_guard.release ();

    return key;  
} // make_key

void free_key (ptr_to_key& key)
{
    ::rsa_free (key.get ());
} // free_key

ptr_to_byte_array encrypt_data (const unsigned char* input_buffer, size_t input_buffer_length, size_t& output_buffer_length, ptr_to_key& key)
{
DbgPrintMain(("\ncrypto::encrypt_data (): IoGetRemainingStackSize() = %u\n", IoGetRemainingStackSize ()));
    kassert (NULL != input_buffer && 0 < input_buffer_length);
    if (NULL == input_buffer || 0 >= input_buffer_length)
        return ptr_to_byte_array ();
    
    size_t key_length = ::mp_count_bits (&key->N) / 8;
    kassert (0 < key_length);
    if (0 >= key_length)
        return ptr_to_byte_array ();
        
    ptr_to_byte_array output_buffer;
    
    //
    // register some params
    //  
    int        prng_idx = -1;
    int        hash_idx = -1;

    if (-1 == (prng_idx = ::register_prng (&sprng_desc)))
    {
DbgPrintMain(("\ncrypto::encrypt_data (): register_prng ERROR\n"));    
        return ptr_to_byte_array ();
    }    

    scope_guard hprng = make_guard (&sprng_desc, &::unregister_prng);
    static_cast<void> (hprng); // disable C4189 warning

    if (-1 == (hash_idx = ::register_hash (&sha1_desc)))
    {
DbgPrintMain(("\ncrypto::encrypt_data (): register_hash ERROR\n"));
        return ptr_to_byte_array ();
    }    

    scope_guard hhash = make_guard (&sha1_desc, &::unregister_hash); 
    static_cast<void> (hhash); // disable C4189 warning
    
    unsigned long   buf_len = ::mp_unsigned_bin_size (&(key->N));
    int             res;

//    __asm { int 3h }
    
    do
    {
        output_buffer = ptr_to_byte_array (new byte [buf_len]);
        kassert (NULL != output_buffer.get ());
        if (NULL == output_buffer.get ())
            return ptr_to_byte_array ();

        unsigned long len = buf_len;
        res = 
            ::rsa_encrypt_key (
                input_buffer, static_cast<unsigned long> (input_buffer_length), 
                output_buffer.get (), &len, 
                reinterpret_cast<byte*> (CRYPT_LPARAM), CRYPT_LPARAM_SIZE,
                NULL, prng_idx, hash_idx,
                key.get ()
            );
DbgPrintMain(("\ncrypto::encrypt_data (): rsa_encrypt_key result = %u, buf_len = %u\n", res, buf_len));
        if (CRYPT_BUFFER_OVERFLOW == res)
            buf_len = buf_len * 2;
        else
            buf_len = len;
    }
    while (CRYPT_BUFFER_OVERFLOW == res);    
    
    if (CRYPT_OK != res)
        return ptr_to_byte_array ();
        
    output_buffer_length = buf_len;
    return output_buffer;
} // encrypt_data

ptr_to_byte_array encrypt_data (const ptr_to_byte_array& input_buffer, size_t input_buffer_length, size_t& output_buffer_length, ptr_to_key& key)
{
    return encrypt_data (input_buffer.get (), input_buffer_length, output_buffer_length, key);
} // encrypt_data


ptr_to_byte_array decrypt_data (const unsigned char* input_buffer, size_t input_buffer_length, size_t& output_buffer_length, ptr_to_key& key)
{
DbgPrintMain(("\ncrypto::decrypt_data (): IoGetRemainingStackSize() = %u\n", IoGetRemainingStackSize ()));

    kassert (NULL != input_buffer && 0 < input_buffer_length);
    if (NULL == input_buffer || 0 >= input_buffer_length)
        return ptr_to_byte_array ();
    
    size_t key_length = ::mp_count_bits (&key->N) / 8;
    kassert (0 < key_length);
    if (0 >= key_length)
        return ptr_to_byte_array ();
        
    ptr_to_byte_array output_buffer;
    
    //
    // register some params
    //  
    int        prng_idx = -1;
    int        hash_idx = -1;

    if (-1 == (prng_idx = ::register_prng (&sprng_desc)))
    {
DbgPrintMain(("\ncrypto::decrypt_data (): register_prng ERROR\n"));    
        return ptr_to_byte_array ();
    }

    scope_guard hprng = make_guard (&sprng_desc, &::unregister_prng);
    static_cast<void> (hprng); // disable C4189 warning

    if (-1 == (hash_idx = register_hash (&sha1_desc)))
    {
DbgPrintMain(("\ncrypto::decrypt_data (): register_hash ERROR\n"));        
        return ptr_to_byte_array ();
    }    

    scope_guard hhash = make_guard (&sha1_desc, &::unregister_hash);   
    static_cast<void> (hhash); // disable C4189 warning 
    
    unsigned long   buf_len     = ::mp_unsigned_bin_size (&(key->N));
    int             res         = -1;
    int             decrypt_res = -1;

    do
    {
        output_buffer = ptr_to_byte_array (new byte [buf_len]);
        if (NULL == output_buffer.get ())
            return ptr_to_byte_array ();

        unsigned long len = buf_len;
        res = 
            ::rsa_decrypt_key (
                input_buffer, static_cast<unsigned long> (input_buffer_length), 
                output_buffer.get (), &len, 
                reinterpret_cast<byte*> (CRYPT_LPARAM), CRYPT_LPARAM_SIZE,
                /*prng_idx, */hash_idx,
                &decrypt_res,
                key.get ()
            );
DbgPrintMain(("\ncrypto::decrypt_data (): rsa_decrypt_key result = %u, buf_len = %u\n", res, buf_len));            
        if (CRYPT_BUFFER_OVERFLOW == res)
            buf_len = buf_len * 2;
        else
            buf_len = len;
    }
    while (CRYPT_BUFFER_OVERFLOW == res);    
    
    if (CRYPT_OK != res || 1 != decrypt_res)
        return ptr_to_byte_array ();
        
    output_buffer_length = buf_len;
    return output_buffer;
} // decryption_data

ptr_to_byte_array decrypt_data (const ptr_to_byte_array& input_buffer, size_t input_buffer_length, size_t& output_buffer_length, ptr_to_key& key)
{
    return decrypt_data (input_buffer.get (), input_buffer_length, output_buffer_length, key);
} // decrypt_data

ptr_to_byte_array sign_data (const unsigned char* input_buffer, size_t input_buffer_length, size_t& output_buffer_length, ptr_to_key& key)
{
DbgPrintMain(("\ncrypto::sign_data (): IoGetRemainingStackSize() = %u\n", IoGetRemainingStackSize ()));
    kassert (NULL != input_buffer && 0 < input_buffer_length);
    if (NULL == input_buffer || 0 >= input_buffer_length)
        return ptr_to_byte_array ();
    
    size_t key_length = ::mp_count_bits (&key->N) / 8;
    kassert (0 < key_length);
    if (0 >= key_length)
        return ptr_to_byte_array ();
        
    ptr_to_byte_array output_buffer;
    
    //
    // register some params
    //  
    int        prng_idx = -1;
    int        hash_idx = -1;

    if (-1 == (prng_idx = ::register_prng (&sprng_desc)))
    {
DbgPrintMain(("\ncrypto::sign_data (): register_prng ERROR\n"));    
        return ptr_to_byte_array ();
    }    

    scope_guard hprng = make_guard (&sprng_desc, &::unregister_prng);
    static_cast<void> (hprng); // disable C4189 warning

    if (-1 == (hash_idx = ::register_hash (&sha1_desc)))
    {
DbgPrintMain(("\ncrypto::sign_data (): register_hash ERROR\n"));
        return ptr_to_byte_array ();
    }    

    scope_guard hhash = make_guard (&sha1_desc, &::unregister_hash);
    static_cast<void> (hhash); // disable C4189 warning  
    
    unsigned long   buf_len = ::mp_unsigned_bin_size (&(key->N));
    int             res;

//    __asm { int 3h }
    
    do
    {
        output_buffer = ptr_to_byte_array (new byte [buf_len]);
        kassert (NULL != output_buffer.get ());
        if (NULL == output_buffer.get ())
            return ptr_to_byte_array ();

//        prng_state    sprng_prng;
        unsigned long len = buf_len;
        res = 
            ::rsa_sign_hash (
                input_buffer, static_cast<unsigned long> (input_buffer_length), 
                output_buffer.get (), &len, 
                NULL/*&sprng_prng*/, prng_idx, hash_idx,
                CRYPT_LPARAM_SIZE, 
                key.get ()
            );
DbgPrintMain(("\ncrypto::sign_data (): rsa_sign_hash result = %u, buf_len = %u\n", res, buf_len));
        if (CRYPT_BUFFER_OVERFLOW == res)
            buf_len = buf_len * 2;
        else
            buf_len = len;
    }
    while (CRYPT_BUFFER_OVERFLOW == res);    
    
    if (CRYPT_OK != res)
        return ptr_to_byte_array ();
        
    output_buffer_length = buf_len;
    return output_buffer;
} // sign_data

ptr_to_byte_array sign_data (const ptr_to_byte_array& input_buffer, size_t input_buffer_length, size_t& output_buffer_length, ptr_to_key& key)
{
    return sign_data (input_buffer.get (), input_buffer_length, output_buffer_length, key);
} // sign_data

bool verify_data (const unsigned char* input_buffer, size_t input_buffer_length, const unsigned char* input_hash, size_t input_hash_length, ptr_to_key& key)
{
DbgPrintMain(("\ncrypto::verify_data (): IoGetRemainingStackSize() = %u\n", IoGetRemainingStackSize ()));
    kassert (NULL != input_buffer && 0 < input_buffer_length);
    if (NULL == input_buffer || 0 >= input_buffer_length)
        return false;
    
    kassert (NULL != input_hash && 0 < input_hash_length);
    if (NULL == input_hash || 0 >= input_hash_length)
        return false;    
    
    size_t key_length = ::mp_count_bits (&key->N) / 8;
    kassert (0 < key_length);
    if (0 >= key_length)
        return false;
        
    //
    // register some params
    //  
    int        prng_idx = -1;
    int        hash_idx = -1;

    if (-1 == (prng_idx = ::register_prng (&sprng_desc)))
    {
DbgPrintMain(("\ncrypto::verify_data (): register_prng ERROR\n"));    
        return false;
    }    

    scope_guard hprng = make_guard (&sprng_desc, &::unregister_prng);
    static_cast<void> (hprng); // disable C4189 warning

    if (-1 == (hash_idx = ::register_hash (&sha1_desc)))
    {
DbgPrintMain(("\ncrypto::verify_data (): register_hash ERROR\n"));
        return false;
    }    

    scope_guard hhash = make_guard (&sha1_desc, &::unregister_hash);
    static_cast<void> (hhash); // disable C4189 warning 
    
    //unsigned long   buf_len = ::mp_unsigned_bin_size (&(key->N));
    int             stat    = 0;
    int             res;
   
    res = 
        ::rsa_verify_hash (
            input_hash, static_cast<unsigned long> (input_hash_length),
            input_buffer, static_cast<unsigned long> (input_buffer_length),
            hash_idx, CRYPT_LPARAM_SIZE, &stat,
            key.get ()
        );

DbgPrintMain(("\ncrypto::verify_data (): rsa_verify_hash result = %u, salt_len = %u\n", stat, CRYPT_LPARAM_SIZE));
        
    if (CRYPT_OK != res || 1 != stat) // stat = 1 if hash verify is OK    
        return false;
   
    return true;
} // verify_data

bool verify_data (const ptr_to_byte_array& input_buffer, size_t input_buffer_length, const ptr_to_byte_array& input_hash, size_t input_hash_length, ptr_to_key& key)
{
    return verify_data (input_buffer.get (), input_buffer_length, input_hash.get (), input_hash_length, key);
} // verify_data 

ptr_to_byte_array get_md5_hash (const unsigned char* input_buffer, size_t input_buffer_length, size_t& output_buffer_length)
{
    output_buffer_length = 0;
    
    kassert (NULL != input_buffer && 0 < input_buffer_length);
    if (NULL == input_buffer || 0 >= input_buffer_length)
        return ptr_to_byte_array ();
    
    ptr_to_hash_state md_hash_state (new hash_state ());
    if (NULL == md_hash_state.get ())
        return ptr_to_byte_array ();
        
    ptr_to_byte_array output_buffer (new byte [16]);
    kassert (NULL != output_buffer.get ());
    if (NULL == output_buffer.get ())
        return ptr_to_byte_array ();    
        
    int res = ::md5_init (md_hash_state.get ());    
    if (CRYPT_OK != res)
    {
DbgPrintMain(("\ncrypto::get_md5_hash ():  ERROR md5_init = %u\n", res));
        return ptr_to_byte_array ();
    }
    
    res = ::md5_process (md_hash_state.get (), input_buffer, static_cast<unsigned long> (input_buffer_length));
    if (CRYPT_OK != res)
    {
DbgPrintMain(("\ncrypto::get_md5_hash ():  ERROR md5_process = %u\n", res));
        return ptr_to_byte_array ();
    }
    
    res = ::md5_done (md_hash_state.get (), output_buffer.get ());
    if (CRYPT_OK != res)
    {
DbgPrintMain(("\ncrypto::get_md5_hash ():  ERROR md5_done = %u\n", res));
        return ptr_to_byte_array ();
    }
    
    output_buffer_length = 16;
    return output_buffer;
} // get_md5_hash

ptr_to_byte_array get_md5_hash (const ptr_to_byte_array& input_buffer, size_t input_buffer_length, size_t& output_buffer_length)
{
    return get_md5_hash (input_buffer.get (), input_buffer_length, output_buffer_length);
} // get_md5_hash

} // namespace crypto {
} // namespace kernel {
