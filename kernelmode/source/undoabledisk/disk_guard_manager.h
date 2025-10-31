
#ifndef _KERNEL_MODE_DISK_GUARD_MANAGER_H_
 #define _KERNEL_MODE_DISK_GUARD_MANAGER_H_

#include <kclass/kbase.h>
#include <kclass/ksyncobjects.h>

#include <string>
#include <functional>
#include <algorithm>
#include <map>


#include "diskguard.h"

using namespace kclass;
using namespace std;

//******************************************************************//

class disk_guard_manager
{
  //
  // type definitions
  //
  public:
    typedef 
        s_ptr<DiskGuard>                
            ptr_to_disk_guard;
    typedef 
        std::hash_map<std::wstring, ptr_to_disk_guard> 
            disk_guard_set_t;
    typedef 
        std::hash_map<std::wstring, std::wstring> 
            disk_name_resolver_t;

  protected:
    struct tolower : public unary_function<wchar_t, wchar_t>
    {
        wchar_t operator () (wchar_t sym) 
        { 
            return static_cast <wchar_t> (::tolower (sym));
        }
    };
  
  
  private:

  //
  // methods
  //
  public:
    disk_guard_manager ();
   ~disk_guard_manager ();

    void                add_volume (const wstring& volume_link_name, const wstring& volume_device_name);
    void                create_guard (const wstring& volume_device_name);
    ptr_to_disk_guard   get_disk_guard (const wstring& volume_device_name) const;
   
  protected:
    disk_guard_manager (const disk_guard_manager& rigth) {}
    disk_guard_manager& operator= (const disk_guard_manager& right) { return *this; } // operator=

  private:


  //
  // data
  //
  public:
  protected:
    disk_name_resolver_t        m_disk_name_resolver; // m_disk_name_resolver [volume_device_name] = disk_link_name
    disk_guard_set_t            m_guards;
    mutable KMutex              m_sync;
   
  private:
}; // disk_guard_manager


#endif // _KERNEL_MODE_DISK_GUARD_MANAGER_H_



