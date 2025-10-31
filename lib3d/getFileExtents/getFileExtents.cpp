///////////////////////////////////////////////////////////////////////////////
//
//	(C) Copyright 2003 Hollis Technology Solutions
//	All Rights Reserved
//
//	Hollis Technology Solutions
//	94 Dow Road
//	Hollis, NH 03049
//	info@hollistech.com
//
//! @file
//
///////////////////////////////////////////////////////////////////////////////
#include "stdafx.h"
#include "fileTranslation.h"
#define TEST_RESET 0

void usage()
{
    printf("Usage: getFileExtents filename [fileOffset length]\n");
}

void
PrintError(
    DWORD dwLastError,
    char * string
    )
{
    HMODULE hModule = NULL; // default to system source
    LPSTR MessageBuffer;
    DWORD dwBufferLength;

    DWORD dwFormatFlags = FORMAT_MESSAGE_ALLOCATE_BUFFER |
        FORMAT_MESSAGE_IGNORE_INSERTS |
        FORMAT_MESSAGE_FROM_SYSTEM ;
    //
    // If dwLastError is in the network range, 
    //  load the message source.
    //
    if(dwLastError >= NERR_BASE && dwLastError <= MAX_NERR) {
        hModule = LoadLibraryEx(
            TEXT("netmsg.dll"),
            NULL,
            LOAD_LIBRARY_AS_DATAFILE
            );

        if(hModule != NULL)
            dwFormatFlags |= FORMAT_MESSAGE_FROM_HMODULE;
    }
    //
    // Call FormatMessage() to allow for message 
    //  text to be acquired from the system 
    //  or from the supplied module handle.
    //
    if(dwBufferLength = FormatMessageA(
        dwFormatFlags,
        hModule, // module to get message from (NULL == system)
        dwLastError,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), // default language
        (LPSTR) &MessageBuffer,
        0,
        NULL
        ))
    {
        //
        // Output message string
        //
        printf("%s: %s\n", string, MessageBuffer);
        //
        // Free the buffer allocated by the system.
        //
        LocalFree(MessageBuffer);
    }

    //
    // If we loaded a message source, unload it.
    //
    if(hModule != NULL)
        FreeLibrary(hModule);
}

int main(int argc, char* argv[])
{

    if ((argc != 2) && (argc != 4)) {
        usage();
        return 0;
    }

    DWORD error = NO_ERROR;
    LONGLONG fileOffset = 0;
    LONGLONG recordLength = 0;
    
    char * filename = argv[1];
    if (argc == 4) {

        char * stopstring;

        fileOffset = _strtoi64(argv[2], &stopstring, 0);
        error = GetLastError();
        switch(error) {
        case NO_ERROR:
            break;
        case ERANGE:
        default:
            usage();
            return 0;
        }

        recordLength = _strtoi64(argv[3], &stopstring, 0);
        error = GetLastError();
        switch(error) {
        case NO_ERROR:
            break;
        case ERANGE:
        default:
            usage();
            return 0;
        }
    }

    PVOID translation = initFileTranslation(filename, true);

    if (!translation) {
        PrintError(GetLastError(), "initFileTranslation");
        return 1;
    }

    if (recordLength) {
        LONGLONG startSectorLBA;
        LONGLONG runLength;

        BOOL moreToDo = true;

        while (moreToDo) {

            BOOL result = getLBAandLengthByOffset(translation,
                    fileOffset, recordLength,
                    startSectorLBA, runLength);

            if (!result) {

                PrintError(GetLastError(), "getLBAandLengthByOffset");
                return 2;
            }

            printf("File offset %I64d LBA: 0x%I64x length: %I64d (sectors %I64d)\n",
                    fileOffset, startSectorLBA, runLength,
                    (runLength/0x200) + 1);

            if (runLength < recordLength) {

                recordLength -= runLength;
                fileOffset += runLength;

            } else {

                moreToDo = false;
            }
        }

    } else {

        error = ERROR_MORE_DATA;

        do {
            LONGLONG fileOffset;
            LONGLONG startSector;
            LONGLONG nSectors;

            error = getNextTranslation(translation, fileOffset, startSector, nSectors);
            switch (error) {
            case ERROR_HANDLE_EOF:
                //
                // done, no data.
                //
                break;

            case NO_ERROR:
                //
                // done, valid data
                //
            case ERROR_MORE_DATA:
                printf("File offset %I64x LBA: %I64x Number of sectors: %I64d\n",
                fileOffset, startSector, nSectors); 
                break;

            default:
                PrintError(error, "getNextTranslation");
                break;
            }

        } while (error == ERROR_MORE_DATA);

    }

    closeTranslation(translation);

	return 0;
}

