#include "../../Cosmeron/Core/Memory/Stream.h"

#include <stdint.h>
#include <string.h>

#define CHECK_TRUE(COND)                                                       \
  do {                                                                         \
    if (!(COND))                                                               \
      return __LINE__;                                                         \
  } while (0)

#define CHECK_STATUS(EXPR, EXPECTED)                                           \
  do {                                                                         \
    if ((EXPR) != (EXPECTED))                                                  \
      return __LINE__;                                                         \
  } while (0)

static int Test_InitAndProperties(void) {
  const uint8_t sample[8] = {1, 2, 3, 4, 5, 6, 7, 8};
  uint8_t buffer[16] = {0};
  MODULE_TYPE(Memory, Stream) stream;

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, InitRead)(NULL, sample, sizeof(sample)),
               STATUS_CONST(INVALID_ARGUMENT));
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, InitRead)(&stream, NULL, 5),
               STATUS_CONST(INVALID_ARGUMENT));
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, InitRead)(&stream, NULL, 0),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Capacity)(&stream) == 0);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Remaining)(&stream) == 0);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, RemainingBits)(&stream) == 0);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, IsAtEnd)(&stream));

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, InitRead)(&stream, sample, sizeof(sample)),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Capacity)(&stream) == 8);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Remaining)(&stream) == 8);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, RemainingBits)(&stream) == 64);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Position)(&stream) == 0);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, BitPosition)(&stream) == 0);
  CHECK_TRUE(!MODULE_FUNC(Memory, Stream, IsAtEnd)(&stream));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, IsReadOnly)(&stream));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Data)(&stream) == (const void *)sample);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Current)(&stream) == (const void *)sample);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, HasRemaining)(&stream, 8));
  CHECK_TRUE(!MODULE_FUNC(Memory, Stream, HasRemaining)(&stream, 9));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, HasRemainingBits)(&stream, 64));
  CHECK_TRUE(!MODULE_FUNC(Memory, Stream, HasRemainingBits)(&stream, 65));

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, InitWrite)(NULL, buffer, sizeof(buffer)),
               STATUS_CONST(INVALID_ARGUMENT));
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, InitWrite)(&stream, NULL, 4),
               STATUS_CONST(INVALID_ARGUMENT));
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, InitWrite)(&stream, buffer, sizeof(buffer)),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Capacity)(&stream) == 16);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Remaining)(&stream) == 16);
  CHECK_TRUE(!MODULE_FUNC(Memory, Stream, IsReadOnly)(&stream));

  return 0;
}

static int Test_SeekAndNavigation(void) {
  const uint8_t sample[10] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
  MODULE_TYPE(Memory, Stream) stream;

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, InitRead)(&stream, sample, sizeof(sample)),
               STATUS_CONST(SUCCESS));

  /* SEEK_BEGIN */
  CHECK_STATUS(
      MODULE_FUNC(Memory, Stream, Seek)(&stream, 4, MODULE_CONST(Memory, Stream, SEEK_BEGIN)),
      STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Position)(&stream) == 4);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Remaining)(&stream) == 6);

  CHECK_STATUS(
      MODULE_FUNC(Memory, Stream, Seek)(&stream, -1, MODULE_CONST(Memory, Stream, SEEK_BEGIN)),
      STATUS_CONST(OUT_OF_RANGE));
  CHECK_STATUS(
      MODULE_FUNC(Memory, Stream, Seek)(&stream, 11, MODULE_CONST(Memory, Stream, SEEK_BEGIN)),
      STATUS_CONST(OUT_OF_RANGE));

  /* SEEK_CURRENT */
  CHECK_STATUS(
      MODULE_FUNC(Memory, Stream, Seek)(&stream, 3, MODULE_CONST(Memory, Stream, SEEK_CURRENT)),
      STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Position)(&stream) == 7);

  CHECK_STATUS(
      MODULE_FUNC(Memory, Stream, Seek)(&stream, -2, MODULE_CONST(Memory, Stream, SEEK_CURRENT)),
      STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Position)(&stream) == 5);

  CHECK_STATUS(
      MODULE_FUNC(Memory, Stream, Seek)(&stream, -6, MODULE_CONST(Memory, Stream, SEEK_CURRENT)),
      STATUS_CONST(OUT_OF_RANGE));
  CHECK_STATUS(
      MODULE_FUNC(Memory, Stream, Seek)(&stream, 6, MODULE_CONST(Memory, Stream, SEEK_CURRENT)),
      STATUS_CONST(OUT_OF_RANGE));

  /* SEEK_END */
  CHECK_STATUS(
      MODULE_FUNC(Memory, Stream, Seek)(&stream, 0, MODULE_CONST(Memory, Stream, SEEK_END)),
      STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Position)(&stream) == 10);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, IsAtEnd)(&stream));

  CHECK_STATUS(
      MODULE_FUNC(Memory, Stream, Seek)(&stream, -4, MODULE_CONST(Memory, Stream, SEEK_END)),
      STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Position)(&stream) == 6);

  CHECK_STATUS(
      MODULE_FUNC(Memory, Stream, Seek)(&stream, 1, MODULE_CONST(Memory, Stream, SEEK_END)),
      STATUS_CONST(OUT_OF_RANGE));
  CHECK_STATUS(
      MODULE_FUNC(Memory, Stream, Seek)(&stream, -11, MODULE_CONST(Memory, Stream, SEEK_END)),
      STATUS_CONST(OUT_OF_RANGE));

  /* Skip and Rewind */
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, Rewind)(&stream), STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Position)(&stream) == 0);

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, Skip)(&stream, 4), STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Position)(&stream) == 4);

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, Skip)(&stream, 7), STATUS_CONST(OUT_OF_RANGE));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Position)(&stream) == 4);

  return 0;
}

static int Test_Slicing(void) {
  const uint8_t sample[10] = {10, 20, 30, 40, 50, 60, 70, 80, 90, 100};
  MODULE_TYPE(Memory, Stream) stream;
  MODULE_TYPE(Memory, Stream) sub;

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, InitRead)(&stream, sample, sizeof(sample)),
               STATUS_CONST(SUCCESS));
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, Skip)(&stream, 2), STATUS_CONST(SUCCESS));

  /* Non-advancing slice */
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, Slice)(&stream, 4, &sub),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Position)(&stream) == 2);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Capacity)(&sub) == 4);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Remaining)(&sub) == 4);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, IsReadOnly)(&sub));

  uint8_t temp[4] = {0};
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadBytes)(&sub, temp, 4),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(temp[0] == 30 && temp[1] == 40 && temp[2] == 50 && temp[3] == 60);

  /* Advancing slice */
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadSlice)(&stream, 3, &sub),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Position)(&stream) == 5);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Capacity)(&sub) == 3);

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadBytes)(&sub, temp, 3),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(temp[0] == 30 && temp[1] == 40 && temp[2] == 50);

  /* Slice overflow */
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, Slice)(&stream, 10, &sub),
               STATUS_CONST(OUT_OF_RANGE));

  return 0;
}

static int Test_ReadingScalars(void) {
  const uint8_t wire[30] = {
      0x42,
      0xFB,
      0x34, 0x12,
      0x12, 0x34,
      0xEF, 0xBE, 0xAD, 0xDE,
      0xCA, 0xFE, 0xBA, 0xBE,
      0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01,
      0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08
  };

  MODULE_TYPE(Memory, Stream) stream;
  uint8_t u8Val = 0;
  int8_t i8Val = 0;
  uint16_t u16Val = 0;
  uint32_t u32Val = 0;
  uint64_t u64Val = 0;

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, InitRead)(&stream, wire, sizeof(wire)),
               STATUS_CONST(SUCCESS));

  /* Peek u8 */
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, PeekUInt8)(&stream, &u8Val),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(u8Val == 0x42);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Position)(&stream) == 0);

  /* Read u8 & i8 */
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadUInt8)(&stream, &u8Val),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(u8Val == 0x42);

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadInt8)(&stream, &i8Val),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(i8Val == -5);

  /* Read u16 */
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadUInt16LE)(&stream, &u16Val),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(u16Val == 0x1234U);

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadUInt16BE)(&stream, &u16Val),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(u16Val == 0x1234U);

  /* Read u32 */
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadUInt32LE)(&stream, &u32Val),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(u32Val == 0xDEADBEEFU);

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadUInt32BE)(&stream, &u32Val),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(u32Val == 0xCAFEBABEU);

  /* Read u64 */
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadUInt64LE)(&stream, &u64Val),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(u64Val == 0x0102030405060708ULL);

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadUInt64BE)(&stream, &u64Val),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(u64Val == 0x0102030405060708ULL);

  CHECK_TRUE(MODULE_FUNC(Memory, Stream, IsAtEnd)(&stream));
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadUInt8)(&stream, &u8Val),
               STATUS_CONST(OUT_OF_RANGE));

  return 0;
}

