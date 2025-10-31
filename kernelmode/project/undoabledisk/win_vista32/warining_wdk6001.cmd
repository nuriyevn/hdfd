@echo ============================================================================
@echo for correct build with wdk.6001 we need change file 
@echo   winddk\6001\inc\crt\crtdefs.h 
@echo       line 1594^: '#define __EMPTY_DECLSPEC' =^> '#define __EMPTY_DECLSPEC  ;'
@echo ============================================================================