
#ifndef _KERNEL_MODE_UD_JOURNAL_FACTORY_H_
 #define _KERNEL_MODE_UD_JOURNAL_FACTORY_H_

#include <kclass/kbase.h>

#include <algorithm>

#include "ijournal.h"
#ifdef __JOURNAL_HISTORY__
#include "ihistory.h"
#include "mirror_history.h"
#endif
#include "journal.h"
#include "limitedjournal.h"
#include "mirror_journal.h"
#include "limited_journal.h"
#include "journal_volume.h"
#include "safevolume.h"
#include "journalinfo.h"
#include "file_journal_volume.h"


using namespace kclass;

class JournalFactory;
//******************************************************************//

class JournalFactory
{
  //
  // type definitions
  //
  public:
#ifdef __JOURNAL_HISTORY__
	typedef s_ptr<IHistory>								PtrToIHistory;
#endif
	
    typedef s_ptr<IJournal>                             PtrToIJournal;
    typedef s_ptr<SafeVolume>                           PtrToSafeVolume;
    typedef s_ptr<journal_volume>                       PtrToJournalVolume;
    typedef JournalInfo::JournalType::journal_type_t    JournalType;
    typedef s_ptr<wstring>                              ptr_to_wstring;

  //
  // methods
  //
  public:
    static JournalFactory& default_instance ();
    
                         JournalFactory ();
                         JournalFactory (JournalFactory::JournalType journalType, unsigned __int64 journalSize, bool is_active_first_start);
                         JournalFactory (const JournalFactory& right);
    JournalFactory&      operator= (const JournalFactory& right);
    virtual             ~JournalFactory () {};
  
    JournalType          getJournalType () const;
    unsigned __int64     getJournalSize () const;
    bool                 isActiveFirstStart () const;

    void                 setJournalType (JournalType type);
    void                 setJournalSize (unsigned __int64 size);
    void                 setActiveFirstStart (bool is_active_first_start);
    
    PtrToIJournal        createJournal (PtrToJournalVolume& journalVolume, PtrToSafeVolume& safeVolume);

#ifdef __JOURNAL_HISTORY__
	PtrToIJournal        createJournal (PtrToJournalVolume& journalVolume, PtrToSafeVolume& safeVolume,
		unsigned long historyCounter, unsigned long historySystemSize);
#endif		
    
  protected:
    void swap (JournalFactory& right)
    {
        std::swap (m_journalType,           right.m_journalType);
        std::swap (m_journalSize,           right.m_journalSize);
        std::swap (m_is_active_first_start, right.m_is_active_first_start);
    } // swap                            

  private:
    
    

  private:

  //
  // data
  //
  public:
  protected:
  private:
    static JournalFactory m_default_factory;
  
    JournalType      m_journalType;
    unsigned __int64 m_journalSize;
    bool             m_is_active_first_start;
}; // JournalFactory

#endif // _KERNEL_MODE_UD_JOURNAL_FACTORY_H_


