#include <devenv/seadPrintConfig.h>

#include <basis/seadRawPrint.h>

namespace sead
{
bool PrintConfig::sIsEnabled = false;
PrintConfig::PrintEvent PrintConfig::sPrintEvent{};
IDelegate1<const PrintConfig::PrintEventArg&>* PrintConfig::sFinalCallback = nullptr;

void PrintConfig::registerFinalCallback(IDelegate1<const PrintEventArg&>* cb)
{
    sFinalCallback = cb;
}

void PrintConfig::execCallbacks(const PrintEventArg& arg)
{
    if (sIsEnabled)
        sPrintEvent.emit(arg);

    if (sFinalCallback)
        sFinalCallback->invoke(arg);
    else
        system::PrintStringImpl(arg.mMessage, arg.mLength);
}
}  // namespace sead
