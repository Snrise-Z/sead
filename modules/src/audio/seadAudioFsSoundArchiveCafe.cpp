#include <audio/seadAudioFsSoundArchiveCafe.h>

#include <basis/seadNew.h>

namespace sead
{
bool AudioFsSoundArchiveCafe::open(const void* data)
{
    if (mIsFileAccessThreadSafe)
        enableThreadSafeFileAccess();

    Open(static_cast<const char*>(data));

    const u32 header_size = getFileHeader().GetInfoBlockSize();
    mHeaderBuffer = new (mHeap, 0x1000) u8[header_size];
    LoadHeader(mHeaderBuffer, header_size);

    if (mLoadLabelStringData)
    {
        const u32 label_string_data_size = getFileHeader().GetStringBlockSize();
        mLabelStringDataBuffer = new (mHeap, 0x1000) u8[label_string_data_size];
        LoadLabelStringData(mLabelStringDataBuffer, label_string_data_size);
    }

    return true;
}

void AudioFsSoundArchiveCafe::close()
{
    if (IsAvailable())
        Close();
}

}  // namespace sead
