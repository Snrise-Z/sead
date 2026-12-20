#include <audio/seadAudioMemorySoundArchiveCafe.h>

namespace sead
{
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
