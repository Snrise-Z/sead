#pragma once

namespace sead
{
/// Handles unhandled CPU exceptions / crashes.
class ExceptionHandler
{
public:
    /// A snapshot of the CPU and exception state that was captured when the handler ran.
    /// Not fully modelled yet; callers only ever pass it around by reference.
    struct Information;

    static void initialize();
};
}  // namespace sead
