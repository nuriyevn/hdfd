
#include "../version.h"

#include "license.h"

#ifndef _UD_FREEWARE_
#include <kclass/kbase.h>
#include <kclass/klogging.h>
#include <kclass/ksyncobjects.h>
#include <kclass/kutils.h>
#include <kclass/kiomanagerobjects.h>

#include <crypto/crypto.h>

#include "../resource.h"

using namespace kclass;
#endif // _UD_FREEWARE_

namespace license {

#ifndef _UD_FREEWARE_

typedef kthreadex      check_license_thread_t;
typedef KThread<int>   work_thread_t;

#if _DEBUG
#define __UNLIMITED_LICENSE__
#endif // #if _DEBUG

const unsigned char* get_public_key (size_t& key_length);

#if _DEBUG
const unsigned char* get_private_key (size_t& key_length);
void test ();
#endif // #if _DEBUG

//static const unsigned char PUBLIC_KEY[] = {
//    0x30, 0x81, 0x88, 0x02, 0x81, 0x80, 0xF1, 0x1B, 0xA5, 0x41, 0x45, 0x8A, 0x9D, 0x53, 0xD0, 0xD5,
//    0x48, 0x06, 0x64, 0xC1, 0xA2, 0x7C, 0x06, 0x36, 0x34, 0xF7, 0x65, 0x00, 0xDB, 0x66, 0x24, 0x5F,
//    0xA4, 0xD6, 0x98, 0x18, 0xB6, 0xCA, 0xD9, 0x3D, 0x0D, 0x8D, 0xD6, 0x82, 0x9E, 0xE3, 0x33, 0xBD,
//    0xEF, 0x9A, 0x74, 0x15, 0x9D, 0x61, 0x03, 0x62, 0x77, 0x51, 0xE4, 0xEF, 0x5C, 0x5D, 0xA4, 0x00,
//    0x56, 0x75, 0x38, 0x56, 0x81, 0xDD, 0xDB, 0x2E, 0x3D, 0x90, 0xA9, 0x2C, 0xCF, 0x91, 0xE7, 0x0C,
//    0x67, 0x3B, 0x54, 0x3C, 0x37, 0xD3, 0x40, 0x05, 0xBC, 0x9F, 0xEA, 0x09, 0xEE, 0x05, 0x3C, 0xE2,
//    0xA9, 0x15, 0x53, 0x4C, 0xD9, 0xC8, 0x94, 0xAF, 0xA5, 0x79, 0xC9, 0x1D, 0x83, 0x95, 0x71, 0xF4,
//    0x52, 0xA8, 0x65, 0xEA, 0xB4, 0x6C, 0xEB, 0x01, 0x72, 0x26, 0xF0, 0x50, 0xE2, 0xEA, 0x05, 0x49,
//    0xBF, 0x09, 0x49, 0x1C, 0x99, 0x31, 0x02, 0x03, 0x01, 0x00, 0x01
//};
//
//#if _DEBUG
//
//static const unsigned char PRIVATE_KEY[] = {
//    0x30, 0x82, 0x02, 0x58, 0x02, 0x01, 0x00, 0x02, 0x81, 0x80, 0xF1, 0x1B, 0xA5, 0x41, 0x45, 0x8A,
//    0x9D, 0x53, 0xD0, 0xD5, 0x48, 0x06, 0x64, 0xC1, 0xA2, 0x7C, 0x06, 0x36, 0x34, 0xF7, 0x65, 0x00,
//    0xDB, 0x66, 0x24, 0x5F, 0xA4, 0xD6, 0x98, 0x18, 0xB6, 0xCA, 0xD9, 0x3D, 0x0D, 0x8D, 0xD6, 0x82,
//    0x9E, 0xE3, 0x33, 0xBD, 0xEF, 0x9A, 0x74, 0x15, 0x9D, 0x61, 0x03, 0x62, 0x77, 0x51, 0xE4, 0xEF,
//    0x5C, 0x5D, 0xA4, 0x00, 0x56, 0x75, 0x38, 0x56, 0x81, 0xDD, 0xDB, 0x2E, 0x3D, 0x90, 0xA9, 0x2C,
//    0xCF, 0x91, 0xE7, 0x0C, 0x67, 0x3B, 0x54, 0x3C, 0x37, 0xD3, 0x40, 0x05, 0xBC, 0x9F, 0xEA, 0x09,
//    0xEE, 0x05, 0x3C, 0xE2, 0xA9, 0x15, 0x53, 0x4C, 0xD9, 0xC8, 0x94, 0xAF, 0xA5, 0x79, 0xC9, 0x1D,
//    0x83, 0x95, 0x71, 0xF4, 0x52, 0xA8, 0x65, 0xEA, 0xB4, 0x6C, 0xEB, 0x01, 0x72, 0x26, 0xF0, 0x50,
//    0xE2, 0xEA, 0x05, 0x49, 0xBF, 0x09, 0x49, 0x1C, 0x99, 0x31, 0x02, 0x03, 0x01, 0x00, 0x01, 0x02,
//    0x81, 0x80, 0x02, 0xCF, 0x13, 0x24, 0x49, 0x06, 0x9D, 0xE1, 0x99, 0x97, 0xBA, 0x80, 0x94, 0x90,
//    0xEA, 0xEF, 0x2D, 0xF5, 0x58, 0xB5, 0x9F, 0x20, 0x1C, 0xEE, 0x3A, 0x33, 0x41, 0x0C, 0xDC, 0xF5,
//    0xC0, 0xBF, 0x69, 0x3B, 0x7C, 0x5A, 0x70, 0x2A, 0xD2, 0x66, 0x0C, 0x36, 0xC4, 0xC1, 0x54, 0x63,
//    0xE2, 0x12, 0xFC, 0xC2, 0x9B, 0x68, 0x41, 0x56, 0x06, 0x89, 0xF2, 0xBC, 0xAC, 0x45, 0x2E, 0x54,
//    0x57, 0xAB, 0xF3, 0xB5, 0x19, 0xC2, 0x1A, 0xE0, 0xFB, 0x66, 0x5F, 0x49, 0x23, 0x96, 0x54, 0x40,
//    0x94, 0x51, 0xD6, 0xC8, 0x9A, 0xFE, 0xB2, 0x3C, 0x7E, 0xF7, 0x51, 0x7B, 0x3A, 0x84, 0xB4, 0x5F,
//    0x5E, 0x3C, 0x3E, 0x39, 0x9C, 0xFC, 0x64, 0xB7, 0x85, 0x85, 0x74, 0x6D, 0xB1, 0x0C, 0x6D, 0x35,
//    0xDB, 0x1F, 0x9D, 0xDC, 0x90, 0xA7, 0x0B, 0x39, 0xD7, 0xC1, 0x5A, 0xCB, 0xAB, 0x9B, 0x38, 0x4D,
//    0xB7, 0x3F, 0x02, 0x40, 0xFC, 0xB8, 0xE9, 0x9F, 0xA2, 0xA6, 0xAD, 0x32, 0x95, 0x6A, 0xF3, 0x9C,
//    0xC5, 0xDB, 0x7C, 0xC1, 0x90, 0xE1, 0x4E, 0x4F, 0xA3, 0x5B, 0xC1, 0x75, 0x6E, 0xE4, 0x9D, 0xE2,
//    0x83, 0x98, 0x0B, 0x39, 0x09, 0x4C, 0x29, 0xAD, 0x8D, 0x32, 0x38, 0xE9, 0xAA, 0x1A, 0x3E, 0x1A,
//    0xA4, 0x3D, 0xB0, 0x92, 0xAA, 0xCA, 0xFA, 0x15, 0x8C, 0xBB, 0xD9, 0x05, 0x7E, 0x6E, 0xC1, 0x2D,
//    0xDE, 0xDA, 0xBB, 0xBF, 0x02, 0x40, 0xF4, 0x3C, 0x2B, 0xCD, 0xF0, 0xDE, 0x39, 0x63, 0x9D, 0x92,
//    0x67, 0xE5, 0x05, 0xC6, 0x4D, 0x49, 0x4F, 0x19, 0x1A, 0xE4, 0x10, 0xA2, 0x09, 0x15, 0x1A, 0x6C,
//    0xB1, 0x31, 0x81, 0xB9, 0xA1, 0xED, 0xC6, 0xC8, 0xD7, 0x2A, 0x0C, 0xAB, 0xAC, 0x40, 0x2A, 0xB7,
//    0x37, 0x8D, 0x80, 0x88, 0x85, 0xF5, 0x14, 0x65, 0x3D, 0x04, 0xDB, 0x27, 0x67, 0x0A, 0x10, 0x26,
//    0xCD, 0x46, 0x92, 0xAE, 0xA7, 0x0F, 0x02, 0x40, 0x1B, 0x7A, 0xA7, 0xBC, 0x79, 0xDD, 0x11, 0xBC,
//    0x0C, 0x4F, 0x22, 0xCA, 0x0B, 0x21, 0x80, 0x81, 0x33, 0x95, 0xAC, 0x04, 0x30, 0xC9, 0x0B, 0x52,
//    0x0F, 0x8A, 0xC0, 0x38, 0x1F, 0x02, 0xEB, 0x45, 0x7A, 0x63, 0x53, 0xAC, 0xD1, 0x4B, 0x82, 0xB0,
//    0xB5, 0x94, 0x40, 0xE8, 0x78, 0xAF, 0x54, 0x81, 0xBE, 0x1C, 0x6F, 0xF0, 0xE3, 0xEA, 0x91, 0x00,
//    0x6D, 0xEC, 0xF1, 0x08, 0x61, 0xD0, 0xFA, 0xD5, 0x02, 0x40, 0x82, 0xD6, 0xFD, 0x4C, 0x8D, 0x5E,
//    0x2F, 0x76, 0x6B, 0x42, 0xB4, 0x7F, 0xDF, 0xB1, 0x15, 0x54, 0x51, 0x98, 0x8C, 0x6C, 0x63, 0x70,
//    0xBA, 0xD6, 0xE0, 0x5A, 0x1C, 0x2E, 0xFE, 0x65, 0x19, 0x17, 0x8D, 0xA7, 0xA8, 0x84, 0xF1, 0x56,
//    0xC2, 0xA7, 0x79, 0x7A, 0xBF, 0xBB, 0x01, 0x81, 0xA1, 0xE9, 0xE2, 0x6C, 0x3D, 0xDD, 0x2D, 0x1E,
//    0x95, 0xB7, 0xB1, 0x61, 0x68, 0x15, 0x07, 0x9D, 0xA3, 0x07, 0x02, 0x40, 0xBB, 0x68, 0x72, 0xB7,
//    0x69, 0x58, 0xCC, 0x01, 0xE1, 0xEC, 0x00, 0xDA, 0xF0, 0xF9, 0x06, 0xC7, 0xB9, 0x7D, 0x71, 0x79,
//    0x94, 0x8E, 0xD7, 0x7A, 0x46, 0x17, 0x83, 0x53, 0xEF, 0x74, 0xE5, 0x16, 0xB1, 0x47, 0x48, 0x4B,
//    0xEA, 0xAE, 0x18, 0xF6, 0xA1, 0x0B, 0xA3, 0x47, 0xCD, 0xCD, 0x32, 0x49, 0xE6, 0x83, 0x84, 0x41,
//    0xFC, 0xCC, 0xD5, 0x2F, 0x99, 0x68, 0xFD, 0x95, 0x53, 0xFB, 0x4C, 0x45
//};
//
//#endif // #if _DEBUG
    
const unsigned char* get_public_key (size_t& key_length)
{   
//    key_length = sizeof (PUBLIC_KEY);
//    return PUBLIC_KEY;
DbgPrintMain(("\nlicense::get_public_key (): start, KeGetCurrentIrql() = %d\n", KeGetCurrentIrql()));    

    PDRIVER_OBJECT             driver_object       = reinterpret_cast <PDRIVER_OBJECT> (KDriver::Instance ()->systemObject ());
    unsigned char*             driver_image_base   = reinterpret_cast <unsigned char*> (driver_object->DriverStart);
    PIMAGE_RESOURCE_DATA_ENTRY resource_data_entry = kclass::find_resource (301, IDR_RSA_KEY_PUBLIC, driver_image_base);

DbgPrintMain(("\nlicense::get_public_key (): resource_data_entry = %x\n", resource_data_entry));    
    
    key_length = resource_data_entry->Size;

DbgPrintMain(("\nlicense::get_public_key (): end, KeGetCurrentIrql() = %d\n", KeGetCurrentIrql()));    
    
    return resource_data_entry->OffsetToData + driver_image_base;
} // get_public_key

#if _DEBUG

const unsigned char* get_private_key (size_t& key_length)
{   
//    key_length = sizeof (PRIVATE_KEY);
//    return PRIVATE_KEY;

DbgPrintMain(("\nlicense::get_private_key (): start\n"));    

    PDRIVER_OBJECT             driver_object       = reinterpret_cast <PDRIVER_OBJECT> (KDriver::Instance ()->systemObject ());
    unsigned char*             driver_image_base   = reinterpret_cast <unsigned char*> (driver_object->DriverStart);
    PIMAGE_RESOURCE_DATA_ENTRY resource_data_entry = kclass::find_resource (301, IDR_RSA_KEY_PRIVATE, driver_image_base);

DbgPrintMain(("\nlicense::get_private_key (): resource_data_entry = %x\n", resource_data_entry));    
    
    key_length = resource_data_entry->Size;

DbgPrintMain(("\nlicense::get_private_key (): end\n"));    
    
    return resource_data_entry->OffsetToData + driver_image_base;
} // get_private_key

void test_encrypt ()
{
DbgPrintMain(("\nlicense::test_encrypt (): IoGetRemainingStackSize() = %u\n", IoGetRemainingStackSize ()));

    static const char* test_string = "undoable disk test encription subsystem\0";
    
    //
    // encrypt
    //        
    
    size_t               pub_key_buffer_length;
    const unsigned char* pub_key_buffer = get_public_key (pub_key_buffer_length);
    
    size_t               pub_key_length;
    kernel::crypto::ptr_to_key  pub_key;
    
    pub_key = kernel::crypto::import_key (pub_key_buffer, pub_key_buffer_length, pub_key_length);
    kassert (NULL != pub_key.get ());
    if (NULL == pub_key.get ())
    {
DbgPrintMain(("\nlicense::test_encrypt (): error import public key\n"));    
        return;
    }    
    
DbgPrintMain(("\nlicense::test_encrypt (): pub_key_length = %u, test string = %s\n", pub_key_length, test_string));

    size_t            encrypt_buffer_length = 0;
    ptr_to_byte_array encrypt_buffer = 
        kernel::crypto::encrypt_data (
            reinterpret_cast<const unsigned char*> (test_string), 
            strlen (test_string),
            encrypt_buffer_length,
            pub_key
        );
        
    kassert (NULL != encrypt_buffer.get ());
    if (NULL == encrypt_buffer.get ())
        return;
        
DbgPrintMain(("\nlicense::test_encrypt (): encrypt_buffer_length = %u, encrypt_buffer = %08x\n", encrypt_buffer_length, encrypt_buffer.get ()));
    //__asm { int 3h }
        
    //
    // decrypt
    //        
    
    size_t               priv_key_buffer_length;
    const unsigned char* priv_key_buffer = get_private_key (priv_key_buffer_length);
    
    size_t               priv_key_length;
    kernel::crypto::ptr_to_key  priv_key;
    
    priv_key = kernel::crypto::import_key (priv_key_buffer, priv_key_buffer_length, priv_key_length);
    kassert (NULL != priv_key.get ());
    if (NULL == priv_key.get ())
        return;
        
DbgPrintMain(("\nlicense::test_encrypt (): priv_key_length = %u\n", priv_key_length));
    
    size_t            decrypt_buffer_length = 0;
    ptr_to_byte_array decrypt_buffer = 
        kernel::crypto::decrypt_data (
            encrypt_buffer, 
            encrypt_buffer_length,
            decrypt_buffer_length,
            priv_key
        );
        
    kassert (NULL != decrypt_buffer.get ());
    if (NULL == decrypt_buffer.get ())
        return;
        
    //
    // checking results
    //
    
    int    compare_result = -1;
    size_t buffer_length  = strlen (test_string);
    kassert (buffer_length == decrypt_buffer_length);
    if (buffer_length == decrypt_buffer_length)
    {
        compare_result = memcmp (test_string, decrypt_buffer.get (), buffer_length);
    }
    
DbgPrintMain(("\nlicense::test_encrypt (): decrypt_buffer_length = %u, compare_result = %u\n", decrypt_buffer_length, compare_result));

    //__asm { int 3h }
} // test_encrypt

void test_sign ()
{
DbgPrintMain(("\nlicense::test_sign (): IoGetRemainingStackSize() = %u\n", IoGetRemainingStackSize ()));

    static const char* test_string = "undoable disk test sign subsystem\0";
    
    //
    // sign
    //        

    size_t               priv_key_buffer_length;
    const unsigned char* priv_key_buffer = get_private_key (priv_key_buffer_length);
    
    size_t               priv_key_length;
    kernel::crypto::ptr_to_key  priv_key;
    
    priv_key = kernel::crypto::import_key (priv_key_buffer, priv_key_buffer_length, priv_key_length);
    kassert (NULL != priv_key.get ());
    if (NULL == priv_key.get ())
    {
DbgPrintMain(("\nlicense::test_sign (): error import private key\n"));
        return;
    }
        
DbgPrintMain(("\nlicense::test_sign (): priv_key_length = %u\n", priv_key_length));

    size_t            sign_buffer_length = 0;
    ptr_to_byte_array sign_buffer = 
        kernel::crypto::sign_data (
            reinterpret_cast<const unsigned char*> (test_string), 
            strlen (test_string),
            sign_buffer_length,
            priv_key
        );
        
    kassert (NULL != sign_buffer.get ());
    if (NULL == sign_buffer.get ())
        return;
        
DbgPrintMain(("\nlicense::test_sign (): sign_buffer_length = %u, sign_buffer = %08x\n", sign_buffer_length, sign_buffer.get ()));
    //__asm { int 3h }
        
    //
    // verify sign
    //        
    
    size_t               pub_key_buffer_length;
    const unsigned char* pub_key_buffer = get_public_key (pub_key_buffer_length);
    
    size_t               pub_key_length;
    kernel::crypto::ptr_to_key  pub_key;
    
    pub_key = kernel::crypto::import_key (pub_key_buffer, pub_key_buffer_length, pub_key_length);
    kassert (NULL != pub_key.get ());
    if (NULL == pub_key.get ())
        return;    

DbgPrintMain(("\nlicense::test_sign (): pub_key_length = %u, test string = %s\n", pub_key_length, test_string));

#if _DEBUG
    std::string hex;
    kclass::bin2hex (sign_buffer.get (), sign_buffer_length, hex);
DbgPrintMain(("\nlicense::test_sign (): sign = %s\n", hex.c_str ()));    
#endif // _DEBUG
    


    bool verify_hash_result = 
        kernel::crypto::verify_data (
            reinterpret_cast<const unsigned char*> (test_string), 
            strlen (test_string),
            sign_buffer.get (), 
            sign_buffer_length,
            pub_key
        );
        
    kassert (true == verify_hash_result);
    
DbgPrintMain(("\nlicense::test_sign (): verify_hash_result = %u\n", verify_hash_result));    

    //__asm { int 3h }
} // test_sign

void test_md5 ()
{
DbgPrintMain(("\nlicense::test_md5 (): IoGetRemainingStackSize() = %u\n", IoGetRemainingStackSize ()));

    static const char* test_string = "undoable disk test md5 subsystem\0";

    size_t            md5_buffer_length = 0;
    ptr_to_byte_array md5_buffer = 
        kernel::crypto::get_md5_hash (
            reinterpret_cast<const unsigned char*> (test_string),
            strlen (test_string),
            md5_buffer_length
        );
    kassert (NULL != md5_buffer.get ());
    if (NULL == md5_buffer.get ())
        return;

    std::string hex;
    kclass::bin2hex (md5_buffer.get (), md5_buffer_length, hex);
DbgPrintMain(("\nlicense::test_md5 (): hash length = %u, hash = %s\n", md5_buffer_length, hex.c_str ()));
} // test_md5
    
void test_thread (int& stub)
{
DbgPrintMain(("\nlicense::test_thread (): IoGetRemainingStackSize() = %u\n", IoGetRemainingStackSize ()));

    __try
    {
        test_encrypt ();
        test_sign ();
        test_md5 ();
    }
    __except(EXCEPTION_EXECUTE_HANDLER)
    {
DbgPrintMain(("\nlicense::test_thread (): EXCEPTION!!!!\n"));
    }
} // test_thread

void test ()
{
DbgPrintMain(("\nlicense::test (): IoGetRemainingStackSize() = %u\n", IoGetRemainingStackSize ()));
    work_thread_t  work_thread;
    
    
    int stub = 0;
    work_thread.SetThreadProc (&test_thread, stub);
    
    bool thread_create_result = work_thread.Create ();
    kassert (true == thread_create_result);
    if (true == thread_create_result)
    {
        work_thread.Lock ();
    }
} // test

#endif // #if _DEBUG

struct license_info_t
{
    void operator () ()
    {
//        if (0 >= m_sign_length || NULL == m_sign || 0 >= m_disk_id_length || NULL == m_disk_id)
//            return false;
DbgPrintMain(("\nlicense::license_info_t::operator (): IoGetRemainingStackSize() = %u, KeGetCurrentIrql() = %d\n", IoGetRemainingStackSize (), KeGetCurrentIrql()));
        //m_result = true;
        
        size_t            md5_buffer_length = 0;
        ptr_to_byte_array md5_buffer = 
            kernel::crypto::get_md5_hash (
                m_disk_id,
                m_disk_id_length,
                md5_buffer_length
            );
        kassert (NULL != md5_buffer.get ());
        if (NULL == md5_buffer.get ())
            return;
        
        std::string md5_hex;
        kclass::bin2hex (md5_buffer.get (), md5_buffer_length, md5_hex);
        
DbgPrintMain(("\nlicense::license_info_t::operator (): md5 hash length = %u, md5 hash = %s, KeGetCurrentIrql() = %d\n", md5_buffer_length, md5_hex.c_str (), KeGetCurrentIrql()));
#if _DEBUG        
        if (true == IsValidSPtr (KLogger::Instance ()))
            KLogger::Instance ()->log (Severe, 0, L"license::license_info_t::operator (): md5 hash length = %u, md5 hash = %S", md5_buffer_length, md5_hex.c_str ());
#endif // _DEBUG        
        
        size_t               pub_key_buffer_length;
        const unsigned char* pub_key_buffer = get_public_key (pub_key_buffer_length);
    
        size_t               pub_key_length;
        kernel::crypto::ptr_to_key  pub_key;
    
        pub_key = kernel::crypto::import_key (pub_key_buffer, pub_key_buffer_length, pub_key_length);
        kassert (NULL != pub_key.get ());
        if (NULL == pub_key.get ())
        {
DbgPrintMain(("\nlicense::license_info_t::operator (): error import public key\n"));
            return;
        }

DbgPrintMain(("\nlicense::license_info_t::operator (): pub_key_length = %u, m_sign_length = %u\n", pub_key_length, m_sign_length));

#if _DEBUG
        std::string hex;
        kclass::bin2hex (m_sign, m_sign_length, hex);
        DbgPrintMain(("\nlicense::license_info_t::operator (): sign = %s\n", hex.c_str ()));    
#endif // _DEBUG

        bool verify_hash_result = 
            kernel::crypto::verify_data (
                reinterpret_cast<const unsigned char*> (md5_hex.c_str ()), 
                md5_hex.length (),
                m_sign, 
                m_sign_length,
                pub_key
            );
        
        kassert (true == verify_hash_result);
    
DbgPrintMain(("\nlicense::license_info_t::operator (): verify_hash_result = %u\n", verify_hash_result));
//DbgPrint("\nlicense::license_info_t::operator (): verify_hash_result = %u\n", verify_hash_result);
        
        m_result = verify_hash_result;
    } // operator ()
    
