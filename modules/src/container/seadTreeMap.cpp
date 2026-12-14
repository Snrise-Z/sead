#include "container/seadTreeMap.h"
#include "prim/seadSafeString.h"

namespace sead
{
// The destructor of the string-keyed node is only referenced from derived node types, whose
// destructors are never instantiated (nodes are recycled through the free list instead). Emit the
// base object destructor explicitly.
template class TreeMapNode<SafeString>;

// The string-keyed specialization of the tree operations is large enough that the game does not
// inline it.
template TreeMapNode<SafeString>* TreeMapImpl<SafeString>::insert(TreeMapNode<SafeString>* root,
                                                                  TreeMapNode<SafeString>* node);
template TreeMapNode<SafeString>* TreeMapImpl<SafeString>::erase(TreeMapNode<SafeString>* root,
                                                                 const SafeString& key);
template TreeMapNode<SafeString>* TreeMapImpl<SafeString>::eraseMin(TreeMapNode<SafeString>* node);
}  // namespace sead
