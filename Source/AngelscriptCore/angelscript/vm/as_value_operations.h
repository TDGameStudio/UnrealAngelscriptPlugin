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
ANGELSCRIPTCORE_API bool asInitializeValueTypeTag(void* Value,asCObjectType& Type);
ANGELSCRIPTCORE_API void asReleaseValueTypeTag(void* Value);
ANGELSCRIPTCORE_API asCObjectType* asValueTypeFromTag(const void* Value);
// Installs implicit operations only when the source did not author them.
asEDefinitionResult asInstallImplicitValueOperations(asCDefinitions& Definitions,asCObjectType& Type);
asEDefinitionResult asBindImplicitValueOperationForCodec(asCDefinitions& Definitions,asCObjectType& Type,asCScriptFunction& Function);
ANGELSCRIPTCORE_API bool asCopyConstructValue(asCScriptEngine& Engine,void* Destination,const void* Source,asCObjectType& Type);
ANGELSCRIPTCORE_API bool asAssignValue(asCScriptEngine& Engine,void* Destination,const void* Source,asCObjectType& Type);
END_AS_NAMESPACE
