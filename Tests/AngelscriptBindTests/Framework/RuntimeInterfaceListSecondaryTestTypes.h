#pragma once
#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "RuntimeInterfaceListSecondaryTestTypes.generated.h"

UINTERFACE(BlueprintType)
class UAngelscriptNativeSecondaryInterface : public UInterface
{
	GENERATED_BODY()
};

class IAngelscriptNativeSecondaryInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	int32 GetSecondaryValue() const;

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void SetSecondaryLabel(const FString& NewLabel);
};
