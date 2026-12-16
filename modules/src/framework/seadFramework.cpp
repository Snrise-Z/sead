#include <framework/seadFramework.h>
#include <framework/seadMethodTreeMgr.h>
#include <framework/seadTaskMgr.h>
#include <gfx/seadFrameBuffer.h>
#include <heap/seadExpHeap.h>
#include <heap/seadHeap.h>
#include <random/seadGlobalRandom.h>

namespace sead
{
Framework::CreateSystemTaskArg::CreateSystemTaskArg()
    : hostio_parameter(nullptr), heap(nullptr), infloop_detection_span(), infloop_unk(0x1000)
{
}

Framework::InitializeArg::InitializeArg() : heap_size(0x3000000), arena(nullptr) {}

Framework::RunArg::RunArg() : prepare_stack_size(0), prepare_priority(-1) {}

void Framework::initialize(const InitializeArg& arg)
{
    if (arg.arena)
        HeapMgr::initialize(arg.arena);
    else
        HeapMgr::initialize(arg.heap_size);

    Heap* heap = HeapMgr::instance()->getRootHeap(0);

    {
        Heap* threadHeap = ExpHeap::create(0, "sead::ThreadMgr", heap);

        ThreadMgr::createInstance(threadHeap);
        ThreadMgr::instance()->initialize(threadHeap);

        threadHeap->adjust();
    }

    GlobalRandom::createInstance(heap);
}

Framework::Framework()
    : mReserveReset(false), mResetParameter(nullptr), mTaskMgr(nullptr), mMethodTreeMgr(nullptr),
      mMethodTreeMgrHeap(nullptr)
{
}

bool Framework::setProcessPriority(ProcessPriority)
{
    return false;
}

void Framework::reserveReset(void* param)
{
    mReserveReset = true;
    mResetParameter = param;
}

void Framework::createSystemTasks(TaskBase*, const CreateSystemTaskArg&) {}

void Framework::initRun_(Heap*) {}

void Framework::quitRun_(Heap*) {}

void Framework::runImpl_() {}

void Framework::run(Heap* heap, const TaskBase::CreateArg& rootTaskArg, const RunArg& runArg)
{
    initRun_(heap);

    ExpHeap* methodTreeMgrHeap =
        ExpHeap::create(0, "sead::MethodTreeMgr", heap, 8, Heap::cHeapDirection_Forward, false);
    mMethodTreeMgr = createMethodTreeMgr_(methodTreeMgrHeap);
    methodTreeMgrHeap->adjust();
    mMethodTreeMgrHeap = methodTreeMgrHeap;

    TaskMgr::InitializeArg taskMgrArg(rootTaskArg);
    taskMgrArg.heap = heap;
    taskMgrArg.parent_framework = this;

    if (runArg.prepare_stack_size != 0)
        taskMgrArg.prepare_stack_size = runArg.prepare_stack_size;

    if (runArg.prepare_priority != -1)
        taskMgrArg.prepare_priority = runArg.prepare_priority;

    mTaskMgr = TaskMgr::initialize(taskMgrArg);

    runImpl_();
    quitRun_(heap);
}

void Framework::procReset_()
{
    if (!mReserveReset)
        return;

    mResetEvent.emit(mResetParameter);
    mTaskMgr->destroyAllAndCreateRoot();

    mReserveReset = false;
    mResetParameter = nullptr;
}

LogicalFrameBuffer* Framework::getMethodLogicalFrameBuffer(s32 screen) const
{
    return getMethodFrameBuffer(screen);
}

Framework::~Framework()
{
    if (mTaskMgr != NULL)
    {
        mTaskMgr->finalize();
        delete mTaskMgr;
        mTaskMgr = NULL;
    }

    if (mMethodTreeMgr != NULL)
    {
        delete mMethodTreeMgr;
        mMethodTreeMgr = NULL;
    }

    if (mMethodTreeMgrHeap != NULL)
        mMethodTreeMgrHeap->destroy();
}

}  // namespace sead
