#pragma once
#include "Binds/Bind_NativeContainerFunctions.h"

namespace UE::Angelscript::Private
{
    bool IsUObjectReferenceType(const asCObjectType*);
    bool DescribeNativeSubclassInstance(asCASTContext&, const asCDefinitions&, const asCGenericType&, TArray<asSExternalCallable>&);
    bool DescribeNativeWeakReferenceInstance(asCASTContext&, const asCDefinitions&, const asCGenericType&, TArray<asSExternalCallable>&);
    bool DescribeNativeSoftReferenceInstance(asCASTContext&, const asCDefinitions&, const asCGenericType&, TArray<asSExternalCallable>&);
}
