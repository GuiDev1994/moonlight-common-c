// SPDX-License-Identifier: GPL-3.0-or-later
// Vibepollo controller speaker extension, following Nonary/moonlight-common-c
// PR #2. All multibyte fields and samples are little endian.
#pragma once
#include <stddef.h>
#include <stdint.h>

#define ML_SPEAKER_PCM_PACKET_TYPE 0x5602
#define ML_SPEAKER_PCM_HEADER_SIZE 32
#define ML_SPEAKER_BIND_MAGIC 0x55000009
#define ML_SPEAKER_BIND_SIZE 20
#define ML_SPEAKER_PCM_MAX_FRAMES 240
#define ML_SPEAKER_PCM_FRAME_BYTES 4
#define ML_SPEAKER_PCM_FLAG_DISCONTINUITY 0x0001
// Type-scoped: valid only for LI_CTYPE_PS controllers.
#define LI_CCAP_PS_SPEAKER_PCM 0x4000
#define ML_FF_CONTROLLER_SPEAKER_PCM 0x08

static inline uint16_t MlSpeakerRead16(const uint8_t* p) {
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}
static inline uint32_t MlSpeakerRead32(const uint8_t* p) {
    return (uint32_t)MlSpeakerRead16(p) | ((uint32_t)MlSpeakerRead16(p + 2) << 16);
}
static inline uint64_t MlSpeakerRead64(const uint8_t* p) {
    return (uint64_t)MlSpeakerRead32(p) | ((uint64_t)MlSpeakerRead32(p + 4) << 32);
}
static inline void MlSpeakerWrite16(uint8_t* p, uint16_t n) {
    p[0] = (uint8_t)n; p[1] = (uint8_t)(n >> 8);
}
static inline void MlSpeakerWrite32(uint8_t* p, uint32_t n) {
    MlSpeakerWrite16(p, (uint16_t)n); MlSpeakerWrite16(p + 2, (uint16_t)(n >> 16));
}
static inline void MlSpeakerWrite64(uint8_t* p, uint64_t n) {
    MlSpeakerWrite32(p, (uint32_t)n); MlSpeakerWrite32(p + 4, (uint32_t)(n >> 32));
}

// Payload: version=2, format=1 (48 kHz S16LE stereo), controller16, generation32,
// sequence32, sample-position64, frame-count16, flags16, nonzero owner64, samples.
static inline int MlSpeakerPcmValidate(const uint8_t* p, size_t size) {
    if (!p || size < ML_SPEAKER_PCM_HEADER_SIZE || p[0] != 2 || p[1] != 1 ||
        MlSpeakerRead16(p + 2) >= 16 || MlSpeakerRead32(p + 4) == 0 || MlSpeakerRead64(p + 24) == 0 ||
        (MlSpeakerRead16(p + 22) & ~ML_SPEAKER_PCM_FLAG_DISCONTINUITY) != 0) {
        return 0;
    }
    uint16_t frames = MlSpeakerRead16(p + 20);
    return frames > 0 && frames <= ML_SPEAKER_PCM_MAX_FRAMES &&
        MlSpeakerRead64(p + 12) <= UINT64_MAX - frames &&
        size == ML_SPEAKER_PCM_HEADER_SIZE + (size_t)frames * ML_SPEAKER_PCM_FRAME_BYTES;
}

// Reliable input packet sent immediately before the controller arrival on the
// same channel: BE32 size16, LE32 magic, LE16 slot, LE16 version1, LE64 owner.
static inline int MlSpeakerPcmBuildBinding(uint8_t* p, size_t size, uint16_t controller, uint64_t owner) {
    if (!p || size != ML_SPEAKER_BIND_SIZE || controller >= 16 || !owner) return 0;
    p[0] = p[1] = p[2] = 0; p[3] = ML_SPEAKER_BIND_SIZE - 4;
    MlSpeakerWrite32(p + 4, ML_SPEAKER_BIND_MAGIC);
    MlSpeakerWrite16(p + 8, controller);
    MlSpeakerWrite16(p + 10, 1);
    MlSpeakerWrite64(p + 12, owner);
    return 1;
}
