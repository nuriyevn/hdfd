
#ifndef _ud_journal_info_type_h_
 #define _ud_journal_info_type_h_

#include <algorithm>

class journal_info_t;
//******************************************************************//

/** class journal_info_t
 *  содержит информацию о журнале:
 *   - тип журнала;
 *   - размер, занимаемый журналом на журнальном томе;
 *   - размер журнала (объем данных, которые можно поместить в журнал);
 *   - размер свободного места в журнале.
 */
class journal_info_t
{
  //
  // type definitions
  //
  public:

    /** struct JournalType
     *  содержит список типов журнала.
     */
    struct JournalType
    {
        enum t
        {
          TypeMin = -1,
          Unknown = 0,          ///< неизвестный тип журнала
          Mirror,               ///< \deprecated журнал типа "зеркало", журнал располагается на отдельном томе
          Limited,              ///< \deprecated журнал типа "зеркало с ограниченным размером", журнал располагается на отдельном томе
          Mirror_v1,            ///< журнал типа "зеркало v1", журнал располагается на отдельном томе
          Limited_v1,           ///< журнал типа "зеркало с ограниченным размером v1", журнал располагается на отдельном томе
          Limited_v2,           ///< журнал типа "файл с ограниченным размером", журнал располагается в файле на защищаемом томе
#ifdef __JOURNAL_HISTORY__
		  Mirror_v3,			///< журнал типа "зеркало с полными накоплениями", журнал располагаетя на отдельном томе
		  Limited_v3,			///< журнал типа "зеркало с ограниченным накоплениями", журнал располагается на отдельном томе
		  Limited_v4,			///< журнал типа "файл с ограниченными накоплениями", журнал располагается в файле на защищаемом томе
#endif
          TypeMax
        };
        
        typedef t journal_type_t;
    };

  //
  // methods
  //
  public:

    journal_info_t () 
     : m_type (JournalType::Unknown),
       m_systemSize (0),
       m_size (0),
       m_freeSize (0)
    {
      
    } // journal_info_t
    
    journal_info_t (const journal_info_t& right) 
     : m_type (right.m_type),
       m_systemSize (right.m_systemSize),
       m_size (right.m_size),
       m_freeSize (right.m_freeSize)
    {
      
    } // JournalInfo
    
    virtual ~journal_info_t () 
    {
    
    } // ~JournalInfo
    
    journal_info_t& operator= (const journal_info_t& right)
    {
        if (this != &right)
            journal_info_t (right).swap (*this);
    
        return *this;
    } // operator=

    void swap (journal_info_t& right)
    {
        std::swap (m_type,       right.m_type);
        std::swap (m_systemSize, right.m_systemSize);
        std::swap (m_size,       right.m_size);
        std::swap (m_freeSize,   right.m_freeSize);
    } // swap
    
    static const char* decodeType (JournalType::journal_type_t t)
    { 
      static const char* type [] = 
      {
        "Unknown",
        "Mirror",
        "Limited",
        "Mirror_v1",
        "Limited_v1",
        "Limited_v2"
#ifdef __JOUNAL_HISTORY__
		,
		"Mirror_v3",
		"Limited_v3",
		"Limited_v4"
#endif
      };
    
      return ((JournalType::TypeMax <= t) || (JournalType::TypeMin >= t)) ? type [0] : type [t];
    } // decodeMode

   
  //
  // data
  //
  public:
   JournalType::journal_type_t  m_type;         ///< тип журнала
   unsigned __int64             m_systemSize;   ///< размер, в байтах, занимаемый журналом на журнальном томе 
   unsigned __int64             m_size;         ///< размер журнала в байтах
   unsigned __int64             m_freeSize;     ///< размер, в байтах, свободного места в журнале
   
  protected:
  private:
}; // JournalInfo

#endif // _ud_journal_info_type_h_

