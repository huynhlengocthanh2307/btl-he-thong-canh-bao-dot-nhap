// Hàng đợi vòng giữ tối đa 8 thông báo chưa gửi được (mất WiFi / Telegram lỗi).
// Không phụ thuộc Arduino để test được trên máy tính (xem README).
// Khi đầy: bỏ tin CŨ NHẤT, giữ tin mới (tin báo động mới quan trọng hơn).
#pragma once
#include <stdint.h>
#include <string.h>

#define NQ_CAPACITY  8     // theo đặc tả: hàng đợi tối đa 8 thông báo
#define NQ_TEXT_MAX  160   // byte, gồm cả ký tự kết thúc chuỗi

struct NotifyItem {
  char     text[NQ_TEXT_MAX];
  uint32_t t_ms;           // millis() lúc đưa vào hàng đợi (để tính "trễ bao lâu")
};

class NotifyQueue {
 public:
  NotifyQueue() { clear(); }

  void clear() { head_ = 0; count_ = 0; dropped_ = 0; }

  // Đưa vào cuối hàng đợi. Trả true nếu phải bỏ tin cũ nhất vì đầy.
  bool push(const char* text, uint32_t now_ms) {
    bool overwrote = false;
    if (count_ == NQ_CAPACITY) {              // đầy: bỏ tin cũ nhất
      head_ = (uint8_t)((head_ + 1) % NQ_CAPACITY);
      count_--;
      dropped_++;
      overwrote = true;
    }
    uint8_t idx = (uint8_t)((head_ + count_) % NQ_CAPACITY);
    strncpy(items_[idx].text, text, NQ_TEXT_MAX - 1);
    items_[idx].text[NQ_TEXT_MAX - 1] = '\0';
    items_[idx].t_ms = now_ms;
    count_++;
    return overwrote;
  }

  // Xem tin đầu hàng (không lấy ra). Trả false nếu rỗng.
  bool peek(NotifyItem& out) const {
    if (count_ == 0) return false;
    out = items_[head_];
    return true;
  }

  // Bỏ tin đầu hàng (gọi sau khi gửi thành công).
  void pop() {
    if (count_ == 0) return;
    head_ = (uint8_t)((head_ + 1) % NQ_CAPACITY);
    count_--;
  }

  uint8_t  size() const    { return count_; }
  uint32_t dropped() const { return dropped_; }   // tổng số tin bị bỏ vì đầy

 private:
  NotifyItem items_[NQ_CAPACITY];
  uint8_t    head_;
  uint8_t    count_;
  uint32_t   dropped_;
};
