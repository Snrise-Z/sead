#include "container/seadTreeMap.h"
#include "prim/seadSafeString.h"

namespace sead
{
// The string-keyed specialization is large enough that the game does not inline it.
template TreeMapNode<SafeString>* TreeMapImpl<SafeString>::insert(TreeMapNode<SafeString>* root,
                                                                  TreeMapNode<SafeString>* node);
template TreeMapNode<SafeString>* TreeMapImpl<SafeString>::erase(TreeMapNode<SafeString>* root,
                                                                 const SafeString& key);
template TreeMapNode<SafeString>* TreeMapImpl<SafeString>::eraseMin(TreeMapNode<SafeString>* node);
}  // namespace sead
