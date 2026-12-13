#pragma once

#include "heap/seadHeap.h"

namespace sead
{
class UnitHeap : public Heap
{
    SEAD_RTTI_OVERRIDE(UnitHeap, Heap)
public:
    static UnitHeap* create(size_t size, const SafeString& name, u32 unit_size, s32 alignment,
                            Heap* parent, bool enable_lock);
    static UnitHeap* tryCreate(size_t size, const SafeString& name, u32 unit_size, s32 alignment,
                               Heap* parent, bool enable_lock);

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
    UnitHeap(const SafeString& name, Heap* parent, void* address, size_t size,
             HeapDirection direction, u32 unit_size, bool enable_lock);
    ~UnitHeap() override;

    void doCreate(s32 alignment, bool enable_lock, Heap* parent);

private:
    u32 mUnitSize;         // 0xdc
    void* mAreaStart;      // 0xe0
    size_t mAreaSize;      // 0xe8
    size_t mFreeSize;      // 0xf0
    void* mFreeList;       // 0xf8
    void* mUnitHeapStart;  // 0x100
};
static_assert(sizeof(UnitHeap) == 0x108, "sead::UnitHeap size mismatch");
}  // namespace sead
