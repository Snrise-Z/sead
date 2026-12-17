#include <filedevice/seadPathPrefixFileDevice.h>
#include <prim/seadSafeString.h>

namespace sead
{
PathPrefixFileDevice::PathPrefixFileDevice(const SafeString& name, FileDevice* fileDevice,
                                           const SafeString& prefix)
    : FileDevice(name), mFileDevice(fileDevice), mPrefix()
{
    if (fileDevice != nullptr)
        mPrefix.copy(prefix);
}

PathPrefixFileDevice::~PathPrefixFileDevice()
{
#ifdef MATCHING_HACK_NX_CLANG
    // Keep the vtable pointer update, which the compiler would otherwise drop.
    asm("");
#endif
}

FileDevice* PathPrefixFileDevice::doOpen_(FileHandle* handle, const SafeString& path,
                                          FileOpenFlag flag)
{
    FixedSafeString<512> prefixedPath;
    makePath_(&prefixedPath, path);
    return mFileDevice->tryOpen(handle, prefixedPath, flag, handle->getDivSize());
}

bool PathPrefixFileDevice::doGetFileSize_(u32* fileSize, const SafeString& path)
{
    FixedSafeString<512> prefixedPath;
    makePath_(&prefixedPath, path);
    return mFileDevice->tryGetFileSize(fileSize, prefixedPath);
}

bool PathPrefixFileDevice::doIsExistFile_(bool* exists, const SafeString& path)
{
    FixedSafeString<512> prefixedPath;
    makePath_(&prefixedPath, path);
    return mFileDevice->tryIsExistFile(exists, prefixedPath);
}

bool PathPrefixFileDevice::doIsExistDirectory_(bool* exists, const SafeString& path)
{
    FixedSafeString<512> prefixedPath;
    makePath_(&prefixedPath, path);
    return mFileDevice->tryIsExistDirectory(exists, prefixedPath);
}

FileDevice* PathPrefixFileDevice::doOpenDirectory_(DirectoryHandle* handle, const SafeString& path)
{
    FixedSafeString<512> prefixedPath;
    makePath_(&prefixedPath, path);
    return mFileDevice->tryOpenDirectory(handle, prefixedPath);
}

bool PathPrefixFileDevice::doMakeDirectory_(const SafeString& path, u32 x)
{
    FixedSafeString<512> prefixedPath;
    makePath_(&prefixedPath, path);
    return mFileDevice->tryMakeDirectory(prefixedPath, x);
}

void PathPrefixFileDevice::traceFilePath(const SafeString& path) const
{
    FixedSafeString<512> prefixedPath;
    makePath_(&prefixedPath, path);
    mFileDevice->traceFilePath(prefixedPath);
}

void PathPrefixFileDevice::traceDirectoryPath(const SafeString& path) const
{
    FixedSafeString<512> prefixedPath;
    makePath_(&prefixedPath, path);
    mFileDevice->traceDirectoryPath(prefixedPath);
}

void PathPrefixFileDevice::resolveFilePath(BufferedSafeString* out, const SafeString& path) const
{
    FixedSafeString<512> prefixedPath;
    makePath_(&prefixedPath, path);
    mFileDevice->resolveFilePath(out, prefixedPath);
}

void PathPrefixFileDevice::resolveDirectoryPath(BufferedSafeString* out,
                                                const SafeString& path) const
{
    FixedSafeString<512> prefixedPath;
    makePath_(&prefixedPath, path);
    mFileDevice->resolveDirectoryPath(out, prefixedPath);
}

}  // namespace sead
