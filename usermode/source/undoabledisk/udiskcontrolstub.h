
#ifndef _UNDOABLE_DISK_CONTROL_STUB_H_
 #define _UNDOABLE_DISK_CONTROL_STUB_H_

#include <stdio.h>

/** \typedef class UDiskControl* HANDLE_UDC
 *  синоним типа для представления описателя класса UDiskControl.
 */
typedef class UDiskControl*                           HANDLE_UDC;

#ifdef __UDC_EXPORT__
 #define UDC_DLL_EXPORT __declspec(dllexport)
#elif __UDC_STATIC__
 #define UDC_DLL_EXPORT
#else //__TO_IMPORT
 #define UDC_DLL_EXPORT __declspec(dllimport)
#endif //__UDC_IMPORT

#define UDC_CALL_TYPE _stdcall

extern "C" {

/** @name Create/Delete control object
 *  Функции создания/удаления объекта управления драйвером защиты.
 */
//@{ 

/**
 * Создает объект типа HANDLE_UDC, для отправки команд драйверу защиты.
 * @return объект тип HANDLE_UDC, либо NULL если создать объект не удалось.
 */
UDC_DLL_EXPORT
HANDLE_UDC
UDC_CALL_TYPE
UDC_CreateObject (
    );
    
/**
 * Удаляет объект типа HANDLE_UDC.
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 */
UDC_DLL_EXPORT
void
UDC_CALL_TYPE
UDC_DestroyObject (
    HANDLE_UDC handle
    );

//@}


/** @name Getters of state
 *  Функции получения информации о состоянии драйвера защиты.
 */
//@{ 

/**
 * Позволяет получить версию драйвера защиты.
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param rdwVersion - ссылка на переменную принимающую версию драйвера.
 * @return true в случае успешного выполнения метода, иначе false.
 */
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE     
UDC_GetVersion (
    HANDLE_UDC handle, 
    DWORD& rdwVersion
    );

} // extern "C"

#endif //_UNDOABLE_DISK_CONTROL_STUB_H_



