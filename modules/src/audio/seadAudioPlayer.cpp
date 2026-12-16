#include <audio/seadAudioPlayer.h>

namespace sead
{
AudioPlayer::~AudioPlayer() = default;

void AudioPlayer::initialize() {}

void AudioPlayer::finalize() {}

void AudioPlayer::calc() {}

u32 AudioPlayer::startSound(SoundHandle*, u32)
{
    return 0;
}

u32 AudioPlayer::startSound(SoundHandle*, const char*)
{
    return 0;
}

u32 AudioPlayer::holdSound(SoundHandle*, u32)
{
    return 0;
}

u32 AudioPlayer::holdSound(SoundHandle*, const char*)
{
    return 0;
}

u32 AudioPlayer::getSoundCount() const
{
    return 0;
}

const char* AudioPlayer::getSoundName(u32) const
{
    return nullptr;
}

s32 AudioPlayer::getSoundId(const char*) const
{
    return -1;
}

}  // namespace sead
