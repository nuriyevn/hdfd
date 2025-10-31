//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ifilemmap.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: cb@smtp.ru) Tue Jan  6 10:16:35 2004
//  
// Revision History:
//  
////

#ifndef _INTERFACE_FILE_MEMORY_MAPPING_H_
 #define _INTERFACE_FILE_MEMORY_MAPPING_H_
 
namespace commonlib {

namespace mmap {


class IFileMMap
{
  //
  // types
  //
  public:
  protected:
  private:

  //
  // methods
  //
  public:
            IFileMMap () {};
   virtual ~IFileMMap () {};
   
   virtual  void      close ()                                                  = 0;
   virtual  void*     map (void* start, size_t length, unsigned __int64 offset) = 0;
   virtual  void      unmap (size_t length)                                     = 0;
   
   virtual  size_t            viewSize ()                                       = 0;
   virtual  unsigned __int64  viewOffset ()                                     = 0;
   

  protected:
               IFileMMap (const IFileMMap& right) {};
   IFileMMap& operator= (const IFileMMap& right) { return *this; }

  private:
  
  //
  // data
  //
  public:
  protected:
  private:
}; // IFileMMap

} // namespace mmap {

} // namespace commonlib {

#endif // _INTERFACE_FILE_MEMORY_MAPPING_H_