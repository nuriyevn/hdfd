#include "mirror_history.h"

#include <kclass/klogging.h>

using namespace kclass;

mirror_history::mirror_history (
	ptr_to_journal_volume& journal_volume,
	ptr_to_safe_volume& safe_volume,
	const unsigned long& history_counter,
	const unsigned long& history_system_size)
	: m_history_system_size(history_system_size),
	  m_history_counter(history_counter)
{
	//Some assertions cheking
	kassert ((m_history_counter < m_history_system_size && m_history_system_size > 1)
	 || (m_history_system_size == 1 && m_history_system_size == 1));

	if ((m_history_counter < m_history_system_size && m_history_system_size > 1)
	 || (m_history_system_size == 1 && m_history_system_size == 1))
	{
		LARGE_INTEGER offsetToHistory; 
		offsetToHistory.QuadPart = 0; //Journal histories begin from start of the volume.
		//ptr_to_wchar_array description (new wchar_t[250]);

#ifdef __JOURNAL_HISTORY__
		//Create first history
		PtrToIJournal m_journal = PtrToIJournal (new mirror_journal
				(journal_volume, safe_volume, offsetToHistory));
		
		if (false == pushHistory (m_journal, offsetToHistory/*, description */))
DbgPrintMain(("\nmirror_history::mirror_history (): pushHistory failed.\n"));
#endif
	}	
}

bool mirror_history::initHistories(
	ptr_to_journal_volume& journal_volume,
	ptr_to_safe_volume& safe_volume,
	const LARGE_INTEGER& sizeofSecondJournalGap)
{
	bool result = false;

	//initHistories () should not be called when single history case
	kassert (m_history_counter < m_history_system_size && m_history_system_size > 1);
	if (m_history_counter < m_history_system_size && m_history_system_size > 1)
	{
		ptr_to_mirror_journal m_journal = m_mirror_journals.back();
		kassert (true == IsValidSPtr (m_journal));

		LARGE_INTEGER offsetToHistory;
		offsetToHistory.QuadPart = m_journal->systemSize().QuadPart + sizeofSecondJournalGap.QuadPart;

		//Initialization of other histories + new history
		for (unsigned long index = 0; index < m_history_counter; index++)
		{

#ifdef __JOURNAL_HISTORY__
			PtrToIJournal m_journal = PtrToIJournal (new mirror_journal
				(journal_volume, safe_volume, offsetToHistory));

			//_TODO_ : how to properly pass unicode string in kernel.
			pushHistory (m_journal, offsetToHistory/*, description*/);

			offsetToHistory.QuadPart += m_journal->systemSize().QuadPart;
#endif

		}
	}
	return result;
}

mirror_history::~mirror_history()
{
}

bool mirror_history::pushHistory(PtrToIJournal& m_journal,
	const LARGE_INTEGER& offsetToHistory)
{
	bool result = true;
	kassert (m_history_counter <= m_history_system_size);
	if (m_history_counter <= m_history_system_size)
	{
		//_TODO_ : is it safe to reinterpret casting from ptr_to_mirror_journal to PtrToIJournal
		m_mirror_journals.push_back(reinterpret_cast<ptr_to_mirror_journal&>(m_journal));
	}
	else
		result = false;
	return result;
}

NTSTATUS mirror_history::read(void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp)
{
	NTSTATUS status = STATUS_INVALID_PARAMETER;
	ptr_to_mirror_journal ptr_last_journal = m_mirror_journals.back();
	//_TODO_ : check validity of ptr_last_journal;
	//_TODO_ : check validity of the parameters
	kassert ( true == IsValidSPtr (ptr_last_journal));

	if (true == IsValidSPtr (ptr_last_journal))
		status = ptr_last_journal->read(buffer, numberOfBytesToRead, startingOffset, originalIrp);

	return status;
}

