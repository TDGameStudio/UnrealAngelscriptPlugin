#pragma once

#include "UObject/Class.h"
#include "UObject/ScriptInterface.h"

// Script handles carry a UObject pointer. Native interface storage also needs
// the adjusted C++ interface pointer; Blueprint-only implementations leave it null.
inline void SetAngelscriptInterfaceValue(FScriptInterface& Value, UObject* Object, UClass* InterfaceClass)
{
    Value.SetObject(Object);
    Value.SetInterface(Object ? Object->GetInterfaceAddress(InterfaceClass) : nullptr);
}
