
#ifndef _CONFIG_W32_REGISTRY_NODE_H_
 #define _CONFIG_W32_REGISTRY_NODE_H_

#include <windows.h>

#include "inode.h"

using namespace std;

namespace  commonlib {
namespace config {

class w32_registry_node;


class w32_registry_node : public node
{
  //
  // types
  //
  public:
  protected:
  private:

  //
  // methods
  //
  public:
   explicit w32_registry_node (HKEY openedKey, bool close_after_use = true);
   explicit w32_registry_node (const string& keyName, bool create_if_not_exist);
            w32_registry_node (const string& parentKeyName, const string& name, bool create_if_not_exist);
            w32_registry_node (const w32_registry_node& parentKey, const string& name, bool create_if_not_exist);
            w32_registry_node (HKEY parentKey, const string& name, bool create_if_not_exist = true);
   virtual ~w32_registry_node ();
   
   virtual  void       close ();

   virtual  void       deleteValue (const string& name);
   virtual  bool       checkValue (const string& name);
   virtual  void       deleteNode (const string& name);
   virtual  bool       checkNode (const string& name);

   virtual  void       setString (const string& name, const string& value);
   virtual  void       setString (const string& name, const string& value, DWORD type);
   virtual  string     getString (const string& name) const;

   virtual  void       setBool (const string& name, bool value);
   virtual  bool       getBool (const string& name) const;
   
   virtual  void       setInt (const string& name, int value);
   virtual  int        getInt (const string& name) const;

   virtual  void       setUInt (const string& name, unsigned int value);
   virtual  unsigned int getUInt (const string& name) const;

   virtual  void       setBinary (const string& name, const unsigned char* buffer, size_t bufSize); 
   virtual  size_t     getBinary (const string& name, unsigned char* buffer, size_t bufSize) const;

//   virtual  PtrToINode getNode (const string& name, bool create_if_not_exist);
   
            unsigned __int64
                       get_node_last_write_time () const;
   
            const HKEY getNativeKey () const { return m_key; };
            
  protected:
            HKEY       open (const HKEY parentKey, const string& name, bool create_if_not_exist);
            HKEY       queryKey (const string& data, HANDLE processId, bool create_if_not_exist);

  private:
  
  //
  // data
  //
  public:
  protected:
   HKEY   m_key;
   bool   m_close_after_use;

  private:
    static void cascadeDelete(HKEY hKey);
}; // W32RegistryNode

} // namespace config {
} // namespace  commonlib {

#endif // _CONFIG_W32_REGISTRY_NODE_H_