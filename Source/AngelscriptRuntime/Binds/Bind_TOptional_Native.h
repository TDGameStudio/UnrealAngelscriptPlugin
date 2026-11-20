#pragma once
#include "AngelscriptInclude.h"
class asCASTContext;
class asCGenericType;
struct asSExternalCallable;
class asCDefinitions;
class asCObjectType;
namespace UE::Angelscript::Private
{
    bool DescribeNativeOptionalInstance(asCASTContext& Context, const asCDefinitions&,const asCGenericType& Generic,TArray<asSExternalCallable>& Out);
    bool BindNativeOptionalInstance(asCDefinitions& Definitions,asCObjectType& Instance);
}
