//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kregistrykey.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:15:04 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_REGISTRY_KEY_
 #define _KERNEL_MODE_REGISTRY_KEY_

#include "../kbase.h"
#include "../ksyncobjects/kmutex.h"

#include <string>

namespace kclass {

class KRegistryKey;
//******************************************************************//
 
class KRegistryKey 
{
  public:
            KRegistryKey();
   virtual ~KRegistryKey();

  public:
   NTSTATUS open (const wchar_t*       pwszName,
                  PSECURITY_DESCRIPTOR pSec,
                  ACCESS_MASK          Access, 
                  ULONG                ObjFlags   = OBJ_CASE_INSENSITIVE,
                  HANDLE               hKeyParent = NULL);
   NTSTATUS open (const std::wstring&  name,
                  PSECURITY_DESCRIPTOR pSec,
                  ACCESS_MASK          Access, 
                  ULONG                ObjFlags   = OBJ_CASE_INSENSITIVE,
                  HANDLE               hKeyParent = NULL);               
   NTSTATUS close ();

   NTSTATUS getStringValue (const wchar_t* value_name, std::wstring& result_value);
   
   NTSTATUS getValue (const wchar_t* pwszName, ULONG& rType, ULONG& rLength, void* pDataBuffer);
   ULONG    getValueSize (const wchar_t* pwszName);
   ULONG    getValueType (const wchar_t* pwszName);

   NTSTATUS setValue (const wchar_t* pwszName, ULONG type, ULONG length, void* pDataBuffer);

   NTSTATUS getSubKeyName (ULONG index, std::wstring& result_key_name);
   
   unsigned __int64
            getKeyLastWriteTime ();
   
   //
   // deprecated methods
   //
   NTSTATUS queryValue (const wchar_t* pwszName, ULONG& rType, ULONG& rLength, void* pDataBuffer);
   ULONG    getValueDataSize (const wchar_t* pwszName);

   operator HANDLE () { return m_hKey; }
   HANDLE   getSystemHandle () { return m_hKey; }
  
  protected:
   NTSTATUS queryValuePartialInfo (const wchar_t* pwszName, KEY_VALUE_PARTIAL_INFORMATION& info, ULONG& requiredSize);

  private:
   KRegistryKey (const KRegistryKey&) {};
   KRegistryKey& operator= (const KRegistryKey& /*right*/) { return *this; };


  protected:
   IO_STATUS_BLOCK m_IoStatus;
   HANDLE          m_hKey;
   HANDLE          m_hKeyParent;
   KMutex          m_SynchObject;
};

} // namespace kclass {

#endif //_KERNEL_MODE_REGISTRY_KEY_



