
#ifndef _ud_volume_pair_type_h_
 #define _ud_volume_pair_type_h_

#include "volume_info.h"

class volume_pair_t;
//******************************************************************//

/** class volume_pair_t
 *  содержит информацию о защищаемом и журнальном томах.
 */
class volume_pair_t
{
  //
  // type definitions
  //
  public:

  //
  // methods
  //
  public:

    volume_pair_t () 
    {
      
    } // VolumePair
   
    volume_pair_t (const volume_pair_t& right) 
     : m_safeVolume (right.m_safeVolume),
       m_journalVolume (right.m_journalVolume)
    {
      
    } // volume_pair_t
   
    virtual ~volume_pair_t () 
    {
   
    } // ~VolumePair
   
    volume_pair_t& operator= (const volume_pair_t& right)
    {
        if (this != &right)
            volume_pair_t (right).swap (*this);
   
        return *this;
    } // operator=
    
    void swap (volume_pair_t& right)
    {
        m_safeVolume.swap (right.m_safeVolume);
        m_journalVolume.swap (right.m_journalVolume);
    } // swap

  //
  // data
  //
  public:
   volume_info_t   m_safeVolume;        ///< информация о защищаемом томе 
   volume_info_t   m_journalVolume;     ///< информация о журнальном томе 
   
  protected:
  private:
}; // volume_pair_t

#endif // _ud_volume_pair_type_h_

