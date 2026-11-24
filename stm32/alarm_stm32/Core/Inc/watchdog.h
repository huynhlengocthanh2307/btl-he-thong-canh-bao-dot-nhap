#ifndef WATCHDOG_H
#define WATCHDOG_H

/*
 * Watchdog doc lap IWDG (clock LSI ~40 kHz, chu ky ~8 giay).
 * [SUA 24/11/2026] Dac ta muc 1.5 yeu cau co watchdog: neu vong lap chinh bi treo
 * (vd treo I2C) thi chip tu reset thay vi dung han trong luc canh gac.
 */
void Wdg_Init(void);   /* goi 1 lan, SAU KHI khoi tao xong het (LCD init co the cham) */
void Wdg_Kick(void);   /* goi moi vong lap chinh */

#endif
