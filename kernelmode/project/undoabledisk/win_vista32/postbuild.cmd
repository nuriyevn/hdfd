@set build_dir=%1
@set build_file_name=%2
@set project_name=%3
@set driver_build=%4

@rem @echo %build_dir%
@rem @echo %build_file_name%
@rem @echo %project_name%
@rem @echo %driver_build%

@set os=unknown
@if "%project_name%"=="ud_device_sv_xp32"        set os=wxp32
@if "%project_name%"=="ud_device_sv_vista32"     set os=wvista32
@if "%project_name%"=="ud_device_sv_vista_amd64" set os=wvistaamd64

@if "%project_name%"=="ud_device_mv_xp32"        set os=wxp32
@if "%project_name%"=="ud_device_mv_vista32"     set os=wvista32
@if "%project_name%"=="ud_device_mv_vista_amd64" set os=wvistaamd64

@rem remove previous build
@echo %build_dir%%driver_build%_%os%_%build_file_name%
@del %build_dir%%driver_build%_%os%_%build_file_name%

@rem rename undovol.sys to target driver name
@echo %build_dir%%build_file_name% %driver_build%_%os%_%build_file_name%
@ren %build_dir%%build_file_name% %driver_build%_%os%_%build_file_name%
