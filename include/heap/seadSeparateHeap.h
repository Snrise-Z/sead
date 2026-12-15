#pragma once

#include "container/seadListImpl.h"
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
    // Descriptor of one allocated region. The block array is allocated as a trailing array after
    // the SeparateHeap object itself, and unused descriptors are kept in a singly linked pool.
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

    // List of blocks in use, ordered by region address. The list node lives at a fixed offset
    // inside Block, so it is converted back with a compile-time offset.
    class BlockList : public ListImpl
    {
    public:
        class iterator
        {
        public:
            explicit iterator(Block* block) : mBlock(block) {}
            bool operator!=(const iterator& other) const { return mBlock != other.mBlock; }
            iterator& operator++()
            {
                mBlock = toBlock_(mBlock->mListNode.next());
                return *this;
            }
            Block& operator*() const { return *mBlock; }
            Block* operator->() const { return mBlock; }

        private:
            Block* mBlock;
        };

        iterator begin() const { return iterator(toBlock_(mStartEnd.next())); }
        iterator end() const { return iterator(toBlock_(const_cast<ListNode*>(&mStartEnd))); }

        ListNode* firstNode() const { return mStartEnd.next(); }
        ListNode* endNode() const { return const_cast<ListNode*>(&mStartEnd); }
        static Block* toBlock(ListNode* node) { return toBlock_(node); }

        Block* front() const
        {
            if (mCount == 0)
                return nullptr;
            return toBlock_(mStartEnd.next());
        }

        void pushBack(Block* block) { ListImpl::pushBack(&block->mListNode); }
        void insertBefore(const Block* basis, Block* block)
        {
            ListImpl::insertBefore(&const_cast<Block*>(basis)->mListNode, &block->mListNode);
        }
        void erase(Block* block) { ListImpl::erase(&block->mListNode); }

        Block* prev(const Block* block) const
        {
            ListNode* node = block->mListNode.prev();
            if (node == &mStartEnd)
                return nullptr;
            return toBlock_(node);
        }
        Block* next(const Block* block) const
        {
            ListNode* node = block->mListNode.next();
            if (node == &mStartEnd)
                return nullptr;
            return toBlock_(node);
        }

    private:
        static Block* toBlock_(ListNode* node)
        {
            return reinterpret_cast<Block*>(reinterpret_cast<char*>(node) -
                                            offsetof(Block, mListNode));
        }
    };

    SeparateHeap(const SafeString& name, Heap* parent, void* address, size_t size,
                 HeapDirection direction, bool enableWarning, u64 areaSize);
    ~SeparateHeap() override;

    BlockList mBlockList;   // 0xe0
    Block* mFreeBlockPool;  // 0xf8
    Block* mBlockArray;     // 0x100
    u32 mBlockCount;        // 0x108
};
}  // namespace sead
