
#ifndef _ud_volume_info_type_h_
 #define _ud_volume_info_type_h_

#include <string>
#include <algorithm>

class volume_info_t;
//******************************************************************//

/** class volume_info_t
 *  содержит информацию о томе.
 */
class volume_info_t
{
  //
  // type definitions
  //
  public:

  //
  // methods
  //
  public:

    volume_info_t () 
     : m_size (0)
    {
      
    } // volume_info_t
    
    volume_info_t (const volume_info_t& right) 
     : m_name (right.m_name),
       m_size (right.m_size)
    {
      
    } // volume_info_t
    
    virtual ~volume_info_t () 
    {
    
    } // ~volume_info_t
    
    volume_info_t& operator= (const volume_info_t& right)
    {
        if (this != &right)
            volume_info_t (right).swap (*this);

        return *this;
    } // operator=
   
    void swap (volume_info_t& right)
    {
        //m_name.swap (right.m_name);
        str_swap (m_name, right.m_name);

        std::swap (m_size, right.m_size);
    } // swap

  protected:
    void str_swap (std::string& left, std::string& right)
    {
        std::swap (left, right);

//        std::string tmp (left.c_str (), left.length ());
//
//        left.assign (right.c_str (), right.length ());
//        right.assign (tmp.c_str (), tmp.length ());
    } // str_swap
   
  //
  // data
  //
  public:
    std::string       m_name;   ///< имя тома, например \\Device\\HarddiskVolume1 
    unsigned __int64  m_size;   ///< размер тома в байтах 
   
  protected:
  private:
}; // volume_info_t

#endif // _ud_volume_info_type_h_

