#include <hostio/seadHostIOMgr.h>

namespace sead
{
// HostIOMgr::Parameter has no out-of-line virtual member function, so its vtable (and the RTTI
// overrides it references) would only be emitted in translation units that instantiate the class.
// Instantiating one here guarantees that sead provides them.
HostIOMgr::Parameter sHostIOMgrParameter;
}  // namespace sead
