#include <audio/seadAudioMemorySoundArchiveCafe.h>

namespace sead
{
AudioMemorySoundArchiveCafe::~AudioMemorySoundArchiveCafe()
{
    if (IsAvailable())
        Finalize();
}

bool AudioMemorySoundArchiveCafe::open(const void* data)
{
    Initialize(data);
    return true;
}

void AudioMemorySoundArchiveCafe::close()
{
    if (IsAvailable())
        Finalize();
}

}  // namespace sead
