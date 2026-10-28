#pragma once

#include "CoreMinimal.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
struct FAngelscriptEngine;

/** A test owns Runtime; the exposed compilation context borrows its SDK. */
class FAngelscriptRuntimeTestOwner
{
public:
    FAngelscriptRuntimeTestOwner();
    ~FAngelscriptRuntimeTestOwner();
    FAngelscriptRuntimeTestOwner(FAngelscriptRuntimeTestOwner&&) noexcept;
    FAngelscriptRuntimeTestOwner& operator=(FAngelscriptRuntimeTestOwner&&) noexcept;
    FAngelscriptRuntimeTestOwner(const FAngelscriptRuntimeTestOwner&) = delete;
    FAngelscriptRuntimeTestOwner& operator=(const FAngelscriptRuntimeTestOwner&) = delete;

    static FAngelscriptRuntimeTestOwner Create(FString& OutDiagnostic);
    FAngelscriptEngine* Get() const;
    FAngelscriptEngine* operator->() const { return Get(); }
    FAngelscriptEngine& operator*() const { check(Get()); return *Get(); }
    explicit operator bool() const { return Get() != nullptr; }
    void Reset();

private:
    struct FState;
    TUniquePtr<FState> State;
};
#endif
