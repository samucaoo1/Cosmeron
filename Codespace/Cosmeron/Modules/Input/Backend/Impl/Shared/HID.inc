#pragma once

/* ========================================================================== */
/* USB HID Generic Desktop Usages                                             */
/* ========================================================================== */

static inline bool MODULE_IFUNC(Input, HIDController)(uint32_t page,
                                                      uint32_t usage) {
  return page == 1U && (usage == 4U || usage == 5U || usage == 8U);
}

static inline bool MODULE_IFUNC(Input, HIDAxis)(uint32_t page,
                                                uint32_t usage) {
  return page == 1U && usage >= 0x30U && usage <= 0x38U;
}

static inline float MODULE_IFUNC(Input, HIDNormalize)(double value,
                                                      double minimum,
                                                      double maximum) {
  double result;
  if (maximum <= minimum) {
    return 0.0f;
  }
  result = 2.0 * (value - minimum) / (maximum - minimum) - 1.0;
  return result < -1.0 ? -1.0f : (result > 1.0 ? 1.0f : (float)result);
}

static inline MODULE_ENUM(Input, Hat) MODULE_IFUNC(Input, HIDHat)(
    int64_t value, int64_t minimum, int64_t maximum) {
  static const unsigned directions[8] = {1U, 9U, 8U, 10U, 2U, 6U, 4U, 5U};
  uint64_t index;
  if (value < minimum || value > maximum) {
    return MODULE_CONST(Input, Hat, CENTERED);
  }
  index = (uint64_t)value - (uint64_t)minimum;
  if (maximum - minimum == 3) {
    index *= 2U;
  }
  return index < 8U ? (MODULE_ENUM(Input, Hat))directions[index]
                    : MODULE_CONST(Input, Hat, CENTERED);
}

/* Bounded little-endian bit extraction, including unaligned signed fields. */
static inline bool MODULE_IFUNC(Input, HIDBits)(
    const unsigned char *bytes, size_t length, uint32_t position, unsigned bits,
    bool isSigned, int64_t *outValue) {
  uint64_t raw = 0U;
  if (bytes == NULL || outValue == NULL || bits == 0U || bits > 32U ||
      ((uint64_t)position + bits + 7U) / 8U > length) {
    return false;
  }
  for (unsigned i = 0U; i < bits; ++i) {
    uint64_t bit = (uint64_t)position + i;
    if ((bytes[bit / 8U] & (1U << (bit % 8U))) != 0U) {
      raw |= UINT64_C(1) << i;
    }
  }
  *outValue = (int64_t)raw;
  if (isSigned && (raw & (UINT64_C(1) << (bits - 1U))) != 0U) {
    *outValue -= INT64_C(1) << bits;
  }
  return true;
}

/* EOF */
