//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     circlequeue.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:11:58 2004
//  
// Revision History:
//  
////

#ifndef __CIRCLE_QUEUE_HPP
 #define __CIRCLE_QUEUE_HPP

#include    <string.h>
//#include "../csynchroobjects/ccriticalsection.h"
//#include "../csynchroobjects/clocker.h"

#include "../ccriticalsection/ccriticalsection.h"
#include "../clocker/clocker.h"

template <class T> class CircleQueue;
//******************************************************************//

#define     DEFAULT_QUEUE_SIZE         100
#define     CD_FROM_CIRCLE_BUF         0
#define     CD_TO_CIRCLE_BUF           1

#define __CIRCLE_QUEUE_LOCK

#ifdef __CIRCLE_QUEUE_LOCK
 #define CQ_LOCKER  CLocker locker(&m_SynchroObject);
 #define CQ_LOCK    m_SynchroObject.Lock();
 #define CQ_UNLOCK  m_SynchroObject.UnLock();
#else // !__CIRCLE_QUEUE_LOCK
 #define CQ_LOCKER  
 #define CQ_LOCK    
 #define CQ_UNLOCK  
#endif //__CIRCLE_QUEUE_LOCK


template <class T>
class CircleQueue
{
  public:
  
   explicit    CircleQueue();
   virtual    ~CircleQueue();

   bool        Open(int nBufferSize = DEFAULT_QUEUE_SIZE);
   bool        Close();
          
   bool        Push(T* t, int& ElCount);
   //bool        Push(T *t, int ElCount);
   bool        Push(T* t);

   bool        Pop(T* t, int& ElCount);
   bool        Get(T* t,  int& ElCount);
   bool        GetAt(T *t, int& ElCount, int ElIndex);
   bool        SetAt(T* t, int& ElCount, int ElIndex);
   bool        IsEmpty();
   int         GetQueueSize() const;
   int         GetFreeSize() const;
   bool        ReduceQueueSize(int NewQueueSize);
   int         GetSize();
   bool        SetSize(int BufSize);
   bool        ResetBuffer();
   bool        FlushBuffer();
   T*          GetTail();
   T*          GetHead();
   bool        Find(T* t, int nCount, int& nReturnIndex);
   bool        CopyBlockFromQueue(CircleQueue<T>& rQueue, int& nCount, int nStartPos = 0);

  private:
//   CircleQueue(const CircleQueue& orig) {};
//   CircleQueue& operator=(CircleQueue& rhs) {};
   bool        CopyBlock(int Direct, T* CircleBuf, T* t, int ElCount);
   T*          Shift(T* Ptr, int ShiftSize);


  private:    
   int         BufferSize;
   T*          Buffer;
   T*          EndBuf;
   T*          Tail;
   T*          Head;
   int         FreeSpace;
   int         FilledSpace;
   mutable CCriticalSection m_SynchroObject;
};


template <class T>
CircleQueue<T>::CircleQueue()
{
  Buffer = NULL;
  ResetBuffer();
};

template    <class T>
CircleQueue<T>::~CircleQueue()
{
   Close();     
};

template <class T>
bool CircleQueue<T>::Open(int nBufferSize)
{
  CQ_LOCKER;

  Close();

  return SetSize(nBufferSize);
};

template <class T>
bool CircleQueue<T>::Close()
{
  CQ_LOCKER;

  return ResetBuffer();
};

template <class T>
bool CircleQueue<T>::SetSize(int BufSize)
{
  CQ_LOCKER;

  if (BufSize <= 0)
    return false;

  T    *Buf;
  Buf = new T[BufSize];
  if (Buf == NULL)
    return false;

  ResetBuffer();

  Buffer = Buf;
  BufferSize = BufSize;
  EndBuf = Buffer + BufferSize;

  return FlushBuffer();
};

template <class T>
bool CircleQueue<T>::ResetBuffer()
{
  CQ_LOCKER;

  if (Buffer != NULL)
    delete[] Buffer;
  Buffer = NULL;
  BufferSize = 0;
  EndBuf = NULL;
  Tail = NULL;
  Head = NULL;
  FreeSpace = 0;
  FilledSpace = 0;

  return true;
};

