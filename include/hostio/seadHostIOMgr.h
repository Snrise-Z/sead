#ifndef SEAD_HOST_IO_MGR_H_
#define SEAD_HOST_IO_MGR_H_

#include <basis/seadTypes.h>
#include <framework/seadTaskParameter.h>

namespace sead
{
class HostIOMgr
{
public:
    class Parameter : public TaskParameter
    {
        SEAD_RTTI_OVERRIDE(Parameter, TaskParameter)

    public:
        u32 heapSize;   // 0x08
        u32 heapSize2;  // 0x0c
        u32 heapSize3;  // 0x10
        u32 _14;        // 0x14
        u32 _18;        // 0x18
        u32 flags;      // 0x1c
        bool _20;       // 0x20
    };
};

}  // namespace sead

#endif  // SEAD_HOST_IO_MGR_H_