NTSTATUS mirror_history::write(void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp)
{
	NTSTATUS status = STATUS_INVALID_PARAMETER;
	ptr_to_mirror_journal ptr_last_journal = m_mirror_journals.back();
	//_TODO_ : check validity of ptr_last_journal;
	//_TODO_ : check validity of the input parameters
	kassert ( true == IsValidSPtr (ptr_last_journal));

	if (true == IsValidSPtr (ptr_last_journal))
		status = ptr_last_journal->write(buffer, numberOfBytesToRead, startingOffset, originalIrp);
	
	return status;
}

bool mirror_history::isReady ()
{
	bool result = true;
	
	if (!(m_history_system_size == 1 && m_history_counter == 1)
	 && !(m_history_counter < m_history_system_size))
		result = false;
	
	for (mirror_journal_list_t::iterator it = m_mirror_journals.begin();
		it != m_mirror_journals.end(); ++it)
	{
		if (false == IsValidSPtr((*it)))
			return false;
		result = result && (*it)->isReady();
	}

	return result;
}

bool mirror_history::continueJournal()
{
	bool result = false;
	kassert (m_history_counter <= m_history_system_size);
	if (m_history_counter <= m_history_system_size)
	{
		ptr_to_mirror_journal _mirror_journal = m_mirror_journals.back();
		kassert ( true == IsValidSPtr (_mirror_journal));
		if (true == IsValidSPtr (_mirror_journal))
			result = _mirror_journal->continueJournal();
	}
	return result;
}

bool mirror_history::commit ()
{
	bool result = false;
	kassert (m_history_counter <= m_history_system_size);
	if (m_history_counter <= m_history_system_size)
	{
		ptr_to_mirror_journal& _mirror_journal = m_mirror_journals.back();
		kassert (true == IsValidSPtr (_mirror_journal));
		if (true == IsValidSPtr (_mirror_journal))
			result = _mirror_journal->commit();
	}
	return result;
}

bool mirror_history::rollback ()
{
	bool result = false;
	kassert (m_history_counter <= m_history_system_size);
	if (m_history_counter <= m_history_system_size)
	{
		ptr_to_mirror_journal& _mirror_journal = m_mirror_journals.back();
		kassert (true == IsValidSPtr (_mirror_journal));
		if (true == IsValidSPtr (_mirror_journal))
			result =  _mirror_journal->rollback ();
	}
	return result;
}

LARGE_INTEGER mirror_history::systemSize() const
{
	LARGE_INTEGER result;
	kassert (m_history_counter <= m_history_system_size);
	if (m_history_counter <= m_history_system_size)
	{
		ptr_to_mirror_journal _mirror_journal = m_mirror_journals.back();
		kassert (true == IsValidSPtr (_mirror_journal));
		if (true == IsValidSPtr (_mirror_journal))
			result = _mirror_journal->systemSize ();
	}
	return result;
}
LARGE_INTEGER mirror_history::size() const
{
	LARGE_INTEGER result;
	kassert (m_history_counter <= m_history_system_size);
	if (m_history_counter <= m_history_system_size)
	{
		ptr_to_mirror_journal _mirror_journal = m_mirror_journals.back();
		kassert (true == IsValidSPtr (_mirror_journal));
		if (true == IsValidSPtr (_mirror_journal))
			result = _mirror_journal->size ();
	}
	return result;
}
LARGE_INTEGER mirror_history::freeSize() const
{
	LARGE_INTEGER result;
	kassert (m_history_counter <= m_history_system_size);
	if (m_history_counter <= m_history_system_size)
	{
		ptr_to_mirror_journal _mirror_journal = m_mirror_journals.back();
		kassert (true == IsValidSPtr (_mirror_journal));
		if (true == IsValidSPtr (_mirror_journal))
			result = _mirror_journal->freeSize ();
	}
	return result;
}