template <class T>
bool CircleQueue<T>::FlushBuffer()
{
  CQ_LOCKER;

  if (Buffer == NULL) 
    return false;

  memset(Buffer, 0, BufferSize * sizeof(T));

  Tail        = Buffer; 
  Head        = Buffer;
  FreeSpace   = BufferSize;
  FilledSpace = 0;

  return true;
};

template <class T>
bool CircleQueue<T>::Push(T *t, int &ElCount)
{
  CQ_LOCKER;

  if (Buffer == NULL) 
    return false;

  if (ElCount <= 0 || t == NULL) 
    return false;

  if (ElCount > BufferSize)
    ElCount = BufferSize;

  CopyBlock(CD_TO_CIRCLE_BUF, Head, t, ElCount);

  if (FreeSpace < ElCount)
  {
    Tail      = Shift(Tail, ElCount - FreeSpace);
    Head      = Tail;
    FreeSpace = 0;
  }
  else
  {                
    Head       = Shift(Head, ElCount);
    FreeSpace -= ElCount;
  }
  FilledSpace     = BufferSize - FreeSpace;

  return true; 
};
/*
template    <class T>
bool    CircleQueue<T>::Push(T *t, int _ElCount)
{
        int     ElCount;

        Lock();
        if (Buffer == NULL) 
        {
          UnLock();
          return false;
        }

        ElCount = _ElCount;
        if( ElCount <= 0 || t == NULL ) 
            {
                UnLock();
                return false;
            }
        if( ElCount > BufferSize )
            { 
                UnLock();
                return false; 
            }        
        CopyBlock(CD_TO_CIRCLE_BUF, Head, t, ElCount);
        if( FreeSpace < ElCount )
            {
                Tail      = Shift(Tail, ElCount - FreeSpace);
                Head      = Tail;
                FreeSpace = 0;
            }
        else
            {                
                Head       = Shift(Head, ElCount);
                FreeSpace -= ElCount;
            }
        FilledSpace = BufferSize - FreeSpace;
        return true; 
};
*/
template  <class T>
bool CircleQueue<T>::Push(T *t)
{
  int     ElCount;
  ElCount = 1;

  return Push(t, ElCount);
};

template <class T>
int CircleQueue<T>::GetQueueSize() const 
{
  CQ_LOCKER;

  return FilledSpace; 
};

template <class T>
int CircleQueue<T>::GetFreeSize() const
{
  CQ_LOCKER;

  return FreeSpace; 
}

template <class T>
T* CircleQueue<T>::GetTail()
{
  CQ_LOCKER;

  return Tail;
}

template <class T>
T* CircleQueue<T>::GetHead()
{
  CQ_LOCKER;

  return Head;
}


template <class T>
bool CircleQueue<T>::Get(T *t, int &ElCount)
{
  CQ_LOCKER;

  if (Buffer == NULL) 
    return false;

  if (ElCount <= 0 || t == NULL) 
    return false;
  if (ElCount > FilledSpace)
    ElCount = FilledSpace;

  CopyBlock(CD_FROM_CIRCLE_BUF, Tail, t, ElCount);

  return true; 
};

template <class T> 
bool CircleQueue<T>::GetAt(T *t, int& ElCount, int ElIndex)
{
  CQ_LOCKER;

  if (Buffer == NULL) 
    return false;
  if (ElIndex < 0 || ElIndex >= FilledSpace || t == NULL) 
    return false;
  if (ElCount > (FilledSpace-ElIndex))
    ElCount = FilledSpace-ElIndex;

  T *Ptr = Shift(Tail, ElIndex);

  CopyBlock(CD_FROM_CIRCLE_BUF, Ptr, t, ElCount);

  return true; 
};

template <class T>
bool CircleQueue<T>::CopyBlockFromQueue(CircleQueue<T>& rQueue, int& nCount, int nStartPos)
{
  CQ_LOCKER;

  if (Buffer == NULL) 
    return false;

  bool bRes = false;

  T* pData = new T[nCount];
  if (pData != NULL)
  {
    if (rQueue.GetAt(pData, nCount, nStartPos) == true)
    {
      bRes = Push(pData, nCount);
    }
    delete[] pData;
  }

  return bRes;
}

template <class T>
bool CircleQueue<T>::IsEmpty()
{
  CQ_LOCKER;

  bool bEmpty = false;
  if (FilledSpace == 0)
    bEmpty = true;

  return bEmpty;
};

