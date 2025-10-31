
#ifndef _kernel_mode_limited_mask_table_h_
 #define _kernel_mode_limited_mask_table_h_

#include <kclass/kbase.h>
#include <kclass/ksyncobjects.h>

#include <kclass/kstreams.h>

#include "journal_volume.h"

#include "mask_table.h"

#include <list>

using namespace kstream;
using namespace kclass;

class limited_mask_table;
class limited_mask_window;
//******************************************************************//

class limited_mask_table : public mask_table, public enable_shared_from_this
{
  //
  // type definitions
  //
  public:
//    typedef s_ptr<JournalVolume>                 ptr_to_journal_volume;
        
  protected:
    typedef s_ptr<limited_mask_window>            ptr_to_limited_mask_window;
    typedef std::list<ptr_to_limited_mask_window> windows_list_t;
    
    class State : public ISerializable 
    {
      public:
        struct Const
        {
            enum c
            { 
              Signature = 0x44cc44cc,
              Version   = 0x10002000
            };
            
            typedef c type_t;
        };
       
      public:
        State ()
            : m_sygn (Const::Signature),
              m_version (Const::Version),
              m_index_of_free_cluster (0)
        {
        } // State
       
        State (const State& right)
            : m_sygn (right.m_sygn),
              m_version (right.m_version),
              m_index_of_free_cluster (right.m_index_of_free_cluster)
        {
        } // State
       
        virtual ~State ()
        {
        } // ~State
       
        State& operator= (const State& right)
        {
            if (this != &right)
            {
                this->~State ();
                new (this) State (right);
            }
            return *this;
        } // operator=
       
        virtual int sizeofObject (IDataType& stream) const
        {
            int sizeofObject = 0;
       
            sizeofObject += stream.sizeofUInt ();      // m_sygn
            sizeofObject += stream.sizeofUInt ();      // m_version  
            sizeofObject += stream.sizeofULong ();     // m_indexOfFreeCluster
          
            return sizeofObject;
        } // sizeObject
       
        virtual bool readObject (IObjectInputStream& stream)
        {
            m_sygn = static_cast <Const::type_t> (stream.readUInt ());
            if (Const::Signature != m_sygn)
            {
                m_sygn = Const::Signature;
                return false;
            }  

            m_version = static_cast <Const::type_t> (stream.readUInt ());
            if (Const::Version != m_version)
            {
                m_version = Const::Version;
                return false;
            } 
             
            m_index_of_free_cluster = stream.readULong ();
             
            return true;
        } // readObject   
       
        virtual bool writeObject (IObjectOutputStream& stream) const
        {
            stream.writeUInt (m_sygn);
            stream.writeUInt (m_version);
            stream.writeULong (m_index_of_free_cluster);
            return true;
        } // writeObject
      
      public:
        Const::type_t m_sygn;
        Const::type_t m_version;
        volatile unsigned long m_index_of_free_cluster;
        //volatile unsigned __int64 m_index_of_free_cluster;
    }; // State
   
  //
  // methods
  //
  public:
   
    limited_mask_table (ptr_to_journal_volume& journal_volume, const LARGE_INTEGER& offset_to_table, unsigned __int64 max_journal_size, unsigned __int64 safe_volume_size);
    virtual ~limited_mask_table ();
    
    bool                   is_ready () const;
    ptr_to_mask_window     acquire_mask_window (unsigned __int64 disk_offset, unsigned __int64 disk_size);
    void                   release_mask_window (ptr_to_mask_window& mask_window);
    
    unsigned __int64       get_system_size () const;
    unsigned __int64       get_free_data_size () const;
    
    ptr_to_journal_volume  get_journal_volume ();
    
    unsigned __int64       get_bits_offset () const;
    unsigned __int64       get_addr_offset () const;
    unsigned __int64       get_data_offset () const;
//    unsigned __int64       get_size () const;

    unsigned __int64       get_bytes_per_sector () const;
    unsigned __int64       get_addr_cluster_size () const;
    
    unsigned __int64       get_cluster_size () const;
    unsigned __int64       get_data_area_size () const;
    unsigned __int64       get_bits_table_size () const;
    
    unsigned long          acquire_new_cluster_index ();
    unsigned long          release_new_cluster_index ();
    
    void                   reset_state ();
    NTSTATUS               read_state ();
    NTSTATUS               flush_state ();
    
    unsigned __int64       disk_offset2mask_sector_index (unsigned __int64 disk_offset);
    unsigned __int64       disk_size2mask_sector_count (unsigned __int64 disk_offset, unsigned __int64 disk_size);
    unsigned __int64       disk_offset2mask_offset (unsigned __int64 disk_offset);
    unsigned __int64       disk_size2mask_size (unsigned __int64 disk_offset, unsigned __int64 disk_size);
    
    cross_type_t           get_cross_type (unsigned __int64 disk_offset1, unsigned __int64 disk_size1, unsigned __int64 disk_offset2, unsigned __int64 disk_size2);
                                                    
  protected:
    cross_type_t           get_cross_type (const limited_mask_window& mask_window, unsigned __int64 disk_offset, unsigned __int64 disk_size);
    cross_type_t           get_cross_type_mask (unsigned __int64 mask_offset1, unsigned __int64 mask_size1, unsigned __int64 mask_offset2, unsigned __int64 mask_size2);
    
    NTSTATUS               read_state (State& state, ULONG state_size, const LARGE_INTEGER& offset, unsigned __int64 bytes_per_sector);
    NTSTATUS               write_state (const State& state, ULONG state_size, const LARGE_INTEGER& offset, unsigned __int64 bytes_per_sector);
    
    void                   move_to_cache (ptr_to_mask_window& mask_window);
    ptr_to_mask_window     get_from_cache (unsigned __int64 mask_offset, unsigned __int64 mask_size);

  private:
    limited_mask_table (const limited_mask_table& right) 
        : m_is_ready (right.m_is_ready),
          m_offset_to_table (right.m_offset_to_table), 
          m_max_journal_size (right.m_max_journal_size),
          m_safe_volume_size (right.m_safe_volume_size),
          m_bytes_per_sector (right.m_bytes_per_sector)
    {
    };
    
    limited_mask_table& operator= (const limited_mask_table& /*right*/) { return *this; };

  private:

  //
  // data
  //
  public:
  protected:
    bool                   m_is_ready;
    ptr_to_journal_volume  m_journal_volume;
    const LARGE_INTEGER    m_offset_to_table;
    const unsigned __int64 m_max_journal_size;
    const unsigned __int64 m_safe_volume_size;
    const unsigned __int64 m_bytes_per_sector;
    
    unsigned __int64       m_cluster_size;
    unsigned __int64       m_bits_table_size;
    unsigned __int64       m_addr_table_size;
    unsigned __int64       m_control_area_size;
    unsigned __int64       m_data_area_size;
    unsigned __int64       m_full_journal_size;
    
    LARGE_INTEGER          m_offset_to_control_area;
    LARGE_INTEGER          m_offset_to_data_area;
    LARGE_INTEGER          m_offset_to_bits_table;
    LARGE_INTEGER          m_offset_to_addr_table;
    
    windows_list_t         m_mask_windows;
    windows_list_t         m_mask_windows_cache;
    
    State                  m_state;
    
  private:
    mutable KMutex         m_sync;
}; // mirror_mask_table

typedef s_ptr<limited_mask_table>   ptr_to_limited_mask_table;

#endif // _kernel_mode_limited_mask_table_h_


