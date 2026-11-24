#ifndef MODULE_API_H
#define MODULE_API_H
/*
 * Giao dien cac module do nguoi khac viet. Nguoi 3 (state machine) CHI goi
 * cac ham duoi day. Khi module that chua xong, stubs.c cung cap ban gia
 * (weak) de van build va test duoc state machine.
 */
#include <stdint.h>

/* ---- Nguoi 4: ngo vao ---- */
void Pir_Init(void);        /* ngat PIR phai goi Event_Post(EVT_PIR, 0)        */
void Keypad_Init(void);     /* moi lan nhan phim: Event_Post(EVT_KEY, 'k')     */

typedef enum {
    PW_NONE = 0,   /* dang nhap, chua du / chua bam xac nhan        */
    PW_OK,         /* dung mat khau                                  */
    PW_WRONG,      /* sai, con duoc thu tiep                         */
    PW_LOCKED      /* sai qua so lan cho phep, ban phim bi khoa      */
} PwResult_t;

void       Password_Init(void);
void       Password_Reset(void);          /* xoa bo dem dang nhap VA so lan sai (mo khoa); loi goi khi vao Disarmed, Armed, Entry delay */
PwResult_t Password_Feed(char key);       /* dua 1 phim vao, tra ket qua              */
uint8_t    Password_Length(void);         /* so ky tu da nhap (de hien dau '*')       */
/* [SUA 24/11/2026] */
uint8_t    Password_Check(const char *pin);      /* 1 = pin dung (4 chu so). KHONG doi trang thai, an toan goi tu ngat */
uint8_t    Password_Change(const char *new_pin); /* doi PIN + luu Flash. 1 = thanh cong, 0 = pin khong hop le / loi Flash */

/* ---- Nguoi 1: ngo ra ---- */
void Lcd_Init(void);
void Lcd_Print(uint8_t row, const char *text);  /* row 0 hoac 1; driver tu dem khoang trang */
void Buzzer_Init(void);
void Buzzer_Set(uint8_t on);
void Led_Init(void);
void Led_Show(uint8_t red, uint8_t green, uint8_t yellow);  /* 1 = sang, 0 = tat */

/* ---- Nguoi 3: lien lac voi ESP32-CAM (uart_link.c) ---- */
void Link_Init(void);
void Link_Send(const char *msg);                 /* gui chuoi, vd "ALARM\n"  */
void Link_RxByte(uint8_t c);                     /* goi tu ngat UART         */

#endif
