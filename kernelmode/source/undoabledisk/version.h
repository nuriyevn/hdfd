
#ifndef _XXX_DRIVER_VERSION_H_
 #define _XXX_DRIVER_VERSION_H_

#define XX_DRIVER_MAJOR_VER         0x26      // day
#define XX_DRIVER_MINOR_VER         0x04      // month

//
// XX_DRIVER_BUILD
// bitmask: FEDC BA98 7654 3210
// bits FE - license type: 
//      00 - licence based on serial number of hdd
//      01 - licence based on id user and time of installation
// bits DC - driver type:
//      10 - single volume
//      11 - multi volume
// bits BA98 7654 - pgp key:
//      0000 0000 - bitdisk  7
//      0000 0001 - surfcontrol
//      0000 0010 - touchbox
//      0000 0011 - surfcontrol offline
//      0000 0100 - bitdisk PRO
//      0000 0101 - bitdisk internet kiosk
//      0100 0000 - Bitdisk Multi
//      1111 1110 - lite
//      1111 1111 - freeware
// bits 3210 - year of build
//


#ifdef _UD_MULTI_VOLUME_
    #if defined (_UD_MULTI_DRIVER_BUILD_)
        #define XX_DRIVER_BUILD     _UD_MULTI_DRIVER_BUILD_
    #else
        #define XX_DRIVER_BUILD     0x3009    // year
    #endif    

    #if (_UD_MULTI_DRIVER_BUILD_ & 0x0ff0) == 0x0ff0
        #define _UD_FREEWARE_       1
    #endif

    #if (_UD_MULTI_DRIVER_BUILD_ & 0x0ff0) == 0x0fe0
        #define _UD_LITE_           1
    #endif

#else
    #if defined (_UD_SINGLE_DRIVER_BUILD_)
        #define XX_DRIVER_BUILD     _UD_SINGLE_DRIVER_BUILD_
    #else
        #define XX_DRIVER_BUILD     0x2009    // year
    #endif    
#endif // _UD_MULTI_VOLUME_

#endif  // _XXX_DRIVER_VERSION_H_  // has this file been included?


