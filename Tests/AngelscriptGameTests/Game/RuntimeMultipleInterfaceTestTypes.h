#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "RuntimeMultipleInterfaceTestTypes.generated.h"

// Signatures preserved from Legacy/Shared/AngelscriptNativeInterfaceTestTypes.h.
UINTERFACE(BlueprintType)
class URuntimeMultiParentInterface : public UInterface
{
    GENERATED_BODY()
};

class IRuntimeMultiParentInterface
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
class URuntimeMultiSecondaryInterface : public UInterface
{
    GENERATED_BODY()
};

class IRuntimeMultiSecondaryInterface
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
    int32 GetSecondaryValue() const;
    UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
    void SetSecondaryLabel(const FString& NewLabel);
};

UINTERFACE(BlueprintType)
class URuntimeMultiChildInterface : public URuntimeMultiParentInterface
{
    GENERATED_BODY()
};

class IRuntimeMultiChildInterface : public IRuntimeMultiParentInterface
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
    int32 GetChildValue() const;
};
