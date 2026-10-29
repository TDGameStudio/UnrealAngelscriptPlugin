#pragma once

#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"

class asCScriptEngine;
class asITypeInfo;
class FReferenceCollector;
class UScriptStruct;
struct FAngelscriptTypeDatabase;

/** Game-thread prepared property layouts, read without ambient engine state by GC workers. */
class FAngelscriptGlobalReferences
{
public:
    bool Prepare(asCScriptEngine& Engine, FString& OutDiagnostic);
    void Collect(asCScriptEngine& Engine, const FAngelscriptTypeDatabase& Database, FReferenceCollector& Collector) const;

private:
    TMap<const asITypeInfo*, TStrongObjectPtr<UScriptStruct>> PropertyLayouts;
};
