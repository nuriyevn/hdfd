
#include "file_space.h"

#include <kclass/kstreams.h>

using namespace kstream;

namespace file_space {

size_t byte_array2file_clusters (const std::wstring& hex_aray, file_clusters_t& file_clusters)
{
    size_t result     = 0;
    size_t array_size = hex_aray.size () / 2;
    
    if (0 >= array_size)
        return result;
        
    unsigned char* array = new unsigned char [array_size];
    if (NULL != array)
    {
        array_size = hex2bin (hex_aray, array, array_size);
        result     = byte_array2file_clusters (array, array_size, file_clusters);
        delete[] array;
    }
     
    return result;
} // byte_array2file_clusters

size_t byte_array2file_clusters (unsigned char* array, size_t array_size, file_clusters_t& file_clusters)
{
    size_t size = file_clusters.size ();
    
    MemoryInputStream<unsigned char> mem_in (array, static_cast<int> (array_size));
    ObjectInputStream                obj_in (mem_in);
    file_custers_wrapper_t           file_custers_wrapper;
    
    if (true == obj_in.readObject (file_custers_wrapper) && 0 < file_custers_wrapper.get_clusters ().size ())
    {
        file_clusters.insert (file_clusters.end (), file_custers_wrapper.get_clusters ().begin (), file_custers_wrapper.get_clusters ().end ());
    }

    return file_clusters.size () - size;
} // byte_array2file_clusters

unsigned char* file_clusters2byte_array (const file_clusters_t& file_clusters, size_t& result_array_size)
{
    unsigned char*         array = NULL;
    file_custers_wrapper_t file_custers_wrapper (file_clusters);
    
    MemoryOutputStream<unsigned char> mem_out;
    ObjectOutputStream                obj_out (mem_out);
    
    result_array_size = 0;
    
    if (true == obj_out.writeObject (file_custers_wrapper))
    {
        array = new unsigned char [obj_out.size ()];
        if (NULL != array)
        {
            result_array_size = obj_out.size ();
            obj_out.toArray (array, obj_out.size ());
        }
    }
    
    return array;
} // file_clusters2byte_array

void free_byte_array (unsigned char* array)
{
    if (NULL != array)
        delete[] array;
} // free_byte_array


size_t hex2bin (const std::wstring& hex, unsigned char* bin, size_t bin_length)
{ 
  static unsigned char hexMap[] = {
    0, 1,  2,  3,  4,  5,  6,  7, 
    8, 9, 10, 11, 12, 13, 14, 15
  }; 
  
  const wchar_t* str        = hex.c_str ();
  size_t         str_length = hex.length ();
  
  if (bin_length < (str_length/2)) 
    return -1; 
  
  unsigned char* p = bin; 
  wchar_t        sym;
  
  for (size_t i=0; i < str_length; ++i)  
  { 
    sym = 0;
    if (L'0' <= *str && L'9' >= *str)
    {
      sym = hexMap [*str - L'0'];
    }
    else
    {
      if (L'a' <= *str && L'f' >= *str)
      {
        sym = hexMap [*str - 'a' + 10];
      }
      else
      {
        if (L'A' <= *str && L'F' >= *str)
          sym = hexMap [*str - 'A' + 10];
      }
    }
    
    if (!(i & 1))
    {
      *p = sym << 4;
    }  
    else
    {  
      *p += sym;
      ++p;
    }  
    
    ++str;
  } 

  return p - bin; 
} // hex2bin

} // namespace file_space

