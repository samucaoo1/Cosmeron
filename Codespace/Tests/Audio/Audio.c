#include "../../Cosmeron/Modules/Audio/Audio.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct MockAudioHost {
  bool opened;
  bool closed;
  uint64_t frames;
  int16_t firstSample;
} MockAudioHost;

static OPSTATUS MockAudioOpen(void *user, MODULE_TYPE(Audio, Spec) spec) {
  MockAudioHost *h = (MockAudioHost *)user;
  (void)spec;
  h->opened = true;
  return STATUS_CONST(SUCCESS);
}

static OPSTATUS MockAudioWrite(void *user, const int16_t *samples,
                               size_t frameCount) {
  MockAudioHost *h = (MockAudioHost *)user;
  if (frameCount > 0U) {
    h->firstSample = samples[0];
  }
  h->frames += (uint64_t)frameCount;
  return STATUS_CONST(SUCCESS);
}

static void MockAudioClose(void *user) {
  MockAudioHost *h = (MockAudioHost *)user;
  h->closed = true;
}

static void TestBufferAndMix(void) {
  MODULE_TYPE(Audio, Buffer) a = {0};
  MODULE_TYPE(Audio, Buffer) b = {0};

  assert(MODULE_CALL(Audio, Buffer, Create, (&a, 44100U, 2U, 100U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, Buffer, IsValid, (&a)));
  assert(MODULE_CALL(Audio, Buffer, FrameCount, (&a)) == 100U);

  assert(MODULE_CALL(Audio, Buffer, Create, (&b, 44100U, 1U, 50U)) ==
         STATUS_CONST(SUCCESS));
  for (size_t i = 0U; i < 50U; ++i) {
    b.samples[i] = 0.5f;
  }
  assert(MODULE_CALL(Audio, Buffer, MixFrom, (&a, &b, 10U, 0.5f)) ==
         STATUS_CONST(SUCCESS));
  assert(a.samples[10U * 2U + 0U] > 0.24f && a.samples[10U * 2U + 0U] < 0.26f);
  assert(a.samples[10U * 2U + 1U] > 0.24f && a.samples[10U * 2U + 1U] < 0.26f);

  assert(MODULE_CALL(Audio, Buffer, Normalize, (&a)) == STATUS_CONST(SUCCESS));
  assert(a.samples[10U * 2U + 0U] > 0.99f);

  assert(MODULE_CALL(Audio, Buffer, Destroy, (&b)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, Buffer, Destroy, (&a)) == STATUS_CONST(SUCCESS));
}

static void TestSynthAndWAV(void) {
  MODULE_TYPE(Audio, Buffer) tone = {0};
  MODULE_TYPE(Audio, Buffer) dec16 = {0};
  MODULE_TYPE(Audio, Buffer) dec32 = {0};
  uint8_t *wav16 = NULL;
  size_t wav16Len = 0U;
  uint8_t *wav32 = NULL;
  size_t wav32Len = 0U;
  uint32_t rng = 12345U;
  static const uint8_t badWav[44] = {0};

  float a4 = MODULE_CALL(Audio, Synth, NoteFrequency, (69));
  float a5 = MODULE_CALL(Audio, Synth, NoteFrequency, (81));
  assert(a4 > 439.99f && a4 < 440.01f);
  assert(a5 > 879.99f && a5 < 880.01f);

  assert(MODULE_CALL(Audio, Synth, WaveSample,
                     (MODULE_CONST(Audio, WaveType, SQUARE), 0.25f, &rng)) >
         0.9f);
  assert(MODULE_CALL(Audio, Synth, WaveSample,
                     (MODULE_CONST(Audio, WaveType, SQUARE), 0.75f, &rng)) <
         -0.9f);
  assert(MODULE_CALL(Audio, Synth, WaveSample,
                     (MODULE_CONST(Audio, WaveType, TRIANGLE), 0.25f, &rng)) >
         0.9f);
  assert(MODULE_CALL(Audio, Synth, WaveSample,
                     (MODULE_CONST(Audio, WaveType, SAWTOOTH), 0.5f, &rng)) ==
         0.0f);
  (void)MODULE_CALL(Audio, Synth, WaveSample,
                    (MODULE_CONST(Audio, WaveType, NOISE), 0.0f, &rng));

  assert(MODULE_CALL(Audio, Synth, GenerateTone,
                     (&tone, 44100U, 2U, MODULE_CONST(Audio, WaveType, SINE),
                      440.0f, 0.05f, 0.8f)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, Synth, ApplyADSR,
                     (&tone, (MODULE_TYPE(Audio, ADSR)){
                                 .attackSec = 0.01f,
                                 .decaySec = 0.01f,
                                 .sustainLevel = 0.6f,
                                 .releaseSec = 0.01f})) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Audio, WAV, Encode, (&tone, &wav16, &wav16Len)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, WAV, Decode, (wav16, wav16Len, &dec16)) ==
         STATUS_CONST(SUCCESS));
  assert(dec16.sampleRate == 44100U && dec16.channels == 2U &&
         dec16.frameCount == tone.frameCount);

  assert(MODULE_CALL(Audio, WAV, EncodeFloat32, (&tone, &wav32, &wav32Len)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, WAV, Decode, (wav32, wav32Len, &dec32)) ==
         STATUS_CONST(SUCCESS));
  assert(dec32.frameCount == tone.frameCount);
  assert(memcmp(dec32.samples, tone.samples,
                tone.frameCount * 2U * sizeof(float)) == 0);

  assert(MODULE_CALL(Audio, WAV, Decode, (badWav, sizeof(badWav), &dec16)) ==
         STATUS_CONST(INVALID_SEQUENCE));

  MODULE_CALL(Audio, WAV, FreeBuffer, (&wav16));
  MODULE_CALL(Audio, WAV, FreeBuffer, (&wav32));
  assert(MODULE_CALL(Audio, Buffer, Destroy, (&dec32)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, Buffer, Destroy, (&dec16)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, Buffer, Destroy, (&tone)) == STATUS_CONST(SUCCESS));
}

