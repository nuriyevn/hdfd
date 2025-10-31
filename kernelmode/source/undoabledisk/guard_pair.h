
#ifndef _ud_guard_pair_type_h_
 #define _ud_guard_pair_type_h_

#include "guard_info.h"

class guard_pair_t;
//******************************************************************//

/** class guard_pair_t
 *  содержит информацию о защищаемых дисках, на которых расположены защищаемые и журнальные тома.
 *  если оба тому (защищаемый и журнальный) находятся на одном диске, то данный класс содержит 
 *  описание только одного диска.
 */
class guard_pair_t
{
  //
  // type definitions
  //
  public:

  //
  // methods
  //
  public:

    guard_pair_t () 
    {
      
    } // GuardPair
    
    guard_pair_t (const guard_pair_t& right) 
     : m_safeDiskGuard (right.m_safeDiskGuard),
       m_journalDiskGuard (right.m_journalDiskGuard)
    {
      
    } // GuardPair
    
    virtual ~guard_pair_t () 
    {
    
    } // ~GuardPair

    guard_pair_t& operator= (const guard_pair_t& right)
    { 
        if (this != &right)
            guard_pair_t (right).swap (*this);
        return *this;
    } // operator=
   
  protected:
    void swap (guard_pair_t& right)
    {
        m_safeDiskGuard.swap (right.m_safeDiskGuard);
        m_journalDiskGuard.swap (right.m_journalDiskGuard);
    } // swap

  //
  // data
  //
  public:
   guard_info_t   m_safeDiskGuard;          ///< информация о диске, на котором находится защищаемый том
   guard_info_t   m_journalDiskGuard;       ///< информация о диске, на котором находится журнальный том
   
  protected:
  private:
}; // guard_pair_t

#endif // _ud_guard_pair_type_h_

