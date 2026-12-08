#pragma once
#include "Binds/Bind_TArray_Native.h"
namespace UE::Angelscript::Private
{
    struct FNativeMapIteratorOwner;
    // The shared state survives a local map so stale iterators can fail safely.
    // It observes the map; it does not extend the map or its elements' lifetime.
    struct FNativeMapIterator
    {
        TSharedPtr<FNativeMapIteratorOwner,ESPMode::ThreadSafe> Owner;
        int32 Index=INDEX_NONE;
        int32 NextIndex=INDEX_NONE;
        bool bCanProceed=false;
        uint32 Revision=0;
    };
    struct FNativeSetIteratorOwner;
    struct FNativeSetIterator
    {
        TSharedPtr<FNativeSetIteratorOwner,ESPMode::ThreadSafe> Owner;
        int32 Index=INDEX_NONE;
        int32 NextIndex=INDEX_NONE;
        bool bCanProceed=false;
    };
    bool DescribeNativeSetIteratorInstance(asCASTContext&, const asCDefinitions&,const asCGenericType&,TArray<asSExternalCallable>&);
    bool BindNativeSetIteratorInstance(asCDefinitions&,asCObjectType&);
    bool DescribeNativePairInstance(asCASTContext&, const asCDefinitions&, const asCGenericType&, TArray<asSExternalCallable>&);
    bool BindNativePairInstance(asCDefinitions&, asCObjectType&);
    bool DescribeNativeMapIteratorInstance(asCASTContext&, const asCDefinitions&, const asCGenericType&, TArray<asSExternalCallable>&);
    bool BindNativeMapIteratorInstance(asCDefinitions&, asCObjectType&);
    bool DescribeNativeMapInstance(asCASTContext&, const asCDefinitions&, const asCGenericType&, TArray<asSExternalCallable>&);
    bool DescribeNativeSetInstance(asCASTContext&, const asCDefinitions&, const asCGenericType&, TArray<asSExternalCallable>&);
    bool BindNativeMapInstance(asCDefinitions&, asCObjectType&);
    bool BindNativeSetInstance(asCDefinitions&, asCObjectType&);
}
