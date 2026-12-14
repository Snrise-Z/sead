#include <heap/seadHeap.h>
#include <heap/seadHeapMgr.h>
#include <prim/seadScopedLock.h>
#include <stream/seadStream.h>

namespace sead
{
Heap::Heap(const SafeString& name, Heap* parent, void* address, size_t size,
           HeapDirection direction, bool enable_lock)
    : IDisposer(parent, HeapNullOption::UseSpecifiedOrContainHeap), INamable(name),
      hostio::Reflexible(), mStart(address), mSize(size), mParent(parent), mDirection(direction),
      mCS(parent)
{
    mFlag.setBit(Flag::cEnableWarning);

    u16 tag;
    do
    {
        tag = HeapMgr::sHeapCheckTag.fetchAdd(1);
    } while (tag == 0xffff);
    mHeapCheckTag = tag;

    mFlag.changeBit(Flag::cEnableLock, enable_lock);

    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());
    mChildren.initOffset(offsetof(Heap, mListNode));
    mDisposerList.initOffset(IDisposer::getListNodeOffset());
}

Heap::~Heap() = default;

void Heap::appendDisposer_(IDisposer* disposer)
{
    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());
    mDisposerList.pushBack(disposer);
}

void Heap::removeDisposer_(IDisposer* disposer)
{
    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());
    mDisposerList.erase(disposer);
}

Heap* Heap::findContainHeap_(const void* ptr)
{
    if (!isInclude(ptr))
        return nullptr;

    for (auto it = mChildren.begin(); it != mChildren.end(); ++it)
    {
        if (it->isInclude(ptr))
            return it->findContainHeap_(ptr);
    }

    return this;
}

// NON_MATCHING: codegen only: the compiler lays the range-filtered loop out before the unfiltered
// loop, so the entry test branches to one loop instead of falling through to it. The two loop
// bodies contain the same operations.
void Heap::dispose_(const void* begin, const void* end)
{
    mFlag.setBit(Flag::cDisposing);

    for (auto it = mDisposerList.begin(); it != mDisposerList.end();)
    {
        IDisposer* disposer = &*it;

        if (!disposer->mDisposerHeap)
        {
            ++it;
            continue;
        }

        if ((begin || end) && (disposer < begin || end <= disposer))
        {
            ++it;
            continue;
        }

        disposer->~IDisposer();
        it = mDisposerList.begin();
    }

    mFlag.resetBit(Flag::cDisposing);
}

// NON_MATCHING: codegen only: the list iterator's pointer advance adds the disposer base and the
// node offset in the opposite operand order; the arithmetic is otherwise identical.
void Heap::destruct_()
{
    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());

    mFlag.setBit(Flag::cDisposing);

    for (auto it = mDisposerList.begin(); it != mDisposerList.end();)
    {
        IDisposer* disposer = &*it;

        if (!disposer->mDisposerHeap)
        {
            ++it;
            continue;
        }

        disposer->~IDisposer();
        it = mDisposerList.begin();
    }

    mFlag.resetBit(Flag::cDisposing);

    HeapMgr::removeFromFindContainHeapCache_(this);

    Heap* parent = mParent;
    if (parent)
    {
        ScopedLock<CriticalSection> tree_lock(&HeapMgr::sHeapTreeLockCS);
        ConditionalScopedLock<CriticalSection> parent_lock(&parent->mCS, parent->isLockEnabled());
        parent->mChildren.erase(this);
    }
    else
    {
        HeapMgr::removeRootHeap(this);
    }
}

void Heap::pushBackChild_(Heap* child)
{
    ScopedLock<CriticalSection> tree_lock(&HeapMgr::sHeapTreeLockCS);
    ConditionalScopedLock<CriticalSection> lock(&mCS, isLockEnabled());
    mChildren.pushBack(child);
}

void Heap::dumpYAML(WriteStream& stream, int level) const
{
    ConditionalScopedLock<CriticalSection> lock(const_cast<CriticalSection*>(&mCS),
                                                isLockEnabled());

    FixedSafeString<128> string("");

    if (level > 0)
        string.append(' ', level);
    string.appendWithFormat("- name: \"%s\"\n", getName().cstr());
    stream.writeDecorationText(string);
    string.clear();

    if (level > 0)
        string.append(' ', level);
    string.appendWithFormat("  start_address: 0x%016llX\n", getStartAddress());
    stream.writeDecorationText(string);
    string.clear();

    if (level > 0)
        string.append(' ', level);
    string.appendWithFormat("  end_address: 0x%016llX\n", getEndAddress());
    stream.writeDecorationText(string);
    string.clear();

    if (level > 0)
        string.append(' ', level);
    string.appendWithFormat("  parent: %s\n", mParent ? mParent->getName().cstr() : "--");
    stream.writeDecorationText(string);
    string.clear();

    if (level > 0)
        string.append(' ', level);
    string.appendWithFormat("  direction: %s\n",
                            mDirection == cHeapDirection_Forward ? "Forward" : "Reverse");
    stream.writeDecorationText(string);
    string.clear();

    if (level > 0)
        string.append(' ', level);
    string.appendWithFormat("  size: %llu\n", getSize());
    stream.writeDecorationText(string);
    string.clear();

    if (level > 0)
        string.append(' ', level);
    string.appendWithFormat("  free_size: %llu\n", getFreeSize());
    stream.writeDecorationText(string);
    string.clear();

    if (level > 0)
        string.append(' ', level);
    string.appendWithFormat("  max_allocatable_size: %llu\n", getMaxAllocatableSize(sizeof(void*)));
    stream.writeDecorationText(string);
}

void Heap::genInformation_(hostio::Context*) {}

void Heap::makeMetaString_(BufferedSafeString* string)
{
    const f32 free_ratio = static_cast<f32>(getFreeSize()) / static_cast<f32>(getSize());
    const s32 value = static_cast<s32>((1.0f - free_ratio) * 10.0f) * 10;
    string->format("$SEAD_META_HEAP_%03d", value);
}

}  // namespace sead
