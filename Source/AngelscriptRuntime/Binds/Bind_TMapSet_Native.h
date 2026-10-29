#pragma once
#include "Binds/Bind_TArray_Native.h"
namespace UE::Angelscript::Private
{
    bool DescribeNativeMapInstance(asCASTContext&, const asCGenericType&, TArray<asSExternalCallable>&);
    bool DescribeNativeSetInstance(asCASTContext&, const asCGenericType&, TArray<asSExternalCallable>&);
    bool BindNativeMapInstance(asCDefinitions&, asCObjectType&);
    bool BindNativeSetInstance(asCDefinitions&, asCObjectType&);
}
