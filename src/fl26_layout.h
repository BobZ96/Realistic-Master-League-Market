#ifndef FL26_LAYOUT_H
#define FL26_LAYOUT_H

#include <stdint.h>
#include <string.h>

static inline uint32_t fl26_layout_u32(uint64_t image, uint32_t rva)
{
  uint32_t value;
  memcpy(&value, (const void*)(uintptr_t)(image + rva), sizeof value);
  return value;
}

/* Three unhooked references to the same date, relocated together by fl26caps. */
static inline uint32_t fl26_date_offset(uint64_t image, uint32_t fallback)
{
  if (!image) return fallback;
  uint32_t value = fl26_layout_u32(image, 0xed4e21);
  if (value >= 0x1000 && value < 0x8000000 &&
      value == fl26_layout_u32(image, 0xfd79f4) &&
      value == fl26_layout_u32(image, 0x126961d)) return value;
  return fallback;
}

#endif
