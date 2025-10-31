
#include "journalfactory.h"

JournalFactory JournalFactory::m_default_factory;

JournalFactory::JournalFactory () 
    : m_journalType (JournalInfo::JournalType::Unknown),
      m_journalSize (0)
{

} // JournalFactory

JournalFactory::JournalFactory (JournalFactory::JournalType journalType, unsigned __int64 journalSize, bool is_active_first_start) 
    : m_journalType (journalType),
      m_journalSize (journalSize),
      m_is_active_first_start (is_active_first_start)
{

} // JournalFactory

JournalFactory::JournalFactory (const JournalFactory& right)
    : m_journalType (right.m_journalType),
      m_journalSize (right.m_journalSize),
      m_is_active_first_start (right.m_is_active_first_start)
{

} // JournalFactory

JournalFactory& JournalFactory::operator= (const JournalFactory& right)
{
    if (this != &right)
        JournalFactory (right).swap (*this);
    return *this;
} // operator=
    
JournalFactory& JournalFactory::default_instance ()
{
    return m_default_factory;
} // default_instance

JournalFactory::JournalType JournalFactory::getJournalType () const
{
    return m_journalType;
} // getJournalType

unsigned __int64 JournalFactory::getJournalSize () const
{
    return m_journalSize;
} // getJournalSize

bool JournalFactory::isActiveFirstStart () const
{
    return m_is_active_first_start;
} // isActiveFirstStart

void JournalFactory::setJournalType (JournalType type)
{
    m_journalType = type;
} // setJournalType

void JournalFactory::setJournalSize (unsigned __int64 size)
{
    m_journalSize = size;
} // setJournalSize

void JournalFactory::setActiveFirstStart (bool is_active_first_start)
{
    m_is_active_first_start = is_active_first_start;
} // setActiveFirstStart

JournalFactory::PtrToIJournal JournalFactory::createJournal (PtrToJournalVolume& journalVolume, PtrToSafeVolume& safeVolume)
{
    switch (m_journalType)
    {
        case JournalInfo::JournalType::Mirror:
            return PtrToIJournal (new Journal (journalVolume, safeVolume));
        case JournalInfo::JournalType::Limited:     
            return PtrToIJournal (new LimitedJournal (journalVolume, safeVolume, m_journalSize));
        case JournalInfo::JournalType::Mirror_v1:
            return PtrToIJournal (new mirror_journal (journalVolume, safeVolume));
        case JournalInfo::JournalType::Limited_v1:
            return PtrToIJournal (new limited_journal (journalVolume, safeVolume, m_journalSize));
        case JournalInfo::JournalType::Limited_v2:
            return PtrToIJournal (new limited_journal (journalVolume, safeVolume, m_journalSize));
    }

    return PtrToIJournal (NULL);
} // createJournal

#ifdef __JOURNAL_HISTORY__
JournalFactory::PtrToIJournal JournalFactory::createJournal (PtrToJournalVolume& journalVolume, PtrToSafeVolume& safeVolume,
	unsigned long historyCounter, unsigned long historySystemSize)
{
    switch (m_journalType)
    {
        case JournalInfo::JournalType::Mirror:
            return PtrToIJournal (new Journal (journalVolume, safeVolume));
        case JournalInfo::JournalType::Limited:     
            return PtrToIJournal (new LimitedJournal (journalVolume, safeVolume, m_journalSize));
        case JournalInfo::JournalType::Mirror_v1:
            return PtrToIJournal (new mirror_journal (journalVolume, safeVolume));
        case JournalInfo::JournalType::Limited_v1:
            return PtrToIJournal (new limited_journal (journalVolume, safeVolume, m_journalSize));
        case JournalInfo::JournalType::Limited_v2:
            return PtrToIJournal (new limited_journal (journalVolume, safeVolume, m_journalSize));

		case JournalInfo::JournalType::Mirror_v3:
		{
			PtrToIHistory ihistory = PtrToIHistory (new mirror_history (journalVolume, safeVolume, historyCounter, historySystemSize));
			// _TODO_ : does reinterpret cast is proper in this case?
			return reinterpret_cast<PtrToIJournal&>(ihistory);
		}

    }

    return PtrToIJournal (NULL);
} // createJournal
#endif //__JOURNAL_HISTORY__