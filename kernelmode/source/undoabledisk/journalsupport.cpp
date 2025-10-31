//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     journalsupport.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:13:34 2004
//  
// Revision History:
//  
////

#include "journalsupport.h"

#if (_USER_MODE_ || _CONSOLE || _WINDOWS)
 using namespace tests;
#else
 using namespace kclass;
#endif //(_USER_MODE_ || _CONSOLE || _WINDOWS) 

NTSTATUS JournalSupport::queryBlockInfo (BlockInfo& block, unsigned __int64 maskSize, unsigned __int64 startIndex, unsigned char* table, unsigned __int64 tableSize, unsigned __int64 bytesPerSector)
{
  unsigned __int64 tableSizeByBits = tableSize * SIZE_OF_WORD;
  
  block.m_presentInJournal = false;
  
  kassert (NULL != table);
  if (NULL == table)
    return STATUS_INSUFFICIENT_RESOURCES;
  
  if (startIndex >= tableSizeByBits)
    return STATUS_INSUFFICIENT_RESOURCES;
  //check whether mask size does not exceed the current window
  if (maskSize > (tableSizeByBits - startIndex))
    maskSize = (tableSizeByBits - startIndex);  

  unsigned __int64 result = getBlockSize (table, maskSize, startIndex, block.m_presentInJournal);
  //if (result != maskSize)
    block.m_size = static_cast <ULONG> (result * bytesPerSector);
    
  return STATUS_SUCCESS;
} // queryBlockInfo

unsigned __int64 JournalSupport::getBlockSize (unsigned char* maskArray, unsigned __int64 maskSize, unsigned __int64 startIndex, bool& presentInJournal)
{
  maskArray = maskArray + startIndex/SIZE_OF_WORD;
  
  register unsigned __int64 result = 0;
  register unsigned char    value  = static_cast<unsigned char> (MASK_OF_WORD >> ((startIndex - SIZE_OF_WORD*(startIndex/SIZE_OF_WORD)))); // 0x80 >> startFirstIndex;
  register unsigned char    mask   = value;
  register unsigned char    valueInit = 0;
  
  value = (*maskArray) & value;
  
  presentInJournal = false;
  if (0 != value)
  {
    valueInit        = MASK_OF_WORD;
    presentInJournal = true; // if (maskArray[0][startIndex's bit] == 1) presentInJournal = true; in other words: if bit in startIndex position is 1 then presentInJournal = true;
  }  
  
  //check whether all other bits same as bit in startIndex position.
  //in other words if we have maskArray[startIndex bit] == 1, next following bits should be 1, until the end of maskSize[whole block], presentInJournal = true case;
  //if we have maskArray[startIndex bit] == 0, next following bits should be 0, until the end of maskSize[whole block], presentInJournal = false case;
  while (0 == (((*maskArray) & mask) ^ value) && result < maskSize)
  { 
    mask  = mask>>1;
    value = value>>1;
    if (0 == mask)
    {
      mask  = MASK_OF_WORD;
      value = valueInit;
      ++maskArray;
    }  
    ++result;  
  }
  
  //if result will be less than maskSize,
  //then not whole block of bits is homogeneous bits
  return result;
} // getBlockSize

void JournalSupport::markUsedBlock (unsigned char* maskArray, unsigned __int64 maskSize, unsigned __int64 startIndex)
{
  maskArray = maskArray + startIndex/SIZE_OF_WORD;

  register unsigned __int64 startFirstIndex = (startIndex - SIZE_OF_WORD*(startIndex/SIZE_OF_WORD));
  register unsigned char value;

  if ((SIZE_OF_WORD-startFirstIndex) < maskSize)
  {
    value = static_cast<unsigned char> (VALUE_OF_WORD<<startFirstIndex);
    value = static_cast<unsigned char> (value>>startFirstIndex);
    maskSize -= (SIZE_OF_WORD-startFirstIndex);
    *maskArray |= value;
    ++maskArray;
    startFirstIndex = 0;
  }

  if (SIZE_OF_WORD <= maskSize)
  {
    memset (maskArray, VALUE_OF_WORD, static_cast <size_t> (maskSize/SIZE_OF_WORD));
    maskArray = maskArray + maskSize/SIZE_OF_WORD;
    maskSize = maskSize % SIZE_OF_WORD;
  }

  if (maskSize != 0)
  {
    value = static_cast<unsigned char> (VALUE_OF_WORD<<startFirstIndex);
    value = static_cast<unsigned char> (value>>startFirstIndex);
    startFirstIndex += maskSize;
    value = static_cast<unsigned char> (value>>(SIZE_OF_WORD-startFirstIndex));
    value = static_cast<unsigned char> (value<<(SIZE_OF_WORD-startFirstIndex));
    *maskArray |= value;
  }
} // markUsedBlock

void JournalSupport::markFreeBlock (unsigned char* maskArray, unsigned __int64 maskSize, unsigned __int64 startIndex)
{
  maskArray = maskArray + startIndex/SIZE_OF_WORD;

  register unsigned __int64 startFirstIndex = (startIndex - SIZE_OF_WORD*(startIndex/SIZE_OF_WORD));
  register unsigned char value;

  if ((SIZE_OF_WORD-startFirstIndex) < maskSize)
  {
    value = static_cast<unsigned char> (VALUE_OF_WORD<<startFirstIndex);
    value = static_cast<unsigned char> (value>>startFirstIndex);
    maskSize -= (SIZE_OF_WORD-startFirstIndex);
    *maskArray &= ~value;
    ++maskArray;
    startFirstIndex = 0;
  }

  if (SIZE_OF_WORD <= maskSize)
  {
    memset (maskArray, 0, static_cast <size_t> (maskSize/SIZE_OF_WORD));
    maskArray = maskArray + maskSize/SIZE_OF_WORD;
    maskSize = maskSize % SIZE_OF_WORD;
  }

  if (maskSize != 0)
  {
    value = static_cast<unsigned char> (VALUE_OF_WORD<<startFirstIndex);
    value = static_cast<unsigned char> (value>>startFirstIndex);
    startFirstIndex += maskSize;
    value = static_cast<unsigned char> (value>>(SIZE_OF_WORD-startFirstIndex));
    value = static_cast<unsigned char> (value<<(SIZE_OF_WORD-startFirstIndex));
    *maskArray &= ~value;
  }
} // markFreeBlock


