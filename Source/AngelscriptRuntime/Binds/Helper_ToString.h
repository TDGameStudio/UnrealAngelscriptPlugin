#pragma once
#include "CoreMinimal.h"
#include <type_traits>

class asITypeInfo;
struct FAngelscriptBinds;

struct FToStringHelper
{
	typedef void(*FToStringFunction)(void*, FString&);

	template<typename T>
	static void AppendPrimitive(const T& Value, FString& String)
	{
		static_assert(std::is_arithmetic_v<T>);
		if constexpr (std::is_same_v<T, bool>) String += Value ? TEXT("true") : TEXT("false");
		else if constexpr (std::is_floating_point_v<T>) String += FString::SanitizeFloat(Value);
		else if constexpr (std::is_signed_v<T>) String += FString::Printf(TEXT("%lld"), static_cast<int64>(Value));
		else String += FString::Printf(TEXT("%llu"), static_cast<uint64>(Value));
	}

	template<typename T>
	static void Register(
		FAngelscriptBinds& Binds,
		const FString& TypeName,
		T ToString,
		bool bImplicitConversion = false,
		bool bIsHandleType = false)
	{
		Register(Binds, TypeName, (FToStringFunction)ToString, bImplicitConversion, bIsHandleType);
	}

	static void ANGELSCRIPTRUNTIME_API Register(
		FAngelscriptBinds& Binds,
		const FString& TypeName,
		FToStringFunction ToString,
		bool bImplicitConversion = false,
		bool bIsHandleType = false);
	static void ANGELSCRIPTRUNTIME_API Generic_AppendToString(FString& AppendTo, void* ValuePtr, int TypeId);
};

struct FToStringType
{
	FString TypeName;
	asITypeInfo* TypeInfo = nullptr;
	FToStringHelper::FToStringFunction ToString;
	bool bImplicitConversion;
	bool bIsHandleType;
};
