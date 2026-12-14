#include <basis/seadNew.h>
#include <framework/seadFaderTaskBase.h>
#include <framework/seadFramework.h>
#include <framework/seadMethodTreeMgr.h>
#include <framework/seadNullFaderTask.h>
#include <framework/seadTaskBase.h>
#include <framework/seadTaskMgr.h>
#include <heap/seadExpHeap.h>
#include <prim/seadSafeString.h>
#include <prim/seadScopedLock.h>
#include <resource/seadResourceMgr.h>
#include <thread/seadDelegateThread.h>

namespace sead
{
TaskMgr::InitializeArg::InitializeArg(const TaskBase::CreateArg& roottask_arg)
    : create_queue_size(0x20), prepare_stack_size(0x10000), prepare_priority(-1),
      roottask_create_arg(roottask_arg), heap(nullptr), parent_framework(nullptr)
{
}

TaskMgr* TaskMgr::initialize(const InitializeArg& arg)
{
    return new (arg.heap, 8) TaskMgr(arg);
}

// NON_MATCHING: only register allocation, instruction scheduling and the strength reduction of
// the initial ExpHeap loop differ; the logic is identical.
TaskMgr::TaskMgr(const InitializeArg& arg)
    : mCriticalSection(), mParentFramework(arg.parent_framework), mPrepareThread(nullptr),
      mNullFaderTask(nullptr), mPrepareList(), mPrepareDoneList(), mActiveList(), mStaticList(),
      mDyingList(), mDestroyableList(), mMaxCreateQueueSize(arg.create_queue_size),
      mRootTaskCreateArg(), mInitializeArg(arg), mCalcDestructionTreeNode()
{
    for (s32 i = 0; i < HeapMgr::getRootHeapNum(); i++)
        mHeapArray.mHeaps[i] = ExpHeap::create(0, "sead::TaskMgr", HeapMgr::getRootHeap(i), 8,
                                               Heap::cHeapDirection_Forward, false);

    doInit_();

    mRootTaskCreateArg = arg.roottask_create_arg;
    mRootTask = nullptr;
    mRootTaskCreateArg.created_task = &mRootTask;
    mRootTaskCreateArg.tag = TaskBase::cApp;
    mRootTaskCreateArg.fader = nullptr;

    ScopedLock<CriticalSection> lock(&mCriticalSection);
    if (mRootTaskCreateArg.fader != nullptr)
        mRootTaskCreateArg.fader->startAsCreate_(mRootTaskCreateArg);
    else
        doRequestCreateTask_(mRootTaskCreateArg, nullptr);
}

// NON_MATCHING: only register allocation and instruction scheduling (the delegate construction and
// the context free-list loop) differ; the logic is identical.
void TaskMgr::doInit_()
{
    Heap* heap = mHeapArray.getPrimaryHeap();

    mPrepareThread = new (heap, 8) DelegateThread(
        "Prepare Thread",
        new (heap, 8) Delegate2<TaskMgr, Thread*, MessageQueue::Element>(this, &TaskMgr::prepare_),
        heap,
        mInitializeArg.prepare_priority == -1 ? Thread::cDefaultPriority :
                                                mInitializeArg.prepare_priority,
        MessageQueue::BlockType::Blocking, 0x7fffffff, mInitializeArg.prepare_stack_size, 0x20);

    mPrepareThread->start();

    HeapArray faderHeapArray;
    faderHeapArray.mHeaps[0] = heap;

    TaskConstructArg constructArg;
    constructArg.heap_array = &faderHeapArray;
    constructArg.mgr = this;
    constructArg.param = nullptr;

    mNullFaderTask = new (heap, 8) NullFaderTask(constructArg);
    mNullFaderTask->setName("NullFader");
    mNullFaderTask->mState = TaskBase::cRunning;

    TaskCreateContextMgr* ctxMgr = new (heap, 8) TaskCreateContextMgr();

    const s32 count = mMaxCreateQueueSize;
    if (count > 0)
    {
        TaskCreateContextMgr::Context* buffer = reinterpret_cast<TaskCreateContextMgr::Context*>(
            AllocBuffer(count * sizeof(TaskCreateContextMgr::Context), heap, 8));
        if (buffer != nullptr)
        {
            ctxMgr->mFreeListHead = buffer;

            for (s32 i = 0; i < count - 1; i++)
                buffer[i].mNextFree = &buffer[i + 1];
            buffer[count - 1].mNextFree = nullptr;

            ctxMgr->mBuffer = buffer;
            ctxMgr->mCapacity = count;
        }
    }

    mTaskCreateContextMgr = ctxMgr;
}

// NON_MATCHING: only register allocation and the strength reduction of the heap adjust loop differ;
// the logic is identical.
void TaskMgr::prepare_(Thread* thread, MessageQueue::Element msg)
{
    TaskBase* task = nullptr;
    {
        ScopedLock<CriticalSection> lock(&mCriticalSection);

        auto it = mPrepareList.begin();
        if (it != mPrepareList.end())
            task = *it;
    }

    if (task != nullptr)
    {
        ScopedCurrentHeapSetter heapSetter(task->mHeapArray.mHeaps[task->mHeapArray.mPrimaryIndex]);

        task->prepare();

        TaskCreateContextMgr::Context* ctx = mTaskCreateContextMgr->find_(task);
        for (s32 i = 0; i < HeapMgr::getRootHeapNum(); i++)
        {
            const HeapPolicy& policy = ctx->mCreateArg.heap_policies.mPolicies[i];
            if (policy.adjust)
                task->adjustHeapWithSlackWithoutLock_(i, policy.adjust_slack);
        }

        {
            ScopedLock<CriticalSection> lock(&mCriticalSection);
            if (task->mState != TaskBase::cPrepareDone)
            {
                task->mState = TaskBase::cPrepareDone;
                task->mTaskListNode.erase();
            }
        }
    }

    Thread::yield();
}

// NON_MATCHING: only register allocation, instruction scheduling and loop strength reduction
// differ; the logic is identical.
void TaskMgr::createHeap_(HeapArray* heap_array, const TaskBase::CreateArg& arg)
{
    heap_array->mPrimaryIndex = arg.heap_policies.mPrimaryIndex;

    ScopedLock<CriticalSection> lock(&mCriticalSection);

    for (s32 i = 0; i < HeapMgr::getRootHeapNum(); i++)
    {
        const HeapPolicy& policy = arg.heap_policies.mPolicies[i];
        Heap* heap = nullptr;

        if (!policy.dont_create)
        {
            Heap* parent = policy.parent;
            if (parent == nullptr)
            {
                if (arg.parent != nullptr)
                    parent = arg.parent->mHeapArray.mHeaps[i];
                else
                    parent = mHeapArray.mHeaps[i];
            }

            if (parent != nullptr)
            {
                Heap::HeapDirection direction =
                    policy.temporary ? Heap::cHeapDirection_Reverse : Heap::cHeapDirection_Forward;
                if (policy.create_slack == 0 || policy.size == 0)
                {
                    size_t maxSize = parent->getMaxAllocatableSize(8);
                    if (maxSize > policy.create_slack)
                        heap = ExpHeap::create(maxSize - policy.create_slack, "TaskHeap", parent, 8,
                                               direction, false);
                }
                else
                {
                    heap = ExpHeap::create(policy.size, "TaskHeap", parent, 8, direction, false);
                }
            }
        }

        heap_array->mHeaps[i] = heap;
    }
}

// NON_MATCHING: only register allocation and instruction scheduling differ; the logic is identical.
TaskBase* TaskMgr::doCreateTask_(const TaskBase::CreateArg& arg, HeapArray* heap_array)
{
    ScopedLock<CriticalSection> lock(&mCriticalSection);

    TaskClassID factory = arg.factory;

    TaskBase* task;
    {
        ScopedCurrentHeapSetter heapSetter(heap_array->mHeaps[heap_array->mPrimaryIndex]);

        TaskConstructArg constructArg;
        constructArg.heap_array = heap_array;
        constructArg.mgr = this;
        constructArg.param = arg.parameter;

        task = factory.create(constructArg);
    }

    task->mClassID = factory;
    task->mTag = arg.tag;

    if (arg.parent != nullptr)
        arg.parent->pushBackChild(task);

    return task;
}

// NON_MATCHING: only register allocation, instruction scheduling and loop strength reduction
// differ; the logic is identical.
TaskBase* TaskMgr::createTaskSync(const TaskBase::CreateArg& arg)
{
    ScopedLock<CriticalSection> lock(&mCriticalSection);

    HeapArray heap_array;
    createHeap_(&heap_array, arg);
    TaskBase* task = doCreateTask_(arg, &heap_array);

    for (s32 i = 0; i < HeapMgr::getRootHeapNum(); i++)
    {
        if (heap_array.mHeaps[i] != nullptr)
            heap_array.mHeaps[i]->setName(task->getName());
    }

    if (arg.instance_cb != nullptr)
        arg.instance_cb(task);

    task->mState = TaskBase::cPrepare;

    {
        ScopedCurrentHeapSetter heapSetter(heap_array.mHeaps[heap_array.mPrimaryIndex]);
        task->prepare();
    }

    for (s32 i = 0; i < HeapMgr::getRootHeapNum(); i++)
    {
        const HeapPolicy& policy = arg.heap_policies.mPolicies[i];
        if (policy.adjust)
            task->adjustHeapWithSlackWithoutLock_(i, policy.adjust_slack);
    }

    {
        ScopedLock<CriticalSection> lock(&mCriticalSection);
        if (task->mState != TaskBase::cPrepareDone)
        {
            task->mState = TaskBase::cPrepareDone;
            task->mTaskListNode.erase();
        }
    }

    {
        ScopedLock<CriticalSection> lock(&mCriticalSection);
        if (task->mState != TaskBase::cRunning)
        {
            task->mState = TaskBase::cRunning;
            task->mTaskListNode.erase();
            appendToList_(mActiveList, task);
            task->enterCommon();
        }
    }

    if (arg.create_callback != nullptr)
    {
        DelegateEvent<TaskBase*> event;
        event.connect(*arg.create_callback);
        event.emit(task);
    }

    if (arg.created_task != nullptr)
        *arg.created_task = task;

    return task;
}

// NON_MATCHING: only register allocation and instruction scheduling differ; the logic is identical.
bool TaskMgr::doRequestCreateTask_(const TaskBase::CreateArg& arg,
                                   DelegateEvent<TaskBase*>::Slot* create_callback)
{
    ScopedLock<CriticalSection> lock(&mCriticalSection);

    TaskCreateContextMgr* ctxMgr = mTaskCreateContextMgr;
    if (ctxMgr->size() >= ctxMgr->mCapacity)
        return false;

    TaskCreateContextMgr::Context* ctx = ctxMgr->alloc_();
    if (ctx == nullptr)
        return false;

    new (ctx) TaskCreateContextMgr::Context();
    ctxMgr->pushBack_(ctx);

    ctx->mCreateArg = arg;

    if (create_callback != nullptr)
        ctx->mCreateEvent.connect(*create_callback);

    if (arg.create_callback != nullptr)
        ctx->mCreateEvent.connect(*arg.create_callback);

    return true;
}

void TaskMgr::appendToList_(TaskBase::List& list, TaskBase* task)
{
    ScopedLock<CriticalSection> lock(&mCriticalSection);

    task->mTaskListNode.erase();

    for (auto it = list.begin(); it != list.end(); ++it)
    {
        TaskBase* other = *it;
        if (other->mTag < task->mTag)
        {
            other->mTaskListNode.mList->insertBefore(&other->mTaskListNode, &task->mTaskListNode);
            return;
        }
    }

    list.pushBack(&task->mTaskListNode);
}

bool TaskMgr::destroyable_(TaskBase* task)
{
    ScopedLock<CriticalSection> lock(&mCriticalSection);

    if ((~task->mInternalFlag & 6) != 0 || task->mState != TaskBase::cRunning)
        return false;

    while (task->child() != nullptr)
    {
        if (!destroyable_(task->child()->value()))
            return false;
    }

    return true;
}

// NON_MATCHING: only register allocation, instruction scheduling and loop strength reduction
// differ; the logic is identical.
void TaskMgr::calcCreation_()
{
    if (!mCriticalSection.tryLock())
        return;

    TaskCreateContextMgr* ctxMgr = mTaskCreateContextMgr;
    if (ctxMgr->size() > 0)
    {
        TaskCreateContextMgr::Context* ctx = ctxMgr->front_();
        if (ctx != nullptr)
        {
            TaskBase* task = ctx->mTask;

            if (task == nullptr)
            {
                HeapArray heap_array;
                createHeap_(&heap_array, ctx->mCreateArg);
                task = doCreateTask_(ctx->mCreateArg, &heap_array);

                for (s32 i = 0; i < HeapMgr::getRootHeapNum(); i++)
                {
                    if (heap_array.mHeaps[i] != nullptr)
                        heap_array.mHeaps[i]->setName(task->getName());
                }

                if (ctx->mCreateArg.instance_cb != nullptr)
                    ctx->mCreateArg.instance_cb(task);

                ctx->mTask = task;

                mCriticalSection.lock();
                if (task->mState == TaskBase::cCreated)
                {
                    task->mState = TaskBase::cPrepare;
                    appendToList_(mPrepareList, task);

                    if (mPrepareThread != nullptr)
                        mPrepareThread->sendMessage(1, MessageQueue::BlockType::NonBlocking);
                }
                mCriticalSection.unlock();
            }
            else if (task->mState == TaskBase::cPrepareDone)
            {
                mCriticalSection.lock();
                if (task->mState != TaskBase::cRunning)
                {
                    task->mState = TaskBase::cRunning;
                    task->mTaskListNode.erase();
                    appendToList_(mActiveList, task);
                    task->enterCommon();
                }
                mCriticalSection.unlock();

                if (ctx->mCreateArg.created_task != nullptr)
                    *ctx->mCreateArg.created_task = task;

                ctx->mCreateEvent.emit(task);

                ctxMgr->erase_(ctx);
                ctx->~Context();
                ctxMgr->free_(ctx);
            }
        }
    }

    mCriticalSection.unlock();
}

void TaskMgr::calcDestruction_()
{
    mCalcDestructionTreeNode.call();

    if (!mCriticalSection.tryLock())
        return;

    for (auto it = mActiveList.begin(); it != mActiveList.end();)
    {
        TaskBase* task = *it;
        ++it;

        if (task->mInternalFlag.isOn(2) && destroyable_(task))
        {
            mCriticalSection.lock();
            if (task->mState == TaskBase::cRunning)
            {
                task->mState = TaskBase::cDestroyable;
                task->detachCalcImpl();
                task->detachDrawImpl();
                appendToList_(mDestroyableList, task);
            }
            mCriticalSection.unlock();
        }
    }

    while (mDestroyableList.begin() != mDestroyableList.end())
    {
        TaskBase* task = *mDestroyableList.begin();
        task->detachCalcImpl();
        task->detachDrawImpl();
        task->detachAll();
        doDestroyTask_(task);
    }

    mCriticalSection.unlock();
}

bool TaskMgr::changeTaskState_(TaskBase* task, TaskBase::State state)
{
    sead::ScopedLock<CriticalSection> lock{&mCriticalSection};

    if (task->mState == state)
        return false;

    switch (state)
    {
    case TaskBase::cPrepare:
        if (task->mState != TaskBase::cCreated)
            return false;

        task->mState = TaskBase::cPrepare;
        appendToList_(mPrepareList, task);

        if (mPrepareThread == nullptr ||
            mPrepareThread->sendMessage(1, MessageQueue::BlockType::NonBlocking))
        {
            return true;
        }

        return false;

    case TaskBase::cPrepareDone:
        task->mState = TaskBase::cPrepareDone;
        task->mTaskListNode.erase();

        return true;

    case TaskBase::cRunning:
        task->mState = TaskBase::cRunning;
        task->mTaskListNode.erase();
        appendToList_(mActiveList, task);

        task->enterCommon();

        return true;

    case TaskBase::cDying:
        task->mState = TaskBase::cDying;

        return true;

    case TaskBase::cDestroyable:
        if (task->mState != TaskBase::cRunning)
            return false;

        task->mState = TaskBase::cDestroyable;
        task->detachCalcImpl();
        task->detachDrawImpl();
        appendToList_(mDestroyableList, task);

        return true;

    case TaskBase::cDead:
        task->exit();
        task->mState = TaskBase::cDead;
        task->mTaskListNode.erase();

        return true;

    default:
        return false;
    }
}

void TaskMgr::destroyTaskSync(TaskBase* task)
{
    if (mParentFramework->mMethodTreeMgr->mCS.tryLock())
    {
        doDestroyTask_(task);
        mParentFramework->mMethodTreeMgr->mCS.unlock();
    }
}

void TaskMgr::doDestroyTask_(TaskBase* task)
{
    sead::ScopedLock<CriticalSection> lock{&mCriticalSection};

    TreeNode* node = task->child();
    while (node != nullptr)
    {
        doDestroyTask_(static_cast<TTreeNode<TaskBase*>*>(node)->value());
        node = task->child();
    }

    if (changeTaskState_(task, TaskBase::cDead))
    {
        task->detachAll();

        HeapArray heapArray(task->mHeapArray);
        s32 rootHeapNum = HeapMgr::getRootHeapNum();
        for (s32 i = 0; i < rootHeapNum; i++)
        {
            Heap* heap = heapArray.mHeaps[i];
            if (heap != nullptr)
                heap->destroy();
        }
    }
}

void TaskMgr::destroyAllAndCreateRoot()
{
    ScopedLock<CriticalSection> lock(&mCriticalSection);

    TaskBase* rootTask = mRootTask;
    if (rootTask != nullptr)
    {
        if (mParentFramework->mMethodTreeMgr->mCS.tryLock())
        {
            doDestroyTask_(rootTask);
            mParentFramework->mMethodTreeMgr->mCS.unlock();
        }
    }

    // Unlink every task node from the lists. The next node is read before the current one is
    // erased, because erasing clears the links of the current node.
    for (TaskBase::ListNode* node = mPrepareList.robustBegin().operator->();
         node != mPrepareList.robustEnd().operator->();)
    {
        TaskBase::ListNode* next = static_cast<TaskBase::ListNode*>(node->next());
        mPrepareList.erase(node);
        node = next;
    }
    for (TaskBase::ListNode* node = mActiveList.robustBegin().operator->();
         node != mActiveList.robustEnd().operator->();)
    {
        TaskBase::ListNode* next = static_cast<TaskBase::ListNode*>(node->next());
        mActiveList.erase(node);
        node = next;
    }
    for (TaskBase::ListNode* node = mDyingList.robustBegin().operator->();
         node != mDyingList.robustEnd().operator->();)
    {
        TaskBase::ListNode* next = static_cast<TaskBase::ListNode*>(node->next());
        mDyingList.erase(node);
        node = next;
    }
    for (TaskBase::ListNode* node = mDestroyableList.robustBegin().operator->();
         node != mDestroyableList.robustEnd().operator->();)
    {
        TaskBase::ListNode* next = static_cast<TaskBase::ListNode*>(node->next());
        mDestroyableList.erase(node);
        node = next;
    }

    for (s32 i = 0; i < HeapMgr::getRootHeapNum(); i++)
    {
        Heap* heap = mHeapArray.mHeaps[i];
        if (heap != nullptr)
            heap->freeAll();
    }

    doInit_();

    mRootTask = nullptr;
    mRootTaskCreateArg.tag = TaskBase::cApp;
    mRootTaskCreateArg.created_task = &mRootTask;
    mRootTaskCreateArg.fader = nullptr;

    ScopedLock<CriticalSection> lock2(&mCriticalSection);
    if (mRootTaskCreateArg.fader != nullptr)
        mRootTaskCreateArg.fader->startAsCreate_(mRootTaskCreateArg);
    else
        doRequestCreateTask_(mRootTaskCreateArg, nullptr);
}

void TaskMgr::beforeCalc()
{
    calcCreation_();
}

void TaskMgr::afterCalc()
{
    calcDestruction_();
}

void TaskMgr::finalize()
{
    if (mPrepareThread != nullptr)
    {
        mPrepareThread->quitAndDestroySingleThread(false);
        delete mPrepareThread;
        mPrepareThread = nullptr;
    }

    if (mRootTask != nullptr)
    {
        destroyTaskSync(mRootTask);
        mRootTask = nullptr;
    }

    s32 rootHeapNum = HeapMgr::getRootHeapNum();
    for (s32 i = 0; i < rootHeapNum; i++)
    {
        Heap* heap = mHeapArray.mHeaps[i];
        if (heap)
        {
            heap->destroy();
            mHeapArray.mHeaps[i] = nullptr;
        }
    }
}

}  // namespace sead
