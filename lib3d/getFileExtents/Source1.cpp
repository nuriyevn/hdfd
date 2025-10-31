typedef void (*IterateAction)(LONGLONG& vcn, 
                              LONGLONG& lcn, 
                              LONGLONG& clusters);

BOOL iterateAllClusters(HANDLE fileHandle, IterateAction callback)
{
    STARTING_VCN_INPUT_BUFFER inputVcn;
    RETRIEVAL_POINTERS_BUFFER rpBuf;

    inputVcn.StartingVcn = 0; // start at the beginning

    do {

        error = DWORD dwBytesReturned;

        BOOL result = DeviceIoControl(fileHandle,
            FSCTL_GET_RETRIEVAL_POINTERS,
            &inputVcn,
            sizeof(STARTING_VCN_INPUT_BUFFER),
            &rpBuf,
            sizeof(RETRIEVAL_POINTERS_BUFFER),
            &dwBytesReturned,
            NULL);

        switch (error) {
            case ERROR_HANDLE_EOF:
                //
                // done, no data.
                //
                break;
            
            case ERROR_MORE_DATA:
                //
                // more to do, valid data
                //
                inputVcn.StartingVcn = rpBuf.Extents[0].NextVcn;
                //
                // fall through
                //
            case NO_ERROR:
                //
                // done, valid data
                //
                callback(rpBuf.StartingVcn.QuadPart, rpBuf.Extents[0].Lcn.QuadPart,
                    rpBuf.Extents[0].NextVcn.QuadPart - rpBuf.StartingVcn.QuadPart);
                
                break;

            default:
                //
                // user error?
                //
                break;
        }

    } while (error == ERROR_MORE_DATA);
}

DWORD getNextTranslation(
        PVOID translationToken,
        LONGLONG& fileOffset,
        LONGLONG& startSector,
        LONGLONG& nSectors)
{
    TRANSLATION_RECORD * translation = 
        reinterpret_cast<TRANSLATION_RECORD *>(translationToken);

    DWORD dwBytesReturned;

    BOOL result = DeviceIoControl(translation->fileHandle,
            FSCTL_GET_RETRIEVAL_POINTERS,
            &translation->inputVcn,
            sizeof(STARTING_VCN_INPUT_BUFFER),
            &translation->rpBuf,
            sizeof(RETRIEVAL_POINTERS_BUFFER),
            &dwBytesReturned,
            NULL);

    DWORD  error = GetLastError();

    switch (error) {
    default:
        break;
        
    case ERROR_HANDLE_EOF:
        //
        // UNDOCUMENTED: this indicates, when parsing the extents
        // one record at a time, that there are no more records.
        // Data returned is invalid.
        //
        break;
        
    case ERROR_MORE_DATA:
        translation->inputVcn.StartingVcn = translation->rpBuf.Extents[0].NextVcn;
        //
        // fall through
        //
    case NO_ERROR:
        //
        // this has to be scaled by the cluster factor and offset by
        // the volume extent starting offset, and everything normalized
        // to sectors.
        //
        LONGLONG lengthInClusters = 
            translation->rpBuf.Extents[0].NextVcn.QuadPart - translation->rpBuf.StartingVcn.QuadPart;
        //
        // convert to sectors.
        //
        startSector = 
            (translation->rpBuf.Extents[0].Lcn.QuadPart * translation->volumeData.BytesPerCluster) / 
            translation->volumeData.BytesPerSector;
        //
        // add in the volume offset
        //
        startSector += translation->volStartSector;
        //
        // add in the fact that FAT32 doesn't work right
        //
        startSector += translation->clusterStart;
        
        nSectors = (lengthInClusters * translation->volumeData.BytesPerCluster) /
            translation->volumeData.BytesPerSector;
        
        fileOffset = translation->rpBuf.StartingVcn.QuadPart * translation->volumeData.BytesPerCluster; 
        
        if (translation->verify) {

            BOOL result = validateTranslation(translation, fileOffset, startSector);
            if (!result) {
                error = ERROR_INVALID_DATA;
            }
        }
        break;
    }
    return error;
}