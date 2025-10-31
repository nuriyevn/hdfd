
#ifndef _ud_auth_info_h_
 #define _ud_auth_info_h_

#include <algorithm>
#include <string>

struct auth_info_t;
//******************************************************************//

/** struct auth_info_t
 *  содержит информацию для авторизации клиента при выполнении запросов, направляемых драйверу защиты.
 */
struct auth_info_t
{
  //
  // type definitions
  //
  public:

  //
  // methods
  //
  public:
    auth_info_t () 
    {
      
    } // AuthenticationInfo
   
    auth_info_t (const auth_info_t& right) 
     : m_password (right.m_password)
    {
      
    } // AuthenticationInfo
   
    virtual ~auth_info_t () 
    {
   
    } // ~auth_info
   
    auth_info_t& operator= (const auth_info_t& right)
    {
        if (this != &right)
            auth_info_t (right).swap (*this);
        return *this;
    } // operator=

  protected:
    void swap (auth_info_t& right)
    {
        //m_password.swap (right.m_password);
        str_swap (m_password, right.m_password);
    } // swap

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
    std::string      m_password;        ///< пароль, используемый для подтверждения привелегий клиента 
   
  protected:
  private:
}; // auth_info_t

#endif // _ud_auth_info_h_

