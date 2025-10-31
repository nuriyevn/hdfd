//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kregistrykey.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:57 2004
//  
// Revision History:
//  
////

#include "kregistrykey.h"
#include "../ksyncobjects/klocker.h"

using namespace kclass;

KRegistryKey::KRegistryKey ()
 : m_hKey (NULL),
   m_hKeyParent (NULL)
{

} // KRegistryKey

KRegistryKey::~KRegistryKey ()
{
  close();
} // ~KRegistryKey

/*!
    открывает или создает ключ в реестре. 

    \param pwszName   - указатель на имя ключа в WCHAR-ах (строка заканчивающаяся 0).
    \param pSec       - указатель на SECURITY_DESCRIPTOR для OBJECT_ATTRIBUTES.
    \param Access     - ACCESS_MASK.
    \param ObjFlags   - флаги для OBJECT_ATTRIBUTES.
    \param hKeyParent - описатель открытого родительского ключа.

    \return NTSTATUS
*/
NTSTATUS KRegistryKey::open (const wchar_t* pwszName, PSECURITY_DESCRIPTOR pSec, ACCESS_MASK Access, ULONG ObjFlags, HANDLE hKeyParent)
{
  KLocker locker(&m_SynchObject);

  if (pwszName == NULL || KeGetCurrentIrql() != PASSIVE_LEVEL)
    return STATUS_UNSUCCESSFUL;

  close();

  m_hKeyParent = hKeyParent;

  OBJECT_ATTRIBUTES oa;
  UNICODE_STRING    uniKeyName;

  RtlInitUnicodeString(&uniKeyName, pwszName);
  InitializeObjectAttributes(&oa, &uniKeyName, ObjFlags, m_hKeyParent, pSec);

  NTSTATUS NtStatus = ZwOpenKey(&m_hKey, Access, &oa);

  return NtStatus;
} // Open

NTSTATUS KRegistryKey::open (const std::wstring& name, PSECURITY_DESCRIPTOR pSec, ACCESS_MASK Access, ULONG ObjFlags, HANDLE hKeyParent)
{
  KLocker locker(&m_SynchObject);

  if (KeGetCurrentIrql() != PASSIVE_LEVEL)
    return STATUS_UNSUCCESSFUL;

  close();

  m_hKeyParent = hKeyParent;

  OBJECT_ATTRIBUTES oa;
  UNICODE_STRING    uniKeyName;

  //RtlInitUnicodeString(&uniKeyName, pwszName);
  uniKeyName.Buffer = (PWSTR) name.c_str ();
  uniKeyName.Length = (USHORT) name.size () * sizeof (std::wstring::value_type);
  uniKeyName.MaximumLength = uniKeyName.Length;
  
  InitializeObjectAttributes(&oa, &uniKeyName, ObjFlags, m_hKeyParent, pSec);

  NTSTATUS NtStatus = ZwOpenKey(&m_hKey, Access, &oa);

  return NtStatus;
} // Open

/*!
    закрывает ранее открытый ключ.

    \return NTSTATUS
*/
NTSTATUS KRegistryKey::close ()
{
  NTSTATUS NtStatus = STATUS_SUCCESS;

  if (m_hKey != NULL)
  {
    if (KeGetCurrentIrql() != PASSIVE_LEVEL)
      return STATUS_UNSUCCESSFUL;

    KLocker locker(&m_SynchObject);

    NtStatus = ZwClose(m_hKey);
    m_hKey = NULL;
  }
  
  m_hKeyParent = NULL;

  return NtStatus;
} // Close

NTSTATUS KRegistryKey::getStringValue (const wchar_t* value_name, std::wstring& result_value)
{
    NTSTATUS status = STATUS_SUCCESS;
    ULONG    length;
    ULONG    type;
        
    length = getValueDataSize (value_name);
DbgPrintMain(("\nKRegistryKey::getStringValue: length = %u\n", length));
    if (0 != length)
    {
        wchar_t* value = new wchar_t [length / sizeof (wchar_t) + 1];
        if (NULL != value)
        {
            value [length / sizeof (wchar_t)] = 0;
             
            if (STATUS_SUCCESS == (status = queryValue (value_name, type, length, value)))
            {
DbgPrintMain(("\nKRegistryKey::getStringValue: value = %ws\n", value));
                length = length / sizeof(wchar_t);
                result_value.assign (value, (0 == value [(length)-1]) ? (length-1) : length);
            }
        }
        else
        {
            status = STATUS_NO_MEMORY;
        }
    } // if (0 != length)
    
    return status;
} // getStringValue

