#include <audio/seadAudioSoundArchiveBaseCafe.h>

#include <audio/seadAudioFsSoundArchiveCafe.h>
#include <audio/seadAudioMemorySoundArchiveCafe.h>
#include <basis/seadNew.h>

namespace sead
{
// The destructors of the Cafe sound archives are kept in one translation unit so that the derived
// classes can inline the (empty) base destructor, exactly like the original code does. Defining the
// base destructor out of line also gives the class a key function, which makes the compiler emit
// the base vtable and its RTTI virtuals.
AudioSoundArchiveBaseCafe::~AudioSoundArchiveBaseCafe() = default;

AudioFsSoundArchiveCafe::~AudioFsSoundArchiveCafe()
{
    if (IsAvailable())
        Close();

    if (mHeaderBuffer)
    {
        delete[] mHeaderBuffer;
        mHeaderBuffer = nullptr;
    }

    if (mLabelStringDataBuffer)
    {
        delete[] mLabelStringDataBuffer;
        mLabelStringDataBuffer = nullptr;
    }
}

AudioMemorySoundArchiveCafe::~AudioMemorySoundArchiveCafe()
{
    if (IsAvailable())
        Finalize();
}
}  // namespace sead