template <class T>
bool CircleQueue<T>::ReduceQueueSize(int NewQueueSize)
{
  CQ_LOCKER;

  int     ElCount;

  if (Buffer == NULL) 
    return false;

  if (
      NewQueueSize < 0 ||
      NewQueueSize > BufferSize ||
      NewQueueSize > FilledSpace
     )
    return false;

  ElCount      = FilledSpace - NewQueueSize;
  
  Tail         = Shift(Tail, ElCount);      
  FreeSpace   += ElCount;
  FilledSpace  = BufferSize - FreeSpace;

  return true;
};

template <class T>
bool CircleQueue<T>::Pop(T* t, int &ElCount)
{
  CQ_LOCKER;

  if (Buffer == NULL) 
    return false;

  if (ElCount <= 0 || t == NULL)  
    return false;

  if (ElCount > FilledSpace)
    ElCount = FilledSpace;

  CopyBlock(CD_FROM_CIRCLE_BUF, Tail, t, ElCount);

  Tail         = Shift(Tail, ElCount);      
  FreeSpace   += ElCount;
  FilledSpace  = BufferSize - FreeSpace;

  return true; 
};

template <class T>
bool CircleQueue<T>::Find(T* t, int nCount, int& nReturnIndex)
{
  CQ_LOCKER;
  bool bRes = false;
  int nIndex = 0;
  int nSaveCount = nCount;
  T*  pData = Tail;
  T*  pToken = t;

  nReturnIndex = nIndex;
  if (Buffer == NULL) 
    return false;

  if (t == NULL || nCount == 0)
    return false;

  while (pData != Head)
  {
    if (pData == EndBuf)
      pData = Buffer;

    if (*pData == *pToken)
    {
      ++pToken;
      --nCount;
    }
    else
    {
      pToken = t;
      nCount = nSaveCount;
    }

    if (nCount == 0)
    {
      ++nIndex;
      nReturnIndex = nIndex-nSaveCount;
      bRes = true;
      break;
    }

    ++nIndex;
    ++pData;
  }

  return bRes;
}

template <class T> 
bool CircleQueue<T>::SetAt(T* t, int& ElCount, int ElIndex)
{
  CQ_LOCKER;

  if (Buffer == NULL) 
    return false;

  if (ElIndex < 0 || ElIndex >= FilledSpace || t == NULL) 
    return false;
  if (ElCount > (FilledSpace-ElIndex))
    ElCount = FilledSpace-ElIndex;

  T* Ptr = Shift(Tail, ElIndex);
  CopyBlock(CD_TO_CIRCLE_BUF, Ptr, t, ElCount);

  return true; 
};

template <class T> 
int CircleQueue<T>::GetSize()
{
  CQ_LOCKER;

  return BufferSize;
};

//
// Private functions - NOT LOCKED !!!!!!!!!!!!!!!!!!!!!
//

template <class T>
bool CircleQueue<T>::CopyBlock(int Direct, T* CircleBuf, T* Buf, int ElCount)
{
  T       *Src1, *Dst1, *Src2, *Dst2;
  int     Size1, Size2;

  if (CircleBuf + ElCount < EndBuf)
  {
    Size1 = ElCount;
    Size2 = 0;    
  }
  else
  {
    Size1 = EndBuf  - CircleBuf;
    Size2 = ElCount - Size1;
  }

  switch (Direct)
  {
     case CD_FROM_CIRCLE_BUF:
     {
          Src1 = CircleBuf;
          Dst1 = Buf;
          Src2 = Buffer;
          Dst2 = Buf + Size1;
          break;  
     }
     case CD_TO_CIRCLE_BUF:
     {
          Src1 = Buf;
          Dst1 = CircleBuf;
          Src2 = Buf + Size1;
          Dst2 = Buffer;
          break;  
     }
     default:
          return false;
  }

  memcpy(Dst1, Src1, Size1 * sizeof(T));        

  if (Size2 == 0)
    return true;

  memcpy(Dst2, Src2, Size2 * sizeof(T));

  return true;
}

template <class T>
T* CircleQueue<T>::Shift(T* Ptr, int ShiftSize)
{
  int Size = (Ptr + ShiftSize) - (Buffer + BufferSize);

  if (Size <= 0)
    return Ptr + ShiftSize;

  return Buffer + Size;                
};

#endif  //__CIRCLE_QUEUE_HPP





