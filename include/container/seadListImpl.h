#ifndef SEAD_LIST_IMPL_H_
#define SEAD_LIST_IMPL_H_

#include <basis/seadTypes.h>
#include <prim/seadPtrUtil.h>

namespace sead
{
class Random;

template <typename T>
class ObjList;

class ListNode
{
public:
    ListNode* next() const { return mNext; }
    ListNode* prev() const { return mPrev; }
    bool isLinked() const { return mNext || mPrev; }

    /// Clears the node so that it can be inserted into a list again.
    void init_()
    {
        mNext = nullptr;
        mPrev = nullptr;
    }

private:
    friend class ListImpl;
    template <typename T>
    friend class ObjList;

    void insertBack_(ListNode* node);
    void insertFront_(ListNode* node);
    void erase_();

    ListNode* mPrev = nullptr;
    ListNode* mNext = nullptr;
};

class ListImpl
{
public:
    __attribute__((always_inline)) ListImpl() : mStartEnd(), mCount(0)
    {
        mStartEnd.mNext = &mStartEnd;
        mStartEnd.mPrev = &mStartEnd;
    }

    bool isEmpty() const { return mCount == 0; }
    s32 size() const { return mCount; }

    void reverse();
    void shuffle();
    void shuffle(Random* random);
    bool checkLinks() const;

protected:
    using CompareCallbackImpl = int (*)(const void*, const void*);

    template <class T, class ComparePredicate>
    void sort(s32 offset, const ComparePredicate& cmp)
    {
        this->mergeSort<T, ComparePredicate>(offset, cmp);
    }

    template <class T, class ComparePredicate>
    void mergeSort(s32 offset, const ComparePredicate& cmp)
    {
        this->mergeSortImpl_<T, ComparePredicate>(mStartEnd.mNext, mStartEnd.mPrev, size(), offset,
                                                  cmp);
    }

    void pushBack(ListNode* item)
    {
        mStartEnd.insertFront_(item);
        ++mCount;
    }

    void pushFront(ListNode* item)
    {
        mStartEnd.insertBack_(item);
        ++mCount;
    }

    ListNode* popBack();
    ListNode* popFront();

    void insertBefore(ListNode* node, ListNode* node_to_insert)
    {
        node->insertFront_(node_to_insert);
        ++mCount;
    }

    void insertAfter(ListNode* node, ListNode* node_to_insert)
    {
        node->insertBack_(node_to_insert);
        ++mCount;
    }

    void erase(ListNode* item)
    {
        item->erase_();
        --mCount;
    }

    ListNode* front() const { return mCount > 0 ? mStartEnd.mNext : nullptr; }
    ListNode* back() const { return mCount > 0 ? mStartEnd.mPrev : nullptr; }
    ListNode* nth(int n) const;
    s32 indexOf(const ListNode*) const;

    void swap(ListNode* n1, ListNode* n2);
    void moveAfter(ListNode* basis, ListNode* n);
    void moveBefore(ListNode* basis, ListNode* n);

    ListNode* find(const void* ptr, s32 offset, CompareCallbackImpl cmp) const;
    void uniq(s32 offset, CompareCallbackImpl cmp);

    void clear();

    // FIXME: this should take an rvalue reference for predicate.
    template <class T, class ComparePredicate>
    static void mergeSortImpl_(ListNode* front, ListNode* back, s32 num, s32 offset,
                               const ComparePredicate& predicate);

protected:
    ListNode mStartEnd;
    s32 mCount;
};

// NON_MATCHING: while merging, clang keeps both run lengths in registers, folds the leftover of
// the first run into a single copy of the move loop and orders the run-length tests differently;
// the original spills one run length to the stack, keeps a separate flag for whether the second
// run is non-empty and emits an extra copy of the leftover loop. Only the code generation differs.
template <class T, class ComparePredicate>
void ListImpl::mergeSortImpl_(ListNode* front, ListNode* back, s32 num, s32 offset,
                              const ComparePredicate& predicate)
{
    const auto toObject = [offset](ListNode* node) {
        return static_cast<const T*>(PtrUtil::addOffset(node, -offset));
    };

    if (num >= 9)
    {
        s32 half = num / 2;
        ListNode* mid = front;
        for (s32 i = 1; i < half; ++i)
            mid = mid->next();

        ListNode* leftBound = front->prev();
        ListNode* midNext = mid->next();
        s32 rest = num - half;

        mergeSortImpl_<T, ComparePredicate>(front, mid, half, offset, predicate);

        // The first run has been sorted and relinked, so the node that now precedes the second run
        // is the tail of the sorted first run. That node is the head of the second run once the
        // second run is sorted as well.
        ListNode* firstTail = midNext->prev();

        mergeSortImpl_<T, ComparePredicate>(midNext, back, rest, offset, predicate);

        ListNode* p1 = leftBound->next();
        ListNode* p2 = firstTail->next();
        ListNode* out = leftBound;
        s32 n1 = half;
        s32 n2 = rest;
        while (n1 > 0 || n2 > 0)
        {
            if (n2 == 0)
            {
                while (n1 > 0)
                {
                    ListNode* next = p1->next();
                    p1->erase_();
                    out->insertBack_(p1);
                    out = p1;
                    p1 = next;
                    --n1;
                }
                break;
            }

            while (n1 > 0 && predicate(toObject(p1), toObject(p2)) <= 0)
            {
                ListNode* next = p1->next();
                p1->erase_();
                out->insertBack_(p1);
                out = p1;
                p1 = next;
                --n1;
            }

            ListNode* next = p2->next();
            p2->erase_();
            out->insertBack_(p2);
            out = p2;
            p2 = next;
            --n2;
        }
        return;
    }

    // Insertion sort the remaining nodes.
    if (num < 2)
        return;

    ListNode* end = back->next();
    ListNode* node = front->next();
    if (node == end)
        return;

    ListNode* leftBound = front->prev();
    while (true)
    {
        ListNode* prev = node->prev();
        ListNode* next = node->next();
        if (predicate(toObject(prev), toObject(node)) > 0)
        {
            while (true)
            {
                prev = prev->prev();
                if (prev == leftBound || predicate(toObject(prev), toObject(node)) <= 0)
                    break;
            }
            node->erase_();
            prev->insertBack_(node);
        }

        if (next == end)
            break;
        node = next;
    }
}

}  // namespace sead

#endif  // SEAD_LIST_IMPL_H_
