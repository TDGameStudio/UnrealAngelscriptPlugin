#pragma once
#include "as_definitions.h"
BEGIN_AS_NAMESPACE
class asCScriptEngine;
class asCObjectType;
// Optional native-interop prefix. Pure SDK values do not carry this tag.
struct asSValueTypeTag
{
    static constexpr asPWORD MagicValue=asPWORD(0x4153565441473031ull);
    asPWORD Magic=0;
    asCObjectType* Type=nullptr;
    asCScriptEngine* Engine=nullptr;
};
ANGELSCRIPTRUNTIME_API bool asInitializeValueTypeTag(void* Value,asCObjectType& Type);
ANGELSCRIPTRUNTIME_API void asReleaseValueTypeTag(void* Value);
ANGELSCRIPTRUNTIME_API asCObjectType* asValueTypeFromTag(const void* Value);
// Installs implicit operations only when the source did not author them.
asEDefinitionResult asInstallImplicitValueOperations(asCDefinitions& Definitions,asCObjectType& Type);
ANGELSCRIPTRUNTIME_API bool asCopyConstructValue(asCScriptEngine& Engine,void* Destination,const void* Source,asCObjectType& Type);
ANGELSCRIPTRUNTIME_API bool asAssignValue(asCScriptEngine& Engine,void* Destination,const void* Source,asCObjectType& Type);
END_AS_NAMESPACE
