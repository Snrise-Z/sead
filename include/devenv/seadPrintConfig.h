#pragma once

#include <prim/seadDelegate.h>
#include <prim/seadDelegateEventSlot.h>

namespace sead
{
class PrintConfig
{
public:
    class PrintEventArg
    {
    public:
        PrintEventArg(const char* message, s32 length) : mMessage(message), mLength(length) {}

        const char* mMessage;  // 0x0
        s32 mLength;           // 0x8
    };

    using PrintEvent = DelegateEvent<const PrintEventArg&>;

    static void registerFinalCallback(IDelegate1<const PrintEventArg&>* cb);
    static void execCallbacks(const PrintEventArg& arg);

private:
    static bool sIsEnabled;
    static PrintEvent sPrintEvent;
    static IDelegate1<const PrintEventArg&>* sFinalCallback;
};
}  // namespace sead
