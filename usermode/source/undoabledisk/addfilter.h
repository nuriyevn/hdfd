//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     addfilter.h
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

#ifndef _UNDOABLE_DISK_ADD_FILTER_H_
 #define _UNDOABLE_DISK_ADD_FILTER_H_
 
#include <string>

using namespace std;

void 
    PrintDeviceNames (
    );

bool 
    InstallFilter (
        const string& infFilePath, 
        const string& _safeVolume, 
        const string& _journalVolume, 
        const string& _safeDisk, 
        const string& _journalDisk, 
        const string& journalType, 
        const string& journalSize, 
        const string& journal_file_name, 
        bool silence, 
        const string& param
    );
    
bool 
    simple_install_filter (
        const string& infFilePath, 
        bool silence, 
        const string& param
    );

void 
    test_journal_file_read (
        const string& safe_volume
    );

#endif //_UNDOABLE_DISK_ADD_FILTER_H_
