
#include "w32registrynode.h"
#include "../commonlib.h"

#include <map>
//#include <exception>
#include <stdexcept>

using namespace std;
using namespace commonlib;

namespace  commonlib {
namespace config {

w32_registry_node::w32_registry_node (HKEY openedKey, bool close_after_use)
 : node (),
   m_key (openedKey),
   m_close_after_use (close_after_use)
{
  if (NULL == m_key)
    throw std::invalid_argument ("w32_registry_node::w32_registry_node (): openedKey is NULL");
} // w32_registry_node

w32_registry_node::w32_registry_node (const string& keyName, bool create_if_not_exist)
 : node (),
   m_key (NULL),
   m_close_after_use (true)
{
  m_key = queryKey (keyName, LongToHandle (GetCurrentProcessId ()), create_if_not_exist);
} // w32_registry_node

w32_registry_node::w32_registry_node (const string& parentKeyName, const string& name, bool create_if_not_exist)
 : node (),
   m_key (NULL),
   m_close_after_use (true)
{
  w32_registry_node parent (queryKey (parentKeyName, LongToHandle (GetCurrentProcessId ()), create_if_not_exist), create_if_not_exist);
  m_key = open (parent.getNativeKey (), name, create_if_not_exist);
} // w32_registry_node

w32_registry_node::w32_registry_node (const w32_registry_node& parentKey, const string& name, bool create_if_not_exist)
 : node (),
   m_key (NULL),
   m_close_after_use (true)
{
  m_key = open (parentKey.getNativeKey (), name, create_if_not_exist);
} // w32_registry_node

w32_registry_node::w32_registry_node (HKEY parentKey, const string& name, bool create_if_not_exist)
 : node (),
   m_key (NULL),
   m_close_after_use (true)
{
  m_key = open (parentKey, name, create_if_not_exist);
} // w32_registry_node

w32_registry_node::~w32_registry_node ()
{
  try
  {
    close ();
  }
  catch (...)
  {
  }
} // ~w32_registry_node

void w32_registry_node::close ()
{
  if (true == m_close_after_use)
  {
    if (NULL != m_key)
      RegCloseKey (m_key);
  }

  m_key = NULL;
} // close

void w32_registry_node::deleteValue (const string& name)
{
  RegDeleteValue (m_key, name.c_str ());
} // deleteValue

bool w32_registry_node::checkValue (const string& name)
{
  DWORD type     = 0;
  DWORD dataSize = 0;
  return ERROR_SUCCESS == RegQueryValueEx(m_key, name.c_str(), 0, &type, NULL, &dataSize);
} // checkValue

void w32_registry_node::cascadeDelete(HKEY hKey)
{
    char SubKey[300];
    DWORD Index = 0;

    while ( true ) {
        FILETIME LastWriteTime;
        DWORD Length = sizeof SubKey / sizeof SubKey[0];
        LONG rc = RegEnumKeyEx(hKey, Index, SubKey, &Length, NULL, NULL, NULL, &LastWriteTime);
        if ( rc == ERROR_SUCCESS ) {
            HKEY hSubKey;
            rc = RegOpenKeyEx(hKey, SubKey, 0, DELETE | KEY_ENUMERATE_SUB_KEYS, &hSubKey);
            if ( rc == ERROR_SUCCESS ) {
                cascadeDelete(hSubKey);
                RegDeleteKey (hKey, SubKey);
                RegCloseKey(hSubKey);
                Index = 0;
                continue;
            }
        }
        else
            if ( rc == ERROR_NO_MORE_ITEMS ) break;

        Index++;
    }
}

void w32_registry_node::deleteNode (const string& name)
{
  HKEY hkey = open (m_key, name, false);
  cascadeDelete(hkey);
  LONG result = RegDeleteKey (m_key, name.c_str ());
  if (ERROR_SUCCESS != result)
    throw std::logic_error ("w32_registry_node::deleteNode (): error"); //, result);  
} // deleteNode

bool w32_registry_node::checkNode (const string& name)
{
  HKEY hKey = NULL;
  
  try 
  {
    hKey = open(m_key, name, false);
  } 
  catch ( ... ) 
  {
    return false;
  }
  
  RegCloseKey(hKey);
  
  return true;
} // checkNode

void w32_registry_node::setString (const string& name, const string& value)
{
  setString(name, value, REG_SZ);
} // setString

void w32_registry_node::setString (const string& name, const string& value, DWORD type)
{
  LONG  result   = ERROR_SUCCESS;
  DWORD dataSize = static_cast <DWORD> ((value.size () + 1) * sizeof (string::value_type));
   
  if (ERROR_SUCCESS != (result = RegSetValueEx (m_key, name.c_str (), 0, type, reinterpret_cast <const BYTE*> (value.c_str ()), dataSize)))
    throw std::logic_error  ("w32_registry_node::setString (): error"); //, result);  
} // setString

string w32_registry_node::getString (const string& name) const
{
  string result;

  DWORD type     = 0;
  DWORD dataSize = 0;
  
  if (
         ERROR_SUCCESS == RegQueryValueEx (m_key, name.c_str (), 0, &type, NULL, &dataSize) 
      && 0 != dataSize
      && (REG_EXPAND_SZ == type || REG_MULTI_SZ == type || REG_SZ == type)
     )
  {
    ptr_to_char_array data (new char [dataSize]);
    if (NULL != data.get ())
    {
      if (ERROR_SUCCESS == RegQueryValueEx (m_key, name.c_str (), 0, &type, reinterpret_cast <LPBYTE> (data.get ()), &dataSize))
      {
        result.append (data.get (), dataSize / sizeof (char));
      } // if (...)
    } // if (NULL != data.get ())
  } // if (ERROR_SUCCESS == RegQueryValueEx (resultKey, ...) ...)

  return result;
} // getString

void w32_registry_node::setBool (const string& name, bool value)
{
  setUInt (name, static_cast <unsigned int> (value));
} // setBool

bool w32_registry_node::getBool (const string& name) const
{
  return (0 != getUInt (name));
} // getBool

void w32_registry_node::setInt (const string& name, int value)
{
  setUInt (name, static_cast <unsigned int> (value));
} // setInt

int w32_registry_node::getInt (const string& name) const
{
  return static_cast <int> (getUInt (name));
} // getInt

void w32_registry_node::setUInt (const string& name, unsigned int value)
{
  DWORD type     = REG_DWORD;
  LONG  result   = ERROR_SUCCESS;
  DWORD dataSize = sizeof (value);
   
  if (ERROR_SUCCESS != (result = RegSetValueEx (m_key, name.c_str (), 0, type, reinterpret_cast <const BYTE*> (&value), dataSize)))
    throw std::logic_error ("w32_registry_node::setUInt (): error"); //, result);  
} // setUInt

unsigned int w32_registry_node::getUInt (const string& name) const
{
  unsigned int result = 0;

  DWORD type     = 0;
  DWORD dataSize = 0;
  
  if (
         ERROR_SUCCESS == RegQueryValueEx (m_key, name.c_str (), 0, &type, NULL, &dataSize) 
      && sizeof (unsigned int) == dataSize
      && REG_DWORD == type
     )
  {
    RegQueryValueEx (m_key, name.c_str (), 0, &type, reinterpret_cast <LPBYTE> (&result), &dataSize);
  } // if (ERROR_SUCCESS == RegQueryValueEx (resultKey, ...) ...)

  return result;
} // getUInt

void w32_registry_node::setBinary (const string& name, const unsigned char* buffer, size_t bufSize)
{
  DWORD type     = REG_BINARY;
  LONG  result   = ERROR_SUCCESS;
  DWORD dataSize = static_cast <DWORD> (bufSize);
   
  if (
         0 > bufSize
      || NULL == buffer
      || ERROR_SUCCESS != (result = RegSetValueEx (m_key, name.c_str (), 0, type, reinterpret_cast <const BYTE*> (buffer), dataSize))
     )
    throw std::logic_error ("w32_registry_node::setBinary (): error"); //, result);  
} // setBinary

size_t w32_registry_node::getBinary (const string& name, unsigned char* buffer, size_t bufSize) const
{
  size_t result   = 0;

  DWORD  type     = 0;
  DWORD  dataSize = 0;
  
  if (
         0 < bufSize
      && NULL != buffer
      && ERROR_SUCCESS == RegQueryValueEx (m_key, name.c_str (), 0, &type, NULL, &dataSize) 
      && 0 < dataSize
      && REG_BINARY == type
     )
  {
    dataSize = static_cast <DWORD> ((dataSize < bufSize ? dataSize : bufSize));
    if (ERROR_SUCCESS == RegQueryValueEx (m_key, name.c_str (), 0, &type, reinterpret_cast <LPBYTE> (buffer), &dataSize))
      result = dataSize;
  } // if (ERROR_SUCCESS == RegQueryValueEx (resultKey, ...) ...)

  return result;
} // getBinary
 
//w32_registry_node::PtrToINode w32_registry_node::getNode (const string& name, bool create_if_not_exist)
//{
//  return PtrToINode (new w32_registry_node (open (m_key, name, create_if_not_exist), true));
//} // getNode

unsigned __int64 w32_registry_node::get_node_last_write_time () const
{
    FILETIME time;
    
    if (ERROR_SUCCESS == 
            RegQueryInfoKey (
                m_key, 
                NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, 
                &time
            )
       )
    {
        LARGE_INTEGER i64_val;
        
        i64_val.LowPart  = time.dwLowDateTime;
        i64_val.HighPart = time.dwHighDateTime;
        
        return i64_val.QuadPart;
    }
    
    return 0;
} // get_node_last_write_time

HKEY w32_registry_node::open (const HKEY parentKey, const string& name, bool create_if_not_exist)
{
  if (NULL == parentKey)
    throw std::invalid_argument ("w32_registry_node::open (): parentKey is NULL");

  HKEY  key         = NULL;
  LONG  result      = ERROR_SUCCESS;
  DWORD disposition = 0;
  
  if (true == create_if_not_exist)
  {
    if (ERROR_SUCCESS != (result = RegCreateKeyEx (parentKey, name.c_str (), 0, NULL, REG_OPTION_NON_VOLATILE, MAXIMUM_ALLOWED, NULL, &key, &disposition)))
      throw std::logic_error (string ("w32_registry_node::open (): RegCreateKeyEx error: ") + name); //, result);
  }  
  else
  {
    if (ERROR_SUCCESS != (result = RegOpenKeyEx (parentKey, name.c_str (), 0, MAXIMUM_ALLOWED, &key)))
      throw std::logic_error (string ("w32_registry_node::open (): RegOpenKeyEx error: ") + name); //, result);
  }

  return key;
} // open

HKEY w32_registry_node::queryKey (const string& data, HANDLE processId, bool create_if_not_exist)
{
  typedef map<const string, HKEY>    KeyResolver;
  
  static KeyResolver::value_type keys [] =
  {
    KeyResolver::value_type (string ("HKCR"),                  HKEY_CLASSES_ROOT),
    KeyResolver::value_type (string ("HKEY_CLASSES_ROOT"),     HKEY_CLASSES_ROOT),
    KeyResolver::value_type (string ("HKCC"),                  HKEY_CURRENT_CONFIG),
    KeyResolver::value_type (string ("HKEY_CURRENT_CONFIG"),   HKEY_CURRENT_CONFIG),
    KeyResolver::value_type (string ("HKCU"),                  HKEY_USERS), //HKEY_CURRENT_USER),
    KeyResolver::value_type (string ("HKEY_CURRENT_USER"),     HKEY_USERS), //HKEY_CURRENT_USER),
    KeyResolver::value_type (string ("HKLM"),                  HKEY_LOCAL_MACHINE),
    KeyResolver::value_type (string ("HKEY_LOCAL_MACHINE"),    HKEY_LOCAL_MACHINE),
    KeyResolver::value_type (string ("HKU"),                   HKEY_USERS),
    KeyResolver::value_type (string ("HKEY_USERS"),            HKEY_USERS),
    KeyResolver::value_type (string ("HKPD"),                  HKEY_PERFORMANCE_DATA),
    KeyResolver::value_type (string ("HKEY_PERFORMANCE_DATA"), HKEY_PERFORMANCE_DATA),
    KeyResolver::value_type (string (""),                      HKEY_LOCAL_MACHINE) // for correct init map need empty last element
  };
  
  static KeyResolver  keyResolver (&keys [0], &keys [sizeof (keys) / sizeof (KeyResolver::value_type) - 1]); // 11
  
  string key;
  string path;
  
  size_t beginKeyIndex = 0;
  size_t endKeyIndex   = 0;
  
  if (string::npos != (endKeyIndex = data.find (L'\\', beginKeyIndex)))  
  {
    key  = data.substr (beginKeyIndex, endKeyIndex-beginKeyIndex);
    path = data.substr (endKeyIndex+1);
  }
  else
  {
    key  = data;
  }

  HKEY resultKey = NULL;
  
  if (0 != key.size ())
  {
    KeyResolver::iterator i = keyResolver.find (key);
    if (i != keyResolver.end ())
    {
      if (0 == ((*i).first).compare ("HKCU") || 0 == ((*i).first).compare ("HKEY_CURRENT_USER"))
      {
        string sid = querySid (processId);
        path = sid + string ("\\") + path;
      }
      
      HKEY  rootKey  = (*i).second;
      LONG  result   = ERROR_SUCCESS;
      
      if (0 != path.size ())
      {
        resultKey = open (rootKey, path, create_if_not_exist);
      }
      else
      {
        resultKey = rootKey;
      }  
    } // if (i != keyResolver.end ())
    else
    {
      throw std::exception ("w32_registry_node::queryParentKey (): bad parent key name");
    }
  } // if (0 != key.size () && 0 != path.size () && 0 != value.size ())
  else
  {
    throw std::exception ("w32_registry_node::queryParentKey (): bad parent key name");
  }

  return resultKey;
} // queryKey

} // namespace config {
} // namespace  commonlib {