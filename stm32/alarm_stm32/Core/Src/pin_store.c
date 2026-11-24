/*
 * Luu PIN vao trang Flash cuoi. Bo cuc 8 byte = 4 half-word (16 bit):
 *   [0] magic 0xA55A   [1] pin[0] | pin[1]<<8   [2] pin[2] | pin[3]<<8   [3] checksum
 * Doc: Flash anh xa vao bo nho nen doc truc tiep bang con tro.
 * Ghi: xoa ca trang (~20-40 ms, CPU dung chay trong luc xoa) roi ghi 4 half-word.
 * Mat dien giua chung: magic/checksum sai -> PinStore_Load tra 0 -> dung PIN mac dinh "1234".
 *
 * Neu doi FLASH LENGTH trong file .ld thi phai doi PIN_STORE_ADDR cho khop
 * (dia chi dau cua trang 1 KB cuoi cung cua chip).
 */
#include "pin_store.h"
#include "main.h"
#include <string.h>

#define PIN_STORE_ADDR   0x0800FC00u
#define PIN_STORE_MAGIC  0xA55Au

static uint16_t calc_sum(const uint16_t *w)
{
    return (uint16_t)(w[0] ^ w[1] ^ w[2] ^ 0xFFFFu);
}

uint8_t PinStore_Load(char out[PIN_STORE_LEN + 1])
{
    const uint16_t *w = (const uint16_t *)PIN_STORE_ADDR;
    char tmp[PIN_STORE_LEN + 1];

    if (w[0] != PIN_STORE_MAGIC) return 0;       /* trang trong (0xFFFF) hoac khong phai du lieu cua minh */
    if (w[3] != calc_sum(w))     return 0;       /* hong (mat dien giua luc ghi) */

    memcpy(tmp, &w[1], PIN_STORE_LEN);
    tmp[PIN_STORE_LEN] = '\0';
    for (int i = 0; i < PIN_STORE_LEN; i++) {
        if (tmp[i] < '0' || tmp[i] > '9') return 0;
    }
    memcpy(out, tmp, PIN_STORE_LEN + 1);
    return 1;
}

uint8_t PinStore_Save(const char *pin)
{
    uint16_t w[4];
    uint8_t  ok;
    char     check[PIN_STORE_LEN + 1];

    if (pin == NULL || strlen(pin) != PIN_STORE_LEN) return 0;

    w[0] = PIN_STORE_MAGIC;
    memcpy(&w[1], pin, PIN_STORE_LEN);
    w[3] = calc_sum(w);

    HAL_FLASH_Unlock();

    FLASH_EraseInitTypeDef er;
    uint32_t page_err = 0;
    memset(&er, 0, sizeof(er));
    er.TypeErase   = FLASH_TYPEERASE_PAGES;
    er.PageAddress = PIN_STORE_ADDR;
    er.NbPages     = 1;
    ok = (HAL_FLASHEx_Erase(&er, &page_err) == HAL_OK);

    for (uint32_t i = 0; ok && i < 4; i++) {
        ok = (HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, PIN_STORE_ADDR + 2u * i, w[i]) == HAL_OK);
    }

    HAL_FLASH_Lock();

    /* Doc lai de chac chan da ghi dung */
    return (ok && PinStore_Load(check) && memcmp(check, pin, PIN_STORE_LEN) == 0) ? 1 : 0;
}
