#pragma once

#include <framework/seadHeapPolicies.h>
#include <framework/seadMethodTree.h>
#include <framework/seadTaskBase.h>
#include <heap/seadHeapMgr.h>
#include <thread/seadCriticalSection.h>

namespace sead
{
class DelegateThread;
class Framework;
class Heap;
class NullFaderTask;

class TaskMgr final : public sead::hostio::Node
{
public:
    struct InitializeArg
    {
    public:
        InitializeArg(const TaskBase::CreateArg& roottask_arg);

        u32 create_queue_size;
        u32 prepare_stack_size;
        s32 prepare_priority;
        const TaskBase::CreateArg& roottask_create_arg;
        Heap* heap;
        Framework* parent_framework;
    };

    class TaskCreateContextMgr : public ListImpl
    {
    public:
        class Context
        {
        public:
            Context() : mTask(nullptr) {}

            // While the context is unused this pointer links it into the free list.
            union
            {
                Context* mNextFree;
                TaskBase* mTask;
            };
            TaskBase::CreateArg mCreateArg;         // 0x08
            DelegateEvent<TaskBase*> mCreateEvent;  // 0xc0
            ListNode mListNode;                     // 0xe0
        };

        TaskCreateContextMgr() : mFreeListHead(nullptr), mBuffer(nullptr), mCapacity(0) {}

        Context* alloc_()
        {
            if (size() >= mCapacity)
                return nullptr;

            Context* ctx = mFreeListHead;
            if (ctx != nullptr)
                mFreeListHead = ctx->mNextFree;
            ctx->mNextFree = nullptr;
            return ctx;
        }

        void free_(Context* ctx)
        {
            ctx->mNextFree = mFreeListHead;
            mFreeListHead = ctx;
        }

        Context* find_(const TaskBase* task)
        {
            ListNode* node = ListImpl::front();
            while (node != nullptr)
            {
                Context* ctx = toContext_(node);
                if (ctx->mTask == task)
                    return ctx;

                node = node->next();
                if (node == &mStartEnd)
                    node = nullptr;
            }
            return nullptr;
        }

        Context* front_()
        {
            ListNode* node = ListImpl::front();
            return node != nullptr ? toContext_(node) : nullptr;
        }

        void pushBack_(Context* ctx) { ListImpl::pushBack(&ctx->mListNode); }

        void erase_(Context* ctx) { ListImpl::erase(&ctx->mListNode); }

        static Context* toContext_(ListNode* node)
        {
            return reinterpret_cast<Context*>(reinterpret_cast<char*>(node) -
                                              offsetof(Context, mListNode));
        }

        Context* mFreeListHead;  // 0x18
        Context* mBuffer;        // 0x20
        s32 mCapacity;           // 0x28
    };

public:
    static TaskMgr* initialize(const InitializeArg& arg);

    TaskMgr(const InitializeArg& arg);

    void doInit_();
    void prepare_(Thread* thread, MessageQueue::Element msg);
    void createHeap_(HeapArray* heap_array, const TaskBase::CreateArg& arg);
    TaskBase* doCreateTask_(const TaskBase::CreateArg& arg, HeapArray* heap_array);
    bool doRequestCreateTask_(const TaskBase::CreateArg& arg,
                              DelegateEvent<TaskBase*>::Slot* create_callback);
    void appendToList_(TaskBase::List& ls, TaskBase* task);
    bool changeTaskState_(TaskBase* task, TaskBase::State state);
    bool destroyable_(TaskBase* task);
    void calcCreation_();
    void calcDestruction_();
    void destroyTaskSync(TaskBase* task);
    void doDestroyTask_(TaskBase* task);
    void destroyAllAndCreateRoot();
    void finalize();

    void beforeCalc();
    void afterCalc();

    TaskBase* createTaskSync(const TaskBase::CreateArg& arg);

    template <typename T>
    T* createSingletonTaskSync(const TaskBase::CreateArg& arg)
    {
        TaskBase::CreateArg arg_ = arg;
        arg_.instance_cb = &T::setInstance_;

        TaskBase* task = createTaskSync(arg_);

        T* derived = DynamicCast<T>(task);
        SEAD_ASSERT(derived != nullptr);

        return T::instance();
    }

    CriticalSection mCriticalSection;
    Framework* mParentFramework;
    DelegateThread* mPrepareThread;
    NullFaderTask* mNullFaderTask;
    TaskBase::List mPrepareList;
    TaskBase::List mPrepareDoneList;
    TaskBase::List mActiveList;
    TaskBase::List mStaticList;
    TaskBase::List mDyingList;
    TaskBase::List mDestroyableList;
    HeapArray mHeapArray;
    TaskCreateContextMgr* mTaskCreateContextMgr;
    u32 mMaxCreateQueueSize;
    TaskBase* mRootTask;
    TaskBase::CreateArg mRootTaskCreateArg;
    TaskMgr::InitializeArg mInitializeArg;
    MethodTreeNode mCalcDestructionTreeNode;
};

}  // namespace sead

#define SEAD_TASK_SINGLETON(CLASS)                                                                 \
public:                                                                                            \
    class SingletonDisposer_                                                                       \
    {                                                                                              \
    public:                                                                                        \
        ~SingletonDisposer_()                                                                      \
        {                                                                                          \
            if (mActive)                                                                           \
                CLASS::sInstance = nullptr;                                                        \
        }                                                                                          \
                                                                                                   \
        bool mActive = false;                                                                      \
    };                                                                                             \
                                                                                                   \
    static CLASS* instance()                                                                       \
    {                                                                                              \
        return sInstance;                                                                          \
    }                                                                                              \
    static void setInstance_(sead::TaskBase* task);                                                \
    static void deleteInstance();                                                                  \
                                                                                                   \
    CLASS(const CLASS&) = delete;                                                                  \
    CLASS& operator=(const CLASS&) = delete;                                                       \
    CLASS(CLASS&&) = delete;                                                                       \
    CLASS& operator=(CLASS&&) = delete;                                                            \
                                                                                                   \
protected:                                                                                         \
    static CLASS* sInstance;                                                                       \
                                                                                                   \
    friend class SingletonDisposer_;                                                               \
    SingletonDisposer_ mSingletonDisposer;

#define SEAD_TASK_SINGLETON_IMPL(CLASS)                                                            \
    void CLASS::setInstance_(sead::TaskBase* task)                                                 \
    {                                                                                              \
        if (!sInstance)                                                                            \
        {                                                                                          \
            sInstance = static_cast<CLASS*>(task);                                                 \
            sInstance->mSingletonDisposer.mActive = true;                                          \
        }                                                                                          \
        else                                                                                       \
        {                                                                                          \
            SEAD_ASSERT_MSG(false, "Create Singleton Twice (%s) : addr %p", #CLASS, sInstance);    \
        }                                                                                          \
    }                                                                                              \
                                                                                                   \
    void CLASS::deleteInstance()                                                                   \
    {                                                                                              \
        if (sInstance)                                                                             \
        {                                                                                          \
            sInstance->mTaskMgr->destroyTaskSync(sInstance);                                       \
            sInstance = nullptr;                                                                   \
        }                                                                                          \
    }                                                                                              \
                                                                                                   \
    CLASS* CLASS::sInstance = nullptr;
