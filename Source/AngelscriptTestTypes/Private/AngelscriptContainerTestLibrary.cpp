#include "AngelscriptContainerTestLibrary.h"

TArray<int32> UAngelscriptContainerTestLibrary::EchoIntArray(const TArray<int32>& Values)
{
	return Values;
}

void UAngelscriptContainerTestLibrary::FillIntArray(TArray<int32>& OutValues, int32 Count)
{
	OutValues.Reset();
	if (Count <= 0)
	{
		return;
	}

	OutValues.Reserve(Count);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		OutValues.Add(Index);
	}
}

void UAngelscriptContainerTestLibrary::AppendIntArray(TArray<int32>& InOutValues, int32 Value)
{
	InOutValues.Add(Value);
}

int32 UAngelscriptContainerTestLibrary::SumIntArray(const TArray<int32>& Values)
{
	int32 Total = 0;
	for (int32 Value : Values)
	{
		Total += Value;
	}

	return Total;
}

TArray<FString> UAngelscriptContainerTestLibrary::EchoStringArray(const TArray<FString>& Values)
{
	return Values;
}

void UAngelscriptContainerTestLibrary::AppendStringArray(TArray<FString>& InOutValues, const FString& Value)
{
	InOutValues.Add(Value);
}

TArray<FLinearColor> UAngelscriptContainerTestLibrary::EchoColorArray(const TArray<FLinearColor>& Values)
{
	return Values;
}

void UAngelscriptContainerTestLibrary::FillColorArray(TArray<FLinearColor>& OutValues, int32 Count)
{
	OutValues.Reset();
	if (Count <= 0)
	{
		return;
	}

	OutValues.Reserve(Count);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		OutValues.Emplace(static_cast<float>(Index + 1), static_cast<float>(Index + 2), static_cast<float>(Index + 3), 1.0f);
	}
}

FLinearColor UAngelscriptContainerTestLibrary::SumColorArray(const TArray<FLinearColor>& Values)
{
	FLinearColor Total(0.0f, 0.0f, 0.0f, 0.0f);
	for (const FLinearColor& Value : Values)
	{
		Total += Value;
	}

	return Total;
}

TArray<FRotator> UAngelscriptContainerTestLibrary::EchoRotatorArray(const TArray<FRotator>& Values)
{
	return Values;
}

void UAngelscriptContainerTestLibrary::FillRotatorArray(TArray<FRotator>& OutValues, int32 Count)
{
	OutValues.Reset();
	if (Count <= 0)
	{
		return;
	}

	OutValues.Reserve(Count);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		OutValues.Emplace(static_cast<double>(Index * 10), static_cast<double>(Index * 20), static_cast<double>(Index * 30));
	}
}

TArray<FTransform> UAngelscriptContainerTestLibrary::EchoTransformArray(const TArray<FTransform>& Values)
{
	return Values;
}

void UAngelscriptContainerTestLibrary::FillTransformArray(TArray<FTransform>& OutValues, int32 Count)
{
	OutValues.Reset();
	if (Count <= 0)
	{
		return;
	}

	OutValues.Reserve(Count);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		OutValues.Emplace(FQuat::Identity, FVector(static_cast<double>(Index * 10), static_cast<double>(Index * 20), static_cast<double>(Index * 30)), FVector::OneVector);
	}
}

TArray<UObject*> UAngelscriptContainerTestLibrary::EchoObjectArray(const TArray<UObject*>& Values)
{
	return Values;
}

void UAngelscriptContainerTestLibrary::AppendObjectArray(TArray<UObject*>& InOutValues, UObject* Value)
{
	InOutValues.Add(Value);
}

TMap<int32, FString> UAngelscriptContainerTestLibrary::EchoIntStringMap(const TMap<int32, FString>& Values)
{
	return Values;
}

void UAngelscriptContainerTestLibrary::InsertIntStringMap(TMap<int32, FString>& InOutValues, int32 Key, const FString& Value)
{
	InOutValues.Add(Key, Value);
}

void UAngelscriptContainerTestLibrary::FillIntStringMap(TMap<int32, FString>& OutValues, int32 Count)
{
	OutValues.Reset();
	if (Count <= 0)
	{
		return;
	}

	OutValues.Reserve(Count);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		OutValues.Add(Index, FString::Printf(TEXT("Value_%d"), Index));
	}
}

TMap<FName, int32> UAngelscriptContainerTestLibrary::EchoNameIntMap(const TMap<FName, int32>& Values)
{
	return Values;
}

int32 UAngelscriptContainerTestLibrary::SumNameIntMap(const TMap<FName, int32>& Values)
{
	int32 Total = 0;
	for (const TPair<FName, int32>& Pair : Values)
	{
		Total += Pair.Value;
	}

	return Total;
}

TSet<int32> UAngelscriptContainerTestLibrary::EchoIntSet(const TSet<int32>& Values)
{
	return Values;
}

void UAngelscriptContainerTestLibrary::InsertIntSet(TSet<int32>& InOutValues, int32 Value)
{
	InOutValues.Add(Value);
}

void UAngelscriptContainerTestLibrary::FillIntSet(TSet<int32>& OutValues, int32 Count)
{
	OutValues.Reset();
	if (Count <= 0)
	{
		return;
	}

	OutValues.Reserve(Count);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		OutValues.Add(Index);
	}
}

TSet<FString> UAngelscriptContainerTestLibrary::EchoStringSet(const TSet<FString>& Values)
{
	return Values;
}

void UAngelscriptContainerTestLibrary::InsertStringSet(TSet<FString>& InOutValues, const FString& Value)
{
	InOutValues.Add(Value);
}

UObject* UAngelscriptContainerTestLibrary::EchoObjectPtr(UObject* Value)
{
	return Value;
}

TSoftObjectPtr<UObject> UAngelscriptContainerTestLibrary::EchoSoftObjectPtr(const TSoftObjectPtr<UObject>& Value)
{
	return Value;
}

TWeakObjectPtr<UObject> UAngelscriptContainerTestLibrary::EchoWeakObjectPtr(const TWeakObjectPtr<UObject>& Value)
{
	return Value;
}

TSubclassOf<UObject> UAngelscriptContainerTestLibrary::EchoSubclassOf(TSubclassOf<UObject> Value)
{
	return Value;
}

FSoftObjectPath UAngelscriptContainerTestLibrary::EchoSoftObjectPath(const FSoftObjectPath& Value)
{
	return Value;
}
