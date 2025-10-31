
#ifndef _km_undoabledisk_file_space_h_
 #define _km_undoabledisk_file_space_h_

#include <list>

#include <kclass/kstreams.h>

using namespace kstream;

namespace file_space {

struct file_cluster_info_t
{
    file_cluster_info_t (unsigned __int64 offset, unsigned __int64 size)
        : m_offset (offset),
          m_size (size)
    {
    }
    
    bool operator< (const file_cluster_info_t& right) const
    {
        return (m_offset < right.m_offset);
    } // operator<
    
    unsigned __int64 m_offset;
    unsigned __int64 m_size;
}; // struct file_cluster_info_t

typedef std::list<file_cluster_info_t> file_clusters_t;

class file_custers_wrapper_t : public ISerializable
{
  //
  // type definitions
  //
  private:
    struct signature
    {
        enum s
        {
            value = 0x77636663 // 'cfcw' = 0x63666377
        };
    }; // struct signature

    typedef signature::s signature_t;

  //
  // methods
  //
  public:
    file_custers_wrapper_t ()
        : m_sign (signature::value)
    {
    
    } // file_custers_wrapper_t

    explicit file_custers_wrapper_t (const file_clusters_t& file_clusters)
        : m_sign (signature::value),
          m_file_clusters (file_clusters)
    {
    
    } // file_custers_wrapper_t
    
    file_clusters_t& get_clusters ()
    {
        return m_file_clusters;
    } // get_clusters
    
    virtual int sizeofObject (IDataType& stream) const
    {
        int sizeofObject = 0;
    
        sizeofObject += stream.sizeofUInt ();     // size of sign
        sizeofObject += sizeofInt64 (stream);     // number of clusters

        size_t number_of_clusters = m_file_clusters.size ();
        if (0 < number_of_clusters)
        {
            int size_of_block = kstream::sizeofUInt64 (stream) + kstream::sizeofUInt64 (stream); // size of file_cluster_info_t structure
            sizeofObject += (size_of_block * static_cast<int> (number_of_clusters));
        }
    
        return sizeofObject;
    } // sizeObject
    
    virtual bool readObject (IObjectInputStream& stream)
    {
        m_sign = static_cast <signature_t> (stream.readUInt ());
        if (signature::value != m_sign)
        {
            m_sign = signature::value;
            return false;
        }  
      
        unsigned __int64 number_of_clusters = readUInt64 (stream);
        //unsigned __int64 number_of_clusters = 1;
        if (0 < number_of_clusters)
        {
            for (unsigned __int64 i = 0; i < number_of_clusters; ++i)
            {
                unsigned __int64 offset = readUInt64 (stream);
                unsigned __int64 size   = readUInt64 (stream);
                m_file_clusters.push_back (file_cluster_info_t (offset, size));
            }
        }
    
        return true;
    } // readObject
    
    virtual bool writeObject (IObjectOutputStream& stream) const
    {
        stream.writeUInt (m_sign);

        unsigned __int64 number_of_clusters = m_file_clusters.size ();
        if (0 < number_of_clusters)
        {
            writeUInt64 (stream, number_of_clusters);
            for (file_clusters_t::const_iterator i = m_file_clusters.begin (); i != m_file_clusters.end (); ++i)
            {
                writeUInt64 (stream, (*i).m_offset);
                writeUInt64 (stream, (*i).m_size);
            }
        }

        return true;
    } // writeObject

  //
  // data
  //
  public:
  protected:
    signature_t     m_sign;
    file_clusters_t m_file_clusters;
}; // class file_custers_wrapper_t

size_t         byte_array2file_clusters (const std::wstring& hex_aray, file_clusters_t& file_clusters);
size_t         byte_array2file_clusters (unsigned char* array, size_t array_size, file_clusters_t& file_clusters);
unsigned char* file_clusters2byte_array (const file_clusters_t& file_clusters, size_t& result_array_size);
void           free_byte_array (unsigned char* array);

size_t         hex2bin (const std::wstring& hex, unsigned char* bin, size_t bin_length);
} // namespace file_space

#endif // _km_undoabledisk_file_space_h_
