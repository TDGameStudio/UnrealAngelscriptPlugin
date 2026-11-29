#include "angelscript.h"
#include "as_vm_object.h"
#include "as_objecttype.h"
#include "as_unreal_runtime_hooks.h"

asITypeInfo* asIScriptObject::GetObjectType() const
{
	if (asCObjectType* VmType = asVmTypeFromPayload(const_cast<asIScriptObject*>(this)))
		return VmType;

	if (const auto ResolveFn = AS_NAMESPACE_QUALIFIER asGetUnrealRuntimeHooks().GetUnrealScriptObjectType)
		return ResolveFn(this);

	return nullptr;
}
