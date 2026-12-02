#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "UObject/ScriptInterface.h"
#include "RuntimeInterfaceTestTypes.generated.h"

UINTERFACE(BlueprintType)
class ANGELSCRIPTTEST_API URuntimeQueryInterface : public UInterface
{
    GENERATED_BODY()
};

class ANGELSCRIPTTEST_API IRuntimeQueryInterface
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
    int32 QueryValue(int32 Value) const;

    UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
    void AdjustValue(int32 Delta, UPARAM(ref) int32& Value);
};

UCLASS()
class ANGELSCRIPTTEST_API URuntimeNativeQueryObject : public UObject, public IRuntimeQueryInterface
{
    GENERATED_BODY()
public:
    virtual int32 QueryValue_Implementation(int32 Value) const override { return Value + 40; }
    virtual void AdjustValue_Implementation(int32 Delta, int32& Value) override { Value += Delta * 2; }
};

UINTERFACE(BlueprintType)
class ANGELSCRIPTTEST_API URuntimeValueInterface : public UInterface
{
    GENERATED_BODY()
};

class ANGELSCRIPTTEST_API IRuntimeValueInterface
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
    TScriptInterface<IRuntimeQueryInterface> EchoInterface(const TScriptInterface<IRuntimeQueryInterface>& Value);

    UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
    void ReplaceInterface(UPARAM(ref) TScriptInterface<IRuntimeQueryInterface>& Value, const TScriptInterface<IRuntimeQueryInterface>& Replacement);
};

UCLASS()
class ANGELSCRIPTTEST_API URuntimeNativeValueObject : public UObject, public IRuntimeValueInterface
{
    GENERATED_BODY()
public:
    virtual TScriptInterface<IRuntimeQueryInterface> EchoInterface_Implementation(const TScriptInterface<IRuntimeQueryInterface>& Value) override { return Value; }
    virtual void ReplaceInterface_Implementation(TScriptInterface<IRuntimeQueryInterface>& Value, const TScriptInterface<IRuntimeQueryInterface>& Replacement) override { Value = Replacement; }
};