NTSTATUS KRegistryKey::getValue (const wchar_t* pwszName, ULONG& rType, ULONG& rLength, void* pDataBuffer)
{
  return queryValue (pwszName, rType, rLength, pDataBuffer);
} // getValue

ULONG KRegistryKey::getValueSize (const wchar_t* pwszName)
{
  return getValueDataSize (pwszName);
} // getValueSize

ULONG KRegistryKey::getValueType (const wchar_t* pwszName)
{
  ULONG                         requiredSize;
  KEY_VALUE_PARTIAL_INFORMATION info;

  NTSTATUS NtStatus = queryValuePartialInfo (pwszName, info, requiredSize);

  if (
      (NtStatus == STATUS_BUFFER_TOO_SMALL)  ||
      (NtStatus == STATUS_BUFFER_OVERFLOW)   ||
      (NtStatus == STATUS_SUCCESS)
     )
    return info.Type;

  return REG_NONE;
} // getValueType

NTSTATUS KRegistryKey::setValue (const wchar_t* pwszName, ULONG type, ULONG length, void* pDataBuffer)
{
  NTSTATUS NtStatus = STATUS_UNSUCCESSFUL;

  if (
      pDataBuffer == NULL ||
      pwszName == NULL ||
      m_hKey == NULL ||
      KeGetCurrentIrql() != PASSIVE_LEVEL
     )
    return STATUS_UNSUCCESSFUL;

//  KLocker locker(&m_SynchObject);

  UNICODE_STRING    uniValName;

  RtlInitUnicodeString(&uniValName, pwszName);

  return ZwSetValueKey (m_hKey, &uniValName, 0, type, pDataBuffer, length);
} // setValue


/*!
    читает значение подключа.

    \param pwszName    - имя подключа значение которого вы хотите получить.
    \param rType       - ссылка на переменную принимающую тип прочитанных данных.
    \param rLength     - ссылка на переменную в которой на входе передается размер буфера,
                         для приема информации, а на выходе содержится реальная длина
                         прочитанных данных.
    \param pDataBuffer - указатель на буфер принимающий прочитанные данные.

    \return NTSTATUS
*/
NTSTATUS KRegistryKey::queryValue (const wchar_t* pwszName, ULONG& rType, ULONG& rLength, void* pDataBuffer)
{
  NTSTATUS NtStatus = STATUS_UNSUCCESSFUL;

  if (
      pDataBuffer == NULL ||
      pwszName == NULL ||
      m_hKey == NULL ||
      KeGetCurrentIrql() != PASSIVE_LEVEL
     )
    return NtStatus;

 // KLocker locker(&m_SynchObject);

  UNICODE_STRING    uniValName;

  RtlInitUnicodeString(&uniValName, pwszName);

  ULONG Length = sizeof(KEY_VALUE_PARTIAL_INFORMATION)+rLength;
  PKEY_VALUE_PARTIAL_INFORMATION pInfo = (PKEY_VALUE_PARTIAL_INFORMATION) new char[Length];
  if (pInfo != NULL)
  {
    NtStatus = ZwQueryValueKey(m_hKey, &uniValName, KeyValuePartialInformation, pInfo, Length, &rLength);

    if (NT_SUCCESS(NtStatus))
    {
      rType = pInfo->Type;
      RtlMoveMemory(pDataBuffer, pInfo->Data, pInfo->DataLength);
    }

    rLength = pInfo->DataLength;

    delete[] (char*)pInfo;
  }

  return NtStatus;
} // QueryValue

