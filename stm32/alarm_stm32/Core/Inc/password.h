#ifndef PASSWORD_H
#define PASSWORD_H

#include <stdint.h>
#include "module_api.h"   /* [SUA] lay PwResult_t, Password_Init/Reset/Feed/Length tu day */

#define PIN_LENGTH          4
#define MAX_WRONG_TRIES     3

/*
 * [SUA 24/11/2026] LOI 6 (phat hien them): API mat khau cu KHONG KHOP voi
 * module_api.h ma state machine (app_state.c) dang goi:
 *   - Password_Init(const char*)  <->  module_api: Password_Init(void)
 *       => app_run.c goi Password_Init() khong tham so => con tro rac, co the HardFault
 *   - thieu Password_Reset() va Password_Length(); linker se lap vao ban gia (weak)
 *       trong stubs.c, nen "xoa so lan sai" va hien dau '*' tren LCD khong hoat dong
 *   - enum pw_result_t trung ten gia tri voi PwResult_t trong module_api.h
 * CACH SUA: bo enum rieng, dung PwResult_t cua module_api.h; doi Password_Init
 *   thanh (void); them Password_Reset(), Password_Length(); them Password_SetPin()
 *   de van doi duoc ma PIN (vd sau nay doc tu Flash).
 */
typedef PwResult_t pw_result_t;     /* ten cu, giu de code cu khong loi */

void    Password_SetPin(const char *pin);   /* doi ma PIN (dung PIN_LENGTH chu so) */
void    Password_Clear(void);               /* chi xoa bo dem dang nhap            */
uint8_t Password_GetWrongCount(void);

#endif // PASSWORD_H
