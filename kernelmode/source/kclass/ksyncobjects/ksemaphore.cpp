
#include "ksemaphore.h"

using namespace kclass;

KSemaphore::KSemaphore ()
 : KDispatchObject ()
{
  m_pLock = new KSEMAPHORE;
  if (m_pLock != NULL)
    KeInitializeSemaphore (m_pLock, 0, MAXLONG);
} // KSemaphore

/*!
    \param count - начальное состояние семафора.
    \param limit - максимальное значение семафора.
*/
KSemaphore::KSemaphore (IN LONG count, IN LONG limit)
 : KDispatchObject()
{
  m_pLock = new KSEMAPHORE;
  if (m_pLock != NULL)
    KeInitializeSemaphore (m_pLock, count, limit);
} // KSemaphore

KSemaphore::~KSemaphore ()
{
  if (NULL != m_pLock)
  {
    delete m_pLock;
    m_pLock = NULL;
  }
} // KSemaphore

NTSTATUS KSemaphore::UnLock (IN void* pUserContext)
{
  if (NULL != m_pLock)
  {
    KeReleaseSemaphore (
      m_pLock,
      0,       // No priority boost
      1,       // Increment semaphore by 1
      FALSE    // No WaitForXxx after this call
    );

    return STATUS_SUCCESS;
  }

  return STATUS_UNSUCCESSFUL;
} // UnLock

void* KSemaphore::GetSyncObject ()
{
  return m_pLock;
} // GetSyncObject

/*!
    \return true если счетчик семафора больше 0, иначе false.
*/
bool KSemaphore::IsSignaled ()
{
  LONG res = 0;

  if (NULL != m_pLock)
    res = KeReadStateSemaphore (m_pLock);

  return (0 < res);
} // IsSignaled

LONG KSemaphore::get_state ()
{
  LONG res = -1;

  if (NULL != m_pLock)
      res = KeReadStateSemaphore (m_pLock);

  return res;
} // get_state

NTSTATUS KSemaphore::release (long count, bool is_wait)
{
  if (NULL != m_pLock)
  {
    KeReleaseSemaphore (
      m_pLock,
      0,                                 // No priority boost
      count,                             // Increment semaphore by count
      (true == is_wait) ? TRUE : FALSE   // WaitForXxx after this call?
    );

    return STATUS_SUCCESS;
  }

  return STATUS_UNSUCCESSFUL;
} // UnLock
