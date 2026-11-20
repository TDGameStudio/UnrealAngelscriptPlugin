#pragma once
#include "Binds/Bind_NativeContainerFunctions.h"

namespace UE::Angelscript::Private
{
    bool BindNativeObjectPointerInstance(asCDefinitions& Definitions, asCObjectType& Instance);
    bool DescribeNativeObjectPointerInstance(asCASTContext& Context, const asCDefinitions&, const asCGenericType& Generic, TArray<asSExternalCallable>& Out);
}