    bool                m_result;
    
    unsigned char*      m_sign;
    size_t              m_sign_length;
    
    unsigned char*      m_disk_id;
    size_t              m_disk_id_length;
}; // struct license_info_t

bool is_license_valid (unsigned char* license, size_t license_length, unsigned char* disk_id, size_t disk_id_length)
{
DbgPrintMain(("\nlicense::is_license_valid (): IoGetRemainingStackSize() = %u, KeGetCurrentIrql() = %d\n", IoGetRemainingStackSize (), KeGetCurrentIrql()));

#if _DEBUG
    test ();
#endif // _DEBUG

    license_info_t license_info;
    
    license_info.m_result         = false;
    
    license_info.m_disk_id        = disk_id;
    license_info.m_disk_id_length = disk_id_length;
    license_info.m_sign           = license;
    license_info.m_sign_length    = license_length;
    
    check_license_thread_t  _work_thread (make_thread_stub (&license_info));
    
    _work_thread.join ();

#ifdef __UNLIMITED_LICENSE__
    license_info.m_result         = true;
#endif // __UNLIMITED_LICENSE__

DbgPrintMain(("\nlicense::is_license_valid (): result = %u, KeGetCurrentIrql() = %d\n", license_info.m_result, KeGetCurrentIrql()));    
//DbgPrint("\nlicense::is_license_valid (): result = %u\n", license_info.m_result);    
    return license_info.m_result;
} // is_license_valid

#else // _UD_FREEWARE_

bool is_license_valid (unsigned char* license, size_t license_length, unsigned char* disk_id, size_t disk_id_length)
{
    return true;
} // is_license_valid

#endif // _UD_FREEWARE_

} // namespace license {