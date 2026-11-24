#ifndef PIN_STORE_H
#define PIN_STORE_H

#include <stdint.h>

/*
 * Luu ma PIN vao Flash cua STM32 de khong mat khi mat dien.
 *
 * [SUA 24/11/2026] Truoc day PIN co dinh "1234" trong code, doi PIN la mat khi reset.
 * Dung trang Flash cuoi (1 KB, dia chi 0x0800FC00) cua STM32F103C8T6 (64 KB).
 * Linker script da bo trang nay ra khoi vung chua chuong trinh (FLASH LENGTH = 63K).
 */
#define PIN_STORE_LEN  4   /* so chu so cua PIN */

uint8_t PinStore_Load(char out[PIN_STORE_LEN + 1]);  /* 1 = co PIN hop le trong Flash, 0 = chua co / hong */
uint8_t PinStore_Save(const char *pin);              /* 1 = ghi + doc lai kiem tra thanh cong             */

#endif
