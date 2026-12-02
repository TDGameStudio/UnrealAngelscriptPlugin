#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "RuntimeMultipleInterfaceTestTypes.generated.h"

// Signatures preserved from Legacy/Shared/AngelscriptNativeInterfaceTestTypes.h.
UINTERFACE(BlueprintType)
class ANGELSCRIPTTEST_API URuntimeMultiParentInterface : public UInterface
{
    GENERATED_BODY()
};

class ANGELSCRIPTTEST_API IRuntimeMultiParentInterface
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
    int32 GetNativeValue() const;
    UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
    void SetNativeMarker(FName Marker);
    UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
    void AdjustNativeValue(int32 Delta, UPARAM(ref) int32& Value);
};

UINTERFACE(BlueprintType)
class ANGELSCRIPTTEST_API URuntimeMultiSecondaryInterface : public UInterface
{
    GENERATED_BODY()
};

class ANGELSCRIPTTEST_API IRuntimeMultiSecondaryInterface
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
    int32 GetSecondaryValue() const;
    UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
    void SetSecondaryLabel(const FString& NewLabel);
};

UINTERFACE(BlueprintType)
class ANGELSCRIPTTEST_API URuntimeMultiChildInterface : public URuntimeMultiParentInterface
{
    GENERATED_BODY()
};

class ANGELSCRIPTTEST_API IRuntimeMultiChildInterface : public IRuntimeMultiParentInterface
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
    int32 GetChildValue() const;
};
