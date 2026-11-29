#pragma once

#include "CoreMinimal.h"

#include "RuntimeUnversionedPropertySerializationTestTypes.generated.h"

USTRUCT()
struct FAngelscriptUnversionedPropertySerializationFixture
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Count = 0;

	UPROPERTY()
	bool bEnabled = false;

	UPROPERTY()
	FName Label = NAME_None;

	UPROPERTY()
	TArray<int32> Values;
};
