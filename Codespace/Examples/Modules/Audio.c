#include "../../Cosmeron/Modules/Audio/Audio.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
  bool play = (argc > 1 && strcmp(argv[1], "--play") == 0);
  MODULE_TYPE(Audio, Buffer) c4 = {0};
  MODULE_TYPE(Audio, Buffer) e4 = {0};
  MODULE_TYPE(Audio, Buffer) g4 = {0};
  MODULE_TYPE(Audio, Buffer) mixBuf = {0};
  MODULE_TYPE(Audio, Mixer) mixer = {0};
  MODULE_TYPE(Audio, Device) dev = {0};
  MODULE_TYPE(Audio, ADSR) env = {
      .attackSec = 0.02f,
      .decaySec = 0.08f,
      .sustainLevel = 0.6f,
      .releaseSec = 0.15f,
  };
  MODULE_TYPE(Audio, Spec) spec = {
      .sampleRate = 44100U,
      .channels = 2U,
      .format = MODULE_CONST(Audio, SampleFormat, INT16),
  };
  uint8_t *wavData = NULL;
  size_t wavSize = 0U;
  MODULE_TYPE(Audio, Buffer) decoded = {0};

  assert(MODULE_CALL(Audio, Synth, GenerateTone,
                     (&c4, 44100U, 2U, MODULE_CONST(Audio, WaveType, SINE),
                      MODULE_CALL(Audio, Synth, NoteFrequency, (60)), 0.4f,
                      0.35f)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, Synth, GenerateTone,
                     (&e4, 44100U, 2U, MODULE_CONST(Audio, WaveType, TRIANGLE),
                      MODULE_CALL(Audio, Synth, NoteFrequency, (64)), 0.4f,
                      0.30f)) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, Synth, GenerateTone,
                     (&g4, 44100U, 2U, MODULE_CONST(Audio, WaveType, SINE),
                      MODULE_CALL(Audio, Synth, NoteFrequency, (67)), 0.4f,
                      0.30f)) == STATUS_CONST(SUCCESS));
  (void)MODULE_CALL(Audio, Synth, ApplyADSR, (&c4, env));
  (void)MODULE_CALL(Audio, Synth, ApplyADSR, (&e4, env));
  (void)MODULE_CALL(Audio, Synth, ApplyADSR, (&g4, env));

  assert(MODULE_CALL(Audio, Mixer, Create, (&mixer, 44100U, 2U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, Mixer, Play,
                     (&mixer, &c4, 1.0f, -0.3f, false, NULL)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, Mixer, Play,
                     (&mixer, &e4, 1.0f, 0.0f, false, NULL)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, Mixer, Play,
                     (&mixer, &g4, 1.0f, 0.3f, false, NULL)) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Audio, Buffer, Create, (&mixBuf, 44100U, 2U, 17640U)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, Mixer, RenderFloat,
                     (&mixer, mixBuf.samples, mixBuf.frameCount)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, WAV, Encode, (&mixBuf, &wavData, &wavSize)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Audio, WAV, Decode, (wavData, wavSize, &decoded)) ==
         STATUS_CONST(SUCCESS));

  if (play) {
    if (MODULE_CALL(Audio, Device, Open, (&dev, spec)) ==
        STATUS_CONST(SUCCESS)) {
      (void)MODULE_CALL(Audio, Device, WriteFloat,
                        (&dev, mixBuf.samples, mixBuf.frameCount));
      (void)MODULE_CALL(Audio, Device, Close, (&dev));
    }
  } else {
    assert(MODULE_CALL(Audio, Device, OpenBackend,
                       (&dev, spec, MODULE_CONST(Audio, Backend, HEADLESS))) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Audio, Device, WriteFloat,
                       (&dev, mixBuf.samples, mixBuf.frameCount)) ==
           STATUS_CONST(SUCCESS));
    assert(MODULE_CALL(Audio, Device, Close, (&dev)) == STATUS_CONST(SUCCESS));
  }

  printf("Audio demo OK: 44100Hz stereo, %zu frames, WAV=%zu bytes\n",
         decoded.frameCount, wavSize);

  MODULE_CALL(Audio, WAV, FreeBuffer, (&wavData));
  (void)MODULE_CALL(Audio, Buffer, Destroy, (&decoded));
  (void)MODULE_CALL(Audio, Buffer, Destroy, (&mixBuf));
  (void)MODULE_CALL(Audio, Buffer, Destroy, (&g4));
  (void)MODULE_CALL(Audio, Buffer, Destroy, (&e4));
  (void)MODULE_CALL(Audio, Buffer, Destroy, (&c4));
  return 0;
}
