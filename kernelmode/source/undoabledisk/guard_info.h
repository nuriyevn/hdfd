
#ifndef _ud_guard_info_type_h_
 #define _ud_guard_info_type_h_

#include <algorithm>
#include <string>

class guard_info_t;
//******************************************************************//

/** class guard_info_t
 *  содержит информацию о диске.
 */
class guard_info_t
{
  //
  // type definitions
  //
  public:

  //
  // methods
  //
  public:

    guard_info_t () 
    {
      
    } // GuardInfo
    
    guard_info_t (const guard_info_t& right) 
     : m_name (right.m_name)
    {
      
    } // GuardInfo
    
    virtual ~guard_info_t () 
    {
    
    } // ~GuardInfo
    
    guard_info_t& operator= (const guard_info_t& right)
    {
        if (this != &right)
            guard_info_t (right).swap (*this);
        return *this;
    } // operator=

    void swap (guard_info_t& right)
    {
        //m_name.swap (right.m_name);
        str_swap (m_name, right.m_name);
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
   std::string   m_name;    ///< им€ диска, например \\Device\\Harddisk0\\DR0
   
  protected:
  private:
}; // guard_info_t

#endif // _ud_guard_info_type_h_

