
#ifndef _ud_undoable_config_h_
 #define _ud_undoable_config_h_

#include <kclass/kbase.h>
#include <kclass/kutils.h>
#include <kclass/ksyncobjects.h>

#include <algorithm>
#include <string>
#include <map>

#include "volumerequestdispatcher.h"
#include "journalfactory.h"

namespace config {

struct undoable_config_t;
struct undoable_license_t;
//******************************************************************//

struct undoable_config_t
{
  //
  // type definitions
  //
  public:
    typedef s_ptr<VolumeRequestDispatcher>      ptr_to_vol_req_dispatcher;

  //
  // methods
  //
  public:
    undoable_config_t ()
    {
      
    } // undoable_config_t
   
    virtual ~undoable_config_t () 
    {
   
    } // ~undoable_config_t
   
  protected:
    void swap (undoable_config_t& right)
    {
//        std::swap (m_busy,                  right.m_busy);
        std::swap (m_safe_volume_name,      right.m_safe_volume_name);
        std::swap (m_journal_volume_name,   right.m_journal_volume_name);
        std::swap (m_safe_disk_name,        right.m_safe_disk_name);
        std::swap (m_journal_disk_name,     right.m_journal_disk_name);
        std::swap (m_journal_file_clusters, right.m_journal_file_clusters);
        std::swap (m_journal_file_name,     right.m_journal_file_name);
        std::swap (m_install_time,          right.m_install_time);
        //std::swap (m_journal_type,          right.m_journal_type);
        //std::swap (m_max_journal_size,      right.m_max_journal_size);
        std::swap (m_journal_factory,       right.m_journal_factory);
        std::swap (m_volume_req_dispatcher, right.m_volume_req_dispatcher);
    } // swap

  private:
    undoable_config_t (const undoable_config_t& right) 
     : 
//        m_busy (right.m_busy),
        m_safe_volume_name (right.m_safe_volume_name),
        m_journal_volume_name (right.m_journal_volume_name),
        m_safe_disk_name (right.m_safe_disk_name),
        m_journal_disk_name (right.m_journal_disk_name),
        m_journal_file_clusters (right.m_journal_file_clusters),
        m_journal_file_name (right.m_journal_file_name),
        m_install_time (right.m_install_time),
        //m_journal_type (right.m_journal_type),
        //m_max_journal_size (right.m_max_journal_size),
        m_journal_factory (right.m_journal_factory),
        m_volume_req_dispatcher (right.m_volume_req_dispatcher)
    {
      
    } // undoable_config_t
  
    undoable_config_t& operator= (const undoable_config_t& right)
    {
        if (this != &right)
            undoable_config_t (right).swap (*this);
        return *this;
    } // operator=

  //
  // data
  //
  public:
//    KInterlockedCounter         m_busy;
  
    std::wstring                m_safe_volume_name;
    std::wstring                m_journal_volume_name;
    std::wstring                m_safe_disk_name;
    std::wstring                m_journal_disk_name;
   
    std::wstring                m_journal_file_clusters;
    std::wstring                m_journal_file_name;
    
    unsigned __int64            m_install_time;
    
    JournalFactory              m_journal_factory;

    ptr_to_vol_req_dispatcher   m_volume_req_dispatcher;
    
    KInterlockedCounter         m_volume_created_counter;
    KSemaphore                  m_sync_init_timeout;

  protected:
  private:
}; // undoable_config_t

typedef s_ptr<undoable_config_t>                 ptr_to_undoable_config;
typedef std::hash_map<std::wstring, ptr_to_undoable_config> config_set_t;

struct undoable_license_t
{
    undoable_license_t ()
     : m_license (NULL), m_license_length (0)
    {
    }
    
    undoable_license_t (const undoable_license_t& right)
     : m_license (right.m_license), m_license_length (right.m_license_length)
    {
    }
    
    undoable_license_t& operator= (const undoable_license_t& right)
    {
        if (this != &right)
            undoable_license_t (right).swap (*this);
        return *this;
    } // operator=
    
    void swap (undoable_license_t& right)
    {
        std::swap (m_license,           right.m_license);
        std::swap (m_license_length,    right.m_license_length);
    } // swap
    
    ptr_to_byte_array           m_license;
    size_t                      m_license_length;
}; // undoable_license_t

struct undoable_customer_t
{
    undoable_customer_t ()
     : m_id (NULL), m_id_length (0)
    {
    }
    
    undoable_customer_t (const undoable_customer_t& right)
     : m_id (right.m_id), m_id_length (right.m_id_length)
    {
    }
    
    undoable_customer_t& operator= (const undoable_customer_t& right)
    {
        if (this != &right)
            undoable_customer_t (right).swap (*this);
        return *this;
    } // operator=
    
    void swap (undoable_customer_t& right)
    {
        std::swap (m_id,           right.m_id);
        std::swap (m_id_length,    right.m_id_length);
    } // swap
    
    ptr_to_byte_array           m_id;
    size_t                      m_id_length;
}; // undoable_customer_t

size_t 
    get_user_id_byte_array (
        const std::wstring& user_id, 
        unsigned __int64 last_write_time, 
        ptr_to_byte_array& result_array
    );

} // namespace config {
    
#endif // _ud_undoable_config_h_

