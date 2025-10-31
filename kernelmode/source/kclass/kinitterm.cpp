//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kinitterm.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:54 2004
//  
// Revision History:
//  
////

#include "kinitterm.h"

/*
#pragma data_seg(".CRT$XCA")
_PVFV __xc_a[] = { NULL };


#pragma data_seg(".CRT$XCZ")
_PVFV __xc_z[] = { NULL };

#pragma data_seg()  // reset //

#pragma comment(linker, "/merge:.CRT=.data")
*/

#ifdef _WIN64 
  #pragma section(".CRT$XCA", read) 
#endif 


#pragma data_seg(".CRT$XCA") 
_PVFV __xc_a[] = { NULL }; 


#ifdef _WIN64 
  #pragma section(".CRT$XCZ", read) 
#endif 


#pragma data_seg(".CRT$XCZ") 
_PVFV __xc_z[] = { NULL }; 


#pragma data_seg() 


// now merge all .CRT into proper data section 
// 
#ifdef _WIN64 
  #pragma comment(linker, "/merge:.CRT=.rdata") 
#else 
  #pragma comment(linker, "/merge:.CRT=.data") 
#endif 

typedef void (__cdecl *_PVFV)(void);

//
//C++ static construction on AMD 64?
//Yep, we have.  For x86 you would do something like this, right?
//
//#pragma data_seg(".CRT$XCA")
//void (*___StartInitCalls__[1])(void)={0};
//
//For IA64/AMD64 you need something like this to accomplish the same:
//
//#pragma section(".CRT$XCA",long,read)
//__declspec(allocate(".CRT$XCA")) void (*___StartInitCalls__[1])(void)={0};
//

void __cdecl _initterm ( _PVFV * pfbegin, _PVFV * pfend )
{
  /*
   * walk the table of function pointers from the bottom up, until
   * the end is encountered.  Do not skip the first entry.  The initial
   * value of pfbegin points to the first valid entry.  Do not try to
   * execute what pfend points to.  Only entries before pfend are valid.
   */
  while ( pfbegin < pfend )
  {
    // if current table entry is non-NULL, call thru it.
    if ( *pfbegin != NULL )
      (**pfbegin)();
    ++pfbegin;
  }
} // _initterm

static _PVFV *  pf_atexitlist = 0;
static unsigned max_atexitlist_entries = 0;
static unsigned cur_atexitlist_entries = 0;

void __cdecl _atexit_init ( void )
{
  pf_atexitlist = static_cast <_PVFV *> (kcalloc (32, sizeof(_PVFV*)));
  if (NULL != pf_atexitlist)
    max_atexitlist_entries = 32;
} // _atexit_init

int __cdecl atexit ( _PVFV func )
{
  int ret = -1;

  if ( cur_atexitlist_entries < max_atexitlist_entries )
  {
    pf_atexitlist[cur_atexitlist_entries++] = func; 
    ret = 0;
  }
  else
  {
    unsigned max_atexitlist_entries_new = 32;
    if (0 != max_atexitlist_entries)
      max_atexitlist_entries_new = max_atexitlist_entries * 2;
    _PVFV * pf_atexitlist_new = static_cast <_PVFV *> (kcalloc (max_atexitlist_entries_new, sizeof(_PVFV*)));
    if (NULL != pf_atexitlist_new)
    {
      if (NULL != pf_atexitlist)
      {
        memcpy (pf_atexitlist_new, pf_atexitlist, max_atexitlist_entries * sizeof(_PVFV*));
        kfree (pf_atexitlist);
      }

      max_atexitlist_entries = max_atexitlist_entries_new;
      pf_atexitlist = pf_atexitlist_new;
      ret = atexit ( func );
    }
  }

  return ret;
} // atexit

void __cdecl _callterm ( _PVFV * pfbegin, _PVFV * pfend )
{
  /*
   * do _onexit/atexit() terminators
   * (if there are any)
   *
   * These terminators MUST be executed in reverse order (LIFO)!
   *
   */
  while ( pfbegin < pfend )
  {
    --pfend;
    // if current table entry is non-NULL, call thru it.
    if ( *pfend != NULL )
      (**pfend)();
  }
} // _callterm

void __cdecl _DoExit ( void )
{
  if ( cur_atexitlist_entries )
  {
    _callterm(  pf_atexitlist,
                // Use ptr math to find the end of the array
                pf_atexitlist + cur_atexitlist_entries );
  }
} // _DoExit