static void TestMixerAndDevice(void) {
  MODULE_TYPE(Audio, Buffer) bMono = {0};
  MODULE_TYPE(Audio, Mixer) mix = {0};
  MODULE_TYPE(Audio, Device) dev = {0};
  MockAudioHost host = {0};
  uint32_t h1 = 0U;
  uint32_t h2 = 0U;
  float outF[128 * 2];

  assert(MODULE_CALL(Audio, Buffer, Create, (&bMono, 22050U, 1U, 64U)) ==
         STATUS_CONST(SUCCESS));
  for (size_t i = 0U; i < 64U; ++i) {
    bMono.samples[i] = 0.5f;
  }

  assert(MODULE_CALL(Audio, Mixer, Create, (&mix, 44100U, 2U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, Mixer, Play,
                     (&mix, &bMono, 1.0f, -1.0f, false, &h1)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, Mixer, Play,
                     (&mix, &bMono, 1.0f, 1.0f, true, &h2)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, Mixer, ActiveVoices, (&mix)) == 2U);

  assert(MODULE_CALL(Audio, Mixer, RenderFloat, (&mix, outF, 128U)) ==
         STATUS_CONST(SUCCESS));
  assert(outF[0] > 0.49f && outF[1] > 0.49f);

  assert(MODULE_CALL(Audio, Mixer, SetPaused, (&mix, h2, true)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, Mixer, Stop, (&mix, h2)) == STATUS_CONST(SUCCESS));

  /* Headless device */
  assert(MODULE_CALL(Audio, Device, OpenBackend,
                     (&dev,
                      (MODULE_TYPE(Audio, Spec)){
                          .sampleRate = 44100U,
                          .channels = 2U,
                          .format = MODULE_CONST(Audio, SampleFormat, INT16)},
                      MODULE_CONST(Audio, Backend, HEADLESS))) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, Device, IsOpen, (&dev)));
  assert(MODULE_CALL(Audio, Device, MixAndWrite, (&dev, &mix, 64U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, Device, FramesWritten, (&dev)) == 64U);
  assert(MODULE_CALL(Audio, Device, Close, (&dev)) == STATUS_CONST(SUCCESS));

  /* Custom DeviceHost */
  assert(MODULE_CALL(Audio, Device, OpenWith,
                     (&dev,
                      (MODULE_TYPE(Audio, Spec)){
                          .sampleRate = 44100U,
                          .channels = 2U,
                          .format = MODULE_CONST(Audio, SampleFormat, INT16)},
                      (MODULE_TYPE(Audio, DeviceHost)){
                          .open = MockAudioOpen,
                          .writeInt16 = MockAudioWrite,
                          .close = MockAudioClose,
                          .user = &host})) == STATUS_CONST(SUCCESS));
  assert(host.opened);
  assert(MODULE_CALL(Audio, Mixer, Play,
                     (&mix, &bMono, 1.0f, 0.0f, false, &h1)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, Mixer, SetPitch, (&mix, h1, 2.0f)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, Device, MixAndWrite, (&dev, &mix, 32U)) ==
         STATUS_CONST(SUCCESS));
  assert(host.firstSample > 10000);
  assert(MODULE_CALL(Audio, Device, LastPeak, (&dev)) > 0.45f);
  assert(MODULE_CALL(Audio, Device, MixAndWrite, (&dev, &mix, 1500U)) ==
         STATUS_CONST(SUCCESS));
  assert(host.frames == 1532U);
  assert(MODULE_CALL(Audio, Mixer, ActiveVoices, (&mix)) == 0U);
  assert(MODULE_CALL(Audio, Device, Close, (&dev)) == STATUS_CONST(SUCCESS));
  assert(host.closed);

  assert(MODULE_CALL(Audio, Buffer, Destroy, (&bMono)) ==
         STATUS_CONST(SUCCESS));
}

int main(void) {
  TestBufferAndMix();
  TestSynthAndWAV();
  TestMixerAndDevice();
  printf("Audio tests passed!\n");
  return 0;
}
