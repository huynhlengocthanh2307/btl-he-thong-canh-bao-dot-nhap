#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* Thoi gian (ms) - chinh tai day, khong sua trong code
 *
 * [SUA 24/11/2026] LOI 5: truoc day ca hai deu la 5000u (5 giay, gia tri de thu).
 *   Dac ta (muc 1.1) ghi: exit delay 30 giay, entry delay 20 giay.
 *   CACH SUA: doi 5000u -> 30000u (EXIT) va 5000u -> 20000u (ENTRY).
 *   Khi can thu nhanh tren ban lam viec, tam doi lai 5000u roi nho tra ve khi nop.
 */
#define EXIT_DELAY_MS    30000u  /* thoi gian de roi khoi nha sau khi arm   */
#define ENTRY_DELAY_MS   20000u  /* thoi gian de nhap mat khau sau khi PIR  */

/* Phim bam de arm tai cho (o trang thai DISARMED) */
#define KEY_ARM          'A'

#endif
