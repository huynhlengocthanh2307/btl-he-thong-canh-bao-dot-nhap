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
/* [SUA 24/11/2026] Phim vao che do doi PIN (o trang thai DISARMED) */
#define KEY_CHPIN        'C'

/* Doi PIN tai cho: nhap PIN cu -> PIN moi -> nhap lai PIN moi */
#define CHPIN_TIMEOUT_MS   30000u  /* khong bam phim 30 giay thi tu huy                */
#define CHPIN_MAX_FAIL     3       /* nhap sai PIN cu 3 lan -> khoa chuc nang doi PIN   */
#define CHPIN_BLOCK_MS     60000u  /* thoi gian khoa chuc nang doi PIN                  */

/*
 * Lenh tat canh gac tu xa (UART tu ESP32-CAM):
 *   0 = TUONG THICH (mac dinh): nhan CA HAI "DISARM <PIN>" (STM32 kiem tra PIN) VA "DISARM" tran
 *       (dung voi firmware ESP32 hien tai, ESP32 tu kiem tra PIN truoc khi gui).
 *   1 = CHAT: chi nhan "DISARM <PIN>", "DISARM" tran bi bo qua. Chi bat khi firmware ESP32
 *       da doi sang gui "DISARM <PIN>" (an toan hon: STM32 la noi duy nhat giu PIN).
 */
#define REMOTE_DISARM_REQUIRES_PIN  0

/* Khoa lenh DISARM tu xa (qua Telegram) khi sai PIN lien tiep */
#define REMOTE_PIN_MAX_FAIL 3
#define REMOTE_PIN_LOCK_MS  60000u

/* Chu ky nhap nhay den vang (ms): EXIT_DELAY cham, ENTRY_DELAY nhanh, ARMED sang dung */
#define BLINK_SLOW_MS    500u
#define BLINK_FAST_MS    150u

#endif
