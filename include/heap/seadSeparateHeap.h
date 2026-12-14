#pragma once

#include "container/seadOffsetList.h"
#include "heap/seadHeap.h"

namespace sead
{
class SeparateHeap : public Heap
{
    SEAD_RTTI_OVERRIDE(SeparateHeap, Heap)
public:
    static u64 getManagementAreaSize(u64 numBlocks);

    static SeparateHeap* create(const SafeString& name, void* buffer, u64 areaSize, void* address,
                                u64 size, bool enableWarning);

    void destroy() override;
    size_t adjust() override;
    void* tryAlloc(size_t size, s32 alignment) override;
    void free(void* ptr) override;
    void* resizeFront(void* p_void, size_t size) override;
    void* resizeBack(void* p_void, size_t size) override;
    void freeAll() override;
    uintptr_t getStartAddress() const override;
    uintptr_t getEndAddress() const override;
    size_t getSize() const override;
    size_t getFreeSize() const override;
    size_t getMaxAllocatableSize(int alignment) const override;
    bool isInclude(const void* p_void) const override;
    bool isEmpty() const override;
    bool isFreeable() const override;
    bool isResizable() const override;
    bool isAdjustable() const override;
    void dump() const override;
    void dumpYAML(WriteStream& stream, int i) const override;
    void genInformation_(hostio::Context* context) override;

protected:
    // Descriptor of one allocation region tracked by this heap. The block array is allocated as a
    // trailing array after the SeparateHeap object itself.
    struct Block
    {
        union
        {
            void* mAddress;  // 0x0 (region address while the block tracks a region)
            Block* mNext;    // 0x0 (next block while the block is in the pool)
        };
        size_t mSize;        // 0x8
        ListNode mListNode;  // 0x10
    };

    SeparateHeap(const SafeString& name, Heap* parent, void* address, size_t size,
                 HeapDirection direction, bool);
    ~SeparateHeap() override;

    OffsetList<Block> mFreeList;  // 0xe0
    Block* mFreeBlockPool;        // 0xf8
    Block* mBlockArray;           // 0x100
    u32 mBlockCount;              // 0x108
};
}  // namespace sead