NTSTATUS KRegistryKey::getSubKeyName (ULONG index, std::wstring& result_key_name)
{
    NTSTATUS status = STATUS_INVALID_PARAMETER;
    ULONG    result_length;
    void*    data;

    status = 
        ZwEnumerateKey (
            m_hKey,
            index,
            KeyBasicInformation,
            NULL,
            0,
            &result_length
        );

    if (STATUS_BUFFER_TOO_SMALL == status && NULL != (data = new unsigned char [result_length + sizeof (wchar_t)]))
    {
        memset (data, 0, result_length+sizeof (wchar_t));
        
        status = 
            ZwEnumerateKey (
                m_hKey,
                index,
                KeyBasicInformation,
                data,
                result_length,
                &result_length
            );
        
        if (STATUS_SUCCESS == status)
        {
            KEY_BASIC_INFORMATION* key_basic_info = reinterpret_cast<KEY_BASIC_INFORMATION*> (data);
            if (0 < key_basic_info->NameLength)
            {
DbgPrintMain(("\nKRegistryKey::getSubKeyName (): length = %u, key name = %ws\n", key_basic_info->NameLength, key_basic_info->Name));                    
                //result_key_name.assign (key_basic_info->Name, (0 == key_basic_info->Name [(key_basic_info->NameLength / sizeof (wchar_t)) - 1]) ? (key_basic_info->NameLength / sizeof (wchar_t)) : ((key_basic_info->NameLength / sizeof (wchar_t)) + 1));
                result_key_name.assign (key_basic_info->Name); // key_basic_info->Name must be zero-ended string
DbgPrintMain(("\nKRegistryKey::getSubKeyName (): result_key_name length = %u, result_key_name = %ws\n", result_key_name.size (), result_key_name.c_str ()));                    
            }    
        }    
        
        delete[] data;
    }

    return status;
} // getSubKeyName

unsigned __int64 KRegistryKey::getKeyLastWriteTime ()
{
    NTSTATUS            status = STATUS_INVALID_PARAMETER;
    ULONG               result_length;
    void*               data;
    unsigned __int64    last_write_time = 0;
    
    status = 
        ::ZwQueryKey (
            m_hKey,
            KeyBasicInformation,
            NULL, 
            0,
            &result_length
        );
    if (STATUS_BUFFER_TOO_SMALL == status && NULL != (data = new unsigned char [result_length + sizeof (wchar_t)]))
    {
        memset (data, 0, result_length + sizeof (wchar_t));
        
        status = 
            ::ZwQueryKey (
                m_hKey,
                KeyBasicInformation,
                data, 
                result_length,
                &result_length
            );
        if (STATUS_SUCCESS == status)
        {
            KEY_BASIC_INFORMATION* key_basic_info = reinterpret_cast<KEY_BASIC_INFORMATION*> (data);
            
            last_write_time = key_basic_info->LastWriteTime.QuadPart;
        }
        
        delete[] data;
    }
    
    return last_write_time;
} // getKeyLastWriteTime
            
/*!
    \param pwszName - имя подключа размер которого вы хотите получить.

    \return размер (в байтах) данных хранящихся в заданном подключе.
*/
ULONG KRegistryKey::getValueDataSize (const wchar_t* pwszName)
{
  ULONG                         RequiredSize;
  KEY_VALUE_PARTIAL_INFORMATION Info;

  NTSTATUS NtStatus = queryValuePartialInfo (pwszName, Info, RequiredSize);

  if (
      (NtStatus == STATUS_BUFFER_TOO_SMALL)  ||
      (NtStatus == STATUS_BUFFER_OVERFLOW)   ||
      (NtStatus == STATUS_SUCCESS)
     )
    return RequiredSize - (FIELD_OFFSET(KEY_VALUE_PARTIAL_INFORMATION, Data));

  return 0;
} // getValueDataSize

NTSTATUS KRegistryKey::queryValuePartialInfo (const wchar_t* pwszName, KEY_VALUE_PARTIAL_INFORMATION& info, ULONG& requiredSize)
{
  if (
      pwszName == NULL ||
      m_hKey == NULL ||
      KeGetCurrentIrql() != PASSIVE_LEVEL
     )
    return STATUS_UNSUCCESSFUL;

 // KLocker locker(&m_SynchObject);

  UNICODE_STRING uniName;

  RtlInitUnicodeString(&uniName, pwszName);

  return ZwQueryValueKey (m_hKey, &uniName, KeyValuePartialInformation, &info, FIELD_OFFSET(KEY_VALUE_PARTIAL_INFORMATION, Data), &requiredSize);
} // queryValuePartialInfo