static int Test_WritingAndRoundtrip(void) {
  uint8_t buffer[64] = {0};
  const uint8_t roBuffer[8] = {0};
  MODULE_TYPE(Memory, Stream) stream;

  /* Writing to read-only stream fails */
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, InitRead)(&stream, roBuffer, sizeof(roBuffer)),
               STATUS_CONST(SUCCESS));
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, WriteUInt8)(&stream, 10),
               STATUS_CONST(NOT_SUPPORTED));
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, WriteBytes)(&stream, "abc", 3),
               STATUS_CONST(NOT_SUPPORTED));

  /* Write and read back */
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, InitWrite)(&stream, buffer, sizeof(buffer)),
               STATUS_CONST(SUCCESS));

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, WriteUInt8)(&stream, 0xAAU),
               STATUS_CONST(SUCCESS));
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, WriteInt8)(&stream, -12),
               STATUS_CONST(SUCCESS));
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, WriteUInt16LE)(&stream, 0x55AAU),
               STATUS_CONST(SUCCESS));
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, WriteUInt16BE)(&stream, 0x1234U),
               STATUS_CONST(SUCCESS));
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, WriteUInt32LE)(&stream, 0x87654321U),
               STATUS_CONST(SUCCESS));
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, WriteUInt32BE)(&stream, 0x11223344U),
               STATUS_CONST(SUCCESS));
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, WriteUInt64LE)(&stream, 0xA1B2C3D4E5F60718ULL),
               STATUS_CONST(SUCCESS));
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, WriteUInt64BE)(&stream, 0xFEDCBA9876543210ULL),
               STATUS_CONST(SUCCESS));

  const char *tag = "COSMERON";
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, WriteBytes)(&stream, tag, 8),
               STATUS_CONST(SUCCESS));

  size_t writtenBytes = MODULE_FUNC(Memory, Stream, Position)(&stream);
  CHECK_TRUE(writtenBytes == (1 + 1 + 2 + 2 + 4 + 4 + 8 + 8 + 8));

  /* Read-back verification */
  MODULE_TYPE(Memory, Stream) reader;
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, InitRead)(&reader, buffer, writtenBytes),
               STATUS_CONST(SUCCESS));

  uint8_t u8Val = 0;
  int8_t i8Val = 0;
  uint16_t u16Val = 0;
  uint32_t u32Val = 0;
  uint64_t u64Val = 0;
  char tagRead[9] = {0};

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadUInt8)(&reader, &u8Val),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(u8Val == 0xAAU);

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadInt8)(&reader, &i8Val),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(i8Val == -12);

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadUInt16LE)(&reader, &u16Val),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(u16Val == 0x55AAU);

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadUInt16BE)(&reader, &u16Val),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(u16Val == 0x1234U);

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadUInt32LE)(&reader, &u32Val),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(u32Val == 0x87654321U);

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadUInt32BE)(&reader, &u32Val),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(u32Val == 0x11223344U);

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadUInt64LE)(&reader, &u64Val),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(u64Val == 0xA1B2C3D4E5F60718ULL);

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadUInt64BE)(&reader, &u64Val),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(u64Val == 0xFEDCBA9876543210ULL);

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadBytes)(&reader, tagRead, 8),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(memcmp(tagRead, "COSMERON", 8) == 0);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, IsAtEnd)(&reader));

  return 0;
}

