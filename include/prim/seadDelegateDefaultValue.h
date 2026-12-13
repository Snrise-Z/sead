#pragma once

namespace sead
{
namespace detail
{
/// Returns a default value of type @a R for an unbound delegate.
/// References cannot be value-initialized, so a sentinel address is returned instead.
template <typename R>
struct DelegateDefaultValue
{
    static R get() { return {}; }
};

template <typename R>
struct DelegateDefaultValue<R&>
{
    static R& get() { return *reinterpret_cast<R*>(1); }
};
}  // namespace detail
}  // namespace sead