bool mirror_history::rollbackToHistory(unsigned long historyIndex)
{
	bool result = false;
	// Checking parameters.
	if (historyIndex > m_history_counter)
		return false;
	
	if (m_history_system_size == 1) // single history case
	{
		kassert ( m_history_counter == 1 );
		if (m_history_counter == 1)
		{	
			ptr_to_mirror_journal mirror_journal = m_mirror_journals.back();
			mirror_journal->rollback();
			m_mirror_journals.pop_back();
		}
	}
	else if (m_history_system_size > 1) //multiple history case
	{
		kassert(historyIndex <= m_history_system_size);
		if (historyIndex <= m_history_system_size)
		{
			while (m_mirror_journals.size() > historyIndex)
			{
				ptr_to_mirror_journal mirror_journal = m_mirror_journals.back();
				mirror_journal->rollback();
				m_mirror_journals.pop_back();
			}
		}
	}	
	
	return result;
}

bool mirror_history::xorovod(unsigned char *data, const LARGE_INTEGER& dataSize,
							unsigned char *data2, const LARGE_INTEGER& dataSize2,
							unsigned char *output, const LARGE_INTEGER& outputSize)
{
	bool result = false;

	kassert (dataSize.QuadPart == dataSize2.QuadPart 
		&& dataSize.QuadPart == outputSize.QuadPart);

	if (dataSize.QuadPart == dataSize2.QuadPart 
		&& dataSize.QuadPart == outputSize.QuadPart)
	{
		// _TODO_ : fast way of XORing
		for (size_t i = 0; i < dataSize.QuadPart; ++i)
		{
			output[i] = data[i] ^ data2[i];
		}
		result = true;
	}	
	return result;
}

bool mirror_history::continueHistory()
{
	
	bool result = true;
	/*
	ptr_to_mirror_journal m_journal = ;
		pushHistory (m_journal, )

	if (m_history_counter > m_history_system_size)
	{
		//_TODO_ :Show message to the use: because of decision has not been taken
		// The last history has been rewrited  (show history name).
	}
	else (historyCountr <= history)
	{
		if (historyIndex == historySystemCount)
		{
			//_TODO_ : Show message to the user: This is last history. 
			// You will have to chose whether to rollback or commit.
		}
	}*/
	return result;
}

bool mirror_history::commitAllHistory ()
{
	bool result = false;
	/*
	if (m_history_system_size > 1)
	{
		result = rollbackToHistory(m_history_counter);
	}
	else
		result = rollbackToHistory(1);
	*/
	return result;
}

/*
unsigned long mirror_history::findPrevHistory(unsigned long historyFrom, 
	LARGE_INTEGER sectorNumber, void *sectorData, const LARGE_INTEGER& sectorSize)
{
	return 0;
}

NTSTATUS mirror_history::new_read(void *output, LARGE_INTEGER outputSize)
{
	void *data = NULL, *dataPrev = NULL;
	LARGE_INTEGER dataSize, dataPrevSize;
	dataSize.QuadPart = 0; dataPrevSize.QuadPart = 0;

	unsigned long nHistory = findPrevHistory(
		m_history_system_size, Nsec, 
		void *data, const LARGE_INTEGER& dataSize);
	unsigned long nHistoryPrev;
	kassert (nHistory == 0);
	if (nHistory == 0)
	{	
		//nHistoryPrev = nHistory;
		//nHistory = -1;
		
		//Swap pointers
		//void *temp = data;
		//data = dataPrev;
		//dataPrev = temp;
		//Swap data sizes
		//LARGE_INTEGER ltemp = dataSize;
		//dataSize = dataPrevSize;
		//dataPrevSize = ltemp;
		
		// _TODO_ : proper FAST memory NULLing.
		LARGE_INTEGER i; i.QuadPart = 0;
		for (i.QuadPart = 0; i.QuadPart < dataSize.QuadPart; i.QuadPart++) 
		{
			unsigned char* udataPrev = dataPrev;
			udata = 0;
		}
	}
	else
	{
		nHistoryPrev =  findPreviousHistory(nHistory, Nsec, dataPrev, dataPrevSize);
	}
}*/
