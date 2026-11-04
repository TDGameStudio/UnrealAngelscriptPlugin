#pragma once

#include "CoreMinimal.h"
#include "UObject/GCObject.h"

class asIScriptEngine;

// Retains managed property values while a candidate executes. The owner must
// release this state before committing/retiring the previous SDK definitions.
class FAngelscriptReloadObjectState final : public FGCObject
{
public:
    static TUniquePtr<FAngelscriptReloadObjectState> Capture(asIScriptEngine* Engine, FString& OutDiagnostic);
    ~FAngelscriptReloadObjectState();
    bool RestoreUnreconstructedObjects(FString& OutDiagnostic);
    bool RestoreReflectionState(FString& OutDiagnostic);
    /** Retire rejected materializations and restore original package identities. */
    bool RestorePublicationState(FString& OutDiagnostic);
    void AddReferencedObjects(FReferenceCollector& Collector) override;
    FString GetReferencerName() const override;

private:
    FAngelscriptReloadObjectState();
    struct FImpl;
    TUniquePtr<FImpl> Impl;
};
