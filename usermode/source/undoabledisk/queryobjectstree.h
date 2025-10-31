//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     queryobjectstree.h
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

#ifndef _NT_NATIVE_QUERY_OBJECT_TREE_H_
 #define _NT_NATIVE_QUERY_OBJECT_TREE_H_
 
#include <string>
#include <list>

using namespace std;

namespace ntobj {

typedef list<wstring>  StringList;

enum ObjectTypeIndex
{
  Any = 0,
  Driver,
  Device,
  SymbolicLink
};

static const wchar_t* ObjectType [] = 
{
  NULL,     
  L"Driver",     
  L"Device",
  L"SymbolicLink"
};

enum TransformType
{
  Nothing = 0,
  Toupper,
  Tolower
};

size_t  QueryXxx (const wstring& rootDir, StringList& objectNameList, const ObjectTypeIndex typeIndex, TransformType transformType = Nothing);
size_t  QueryXxx (const wstring& rootDir, StringList& objectNameList, const wchar_t* type, TransformType transformType = Nothing);
wstring QuerySymLinkTarget (const wstring& symLinkFullName, TransformType transformType = Nothing);

} // namespace ntobj

#endif //_NT_NATIVE_QUERY_OBJECT_TREE_H_
