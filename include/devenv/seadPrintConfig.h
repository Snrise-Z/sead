#pragma once

#include <prim/seadDelegate.h>
#include <prim/seadDelegateEventSlot.h>

namespace sead
{
class PrintConfig
{
public:
    class PrintEventArg;
    using PrintEvent = DelegateEvent<const PrintEventArg&>;

    static void registerFinalCallback(IDelegate1<const PrintEventArg&>* cb);
    static void execCallbacks(const PrintEventArg& arg);

private:
    static PrintEvent sPrintEvent;
    static IDelegate1<const PrintEventArg&>* sFinalCallback;
};
}  // namespace sead