static int Test_BitLevelOperations(void) {
  uint8_t buffer[8] = {0};
  MODULE_TYPE(Memory, Stream) stream;

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, InitWrite)(&stream, buffer, sizeof(buffer)),
               STATUS_CONST(SUCCESS));

  /* Write 3 bits: 5 (binary 101) */
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, WriteBits)(&stream, 5, 3),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Position)(&stream) == 0);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, BitPosition)(&stream) == 3);

  /* Write 5 bits: 18 (binary 10010) -> completes first byte: 10110010 (0xB2) */
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, WriteBits)(&stream, 18, 5),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Position)(&stream) == 1);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, BitPosition)(&stream) == 0);
  CHECK_TRUE(buffer[0] == 0xB2U);

  /* Write 12 bits: 0xABC (binary 1010 1011 1100) */
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, WriteBits)(&stream, 0xABCU, 12),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Position)(&stream) == 2);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, BitPosition)(&stream) == 4);

  /* Align to byte boundary */
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, AlignToByte)(&stream), STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Position)(&stream) == 3);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, BitPosition)(&stream) == 0);

  /* Read-back bit-level verification */
  MODULE_TYPE(Memory, Stream) reader;
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, InitRead)(&reader, buffer, 3),
               STATUS_CONST(SUCCESS));

  uint64_t val = 0;
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadBits)(&reader, 3, &val),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(val == 5U);

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadBits)(&reader, 5, &val),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(val == 18U);

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadBits)(&reader, 12, &val),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(val == 0xABCU);

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, AlignToByte)(&reader), STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, IsAtEnd)(&reader));

  return 0;
}

static int Test_AlignmentErrorAndSliceNoMutate(void) {
  uint8_t buf[4] = {0xAAU, 0xBBU, 0xCCU, 0xDDU};
  MODULE_TYPE(Memory, Stream) reader = {0};
  MODULE_TYPE(Memory, Stream) sub = {0};
  uint64_t bits = 0U;
  uint8_t outBytes[4] = {0};

  CHECK_STATUS(MODULE_FUNC(Memory, Stream, InitRead)(&reader, buf, sizeof(buf)),
               STATUS_CONST(SUCCESS));
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadBits)(&reader, 3U, &bits),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Position)(&reader) == 0U);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, BitPosition)(&reader) == 3U);

  /* Slice with bitOffset > 0 must NOT mutate reader and must reject OOB */
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, Slice)(&reader, 4U, &sub),
               STATUS_CONST(OUT_OF_RANGE));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Position)(&reader) == 0U);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, BitPosition)(&reader) == 3U);

  /* Failed ReadBytes must NOT mutate bitOffset */
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, ReadBytes)(&reader, outBytes, 4U),
               STATUS_CONST(OUT_OF_RANGE));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Position)(&reader) == 0U);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, BitPosition)(&reader) == 3U);

  /* Valid Slice starts at aligned offset 1 without mutating reader */
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, Slice)(&reader, 3U, &sub),
               STATUS_CONST(SUCCESS));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Position)(&reader) == 0U);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, BitPosition)(&reader) == 3U);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Capacity)(&sub) == 3U);

  /* Failed WriteBytes must NOT mutate bitOffset */
  MODULE_TYPE(Memory, Stream) writer = {0};
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, InitWrite)(&writer, buf, 2U),
               STATUS_CONST(SUCCESS));
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, WriteBits)(&writer, 1U, 2U),
               STATUS_CONST(SUCCESS));
  CHECK_STATUS(MODULE_FUNC(Memory, Stream, WriteBytes)(&writer, outBytes, 2U),
               STATUS_CONST(INSUFFICIENT_SPACE));
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, Position)(&writer) == 0U);
  CHECK_TRUE(MODULE_FUNC(Memory, Stream, BitPosition)(&writer) == 2U);

  return 0;
}

int main(void) {
  int result;

  result = Test_InitAndProperties();
  if (result != 0)
    return result;

  result = Test_SeekAndNavigation();
  if (result != 0)
    return result;

  result = Test_Slicing();
  if (result != 0)
    return result;

  result = Test_ReadingScalars();
  if (result != 0)
    return result;

  result = Test_WritingAndRoundtrip();
  if (result != 0)
    return result;

  result = Test_BitLevelOperations();
  if (result != 0)
    return result;

  result = Test_AlignmentErrorAndSliceNoMutate();
  if (result != 0)
    return result;

  return 0;
}
