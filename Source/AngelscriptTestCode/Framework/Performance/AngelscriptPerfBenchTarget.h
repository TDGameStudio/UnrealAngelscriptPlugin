#pragma once

#include "CoreMinimal.h"
#include "Core/AngelscriptBinds.h"
#include "UObject/Class.h"
#include "UObject/Object.h"
#include "Templates/SubclassOf.h"

namespace EPerfLegacyEnum
{
	enum Type : uint8
	{
		Zero = 0,
		One = 1,
		Two = 2,
		Three = 3,
	};
}

enum class EPerfEnumClass : int32
{
	Alpha = 0,
	Beta = 1,
	Gamma = 2,
	Delta = 3,
};

/**
 * Pure C++ benchmark target bound into AngelScript via FAngelscriptBinds for headless
 * Low-Level Test performance comparisons without UWorld or AActor spawn overhead
 */
struct FAngelscriptPerfTarget
{
	bool BoolValue = false;
	int8 Int8Value = 0;
	int16 Int16Value = 0;
	int32 Int32Value = 0;
	int64 Int64Value = 0;
	uint8 UInt8Value = 0;
	uint16 UInt16Value = 0;
	uint32 UInt32Value = 0;
	uint64 UInt64Value = 0;
	float FloatValue = 0.0f;
	double DoubleValue = 0.0;
	FName NameValue;
	FString StringValue;
	FText TextValue;
	TEnumAsByte<EPerfLegacyEnum::Type> LegacyEnumValue = EPerfLegacyEnum::Zero;
	EPerfEnumClass EnumClassValue = EPerfEnumClass::Alpha;
	UObject* ObjectValue = nullptr;
	UClass* ClassValue = nullptr;
	TSubclassOf<UObject> SubclassValue;
	FVector VectorValue = FVector::ZeroVector;
	TArray<int32> ArrayValue;
	TSet<int32> SetValue;
	TMap<int32, int32> MapValue;

	FORCENOINLINE static int32 StaticFunction(const int32 Seed)
	{
		return (Seed ^ 3) + 1;
	}

	FORCENOINLINE int32 MemberFunction(const int32 Seed) const
	{
		return ((Seed + Int32Value) & 15) + 1;
	}

	FORCENOINLINE void SetBoolValueFunction(const bool InValue) { BoolValue = InValue; }
	FORCENOINLINE bool GetBoolValueFunction() const { return BoolValue; }

	FORCENOINLINE void SetInt8ValueFunction(const int8 InValue) { Int8Value = InValue; }
	FORCENOINLINE int8 GetInt8ValueFunction() const { return Int8Value; }

	FORCENOINLINE void SetInt16ValueFunction(const int16 InValue) { Int16Value = InValue; }
	FORCENOINLINE int16 GetInt16ValueFunction() const { return Int16Value; }

	FORCENOINLINE void SetInt32ValueFunction(const int32 InValue) { Int32Value = InValue; }
	FORCENOINLINE int32 GetInt32ValueFunction() const { return Int32Value; }

	FORCENOINLINE void SetInt64ValueFunction(const int64 InValue) { Int64Value = InValue; }
	FORCENOINLINE int64 GetInt64ValueFunction() const { return Int64Value; }

	FORCENOINLINE void SetUInt8ValueFunction(const uint8 InValue) { UInt8Value = InValue; }
	FORCENOINLINE uint8 GetUInt8ValueFunction() const { return UInt8Value; }

	FORCENOINLINE void SetUInt16ValueFunction(const uint16 InValue) { UInt16Value = InValue; }
	FORCENOINLINE uint16 GetUInt16ValueFunction() const { return UInt16Value; }

	FORCENOINLINE void SetUInt32ValueFunction(const uint32 InValue) { UInt32Value = InValue; }
	FORCENOINLINE uint32 GetUInt32ValueFunction() const { return UInt32Value; }

	FORCENOINLINE void SetUInt64ValueFunction(const uint64 InValue) { UInt64Value = InValue; }
	FORCENOINLINE uint64 GetUInt64ValueFunction() const { return UInt64Value; }

	FORCENOINLINE void SetFloatValueFunction(const float InValue) { FloatValue = InValue; }
	FORCENOINLINE float GetFloatValueFunction() const { return FloatValue; }

	FORCENOINLINE void SetDoubleValueFunction(const double InValue) { DoubleValue = InValue; }
	FORCENOINLINE double GetDoubleValueFunction() const { return DoubleValue; }

	FORCENOINLINE void SetNameValueFunction(const FName& InValue) { NameValue = InValue; }
	FORCENOINLINE FName GetNameValueFunction() const { return NameValue; }

	FORCENOINLINE void SetStringValueFunction(const FString& InValue) { StringValue = InValue; }
	FORCENOINLINE FString GetStringValueFunction() const { return StringValue; }

	FORCENOINLINE void SetVectorValueFunction(const FVector& InValue) { VectorValue = InValue; }
	FORCENOINLINE FVector GetVectorValueFunction() const { return VectorValue; }

	FORCENOINLINE void SetArrayValueFunction(const TArray<int32>& InValue) { ArrayValue = InValue; }
	FORCENOINLINE TArray<int32> GetArrayValueFunction() const { return ArrayValue; }

	FORCENOINLINE void SetSetValueFunction(const TSet<int32>& InValue) { SetValue = InValue; }
	FORCENOINLINE TSet<int32> GetSetValueFunction() const { return SetValue; }

	FORCENOINLINE void SetMapValueFunction(const TMap<int32, int32>& InValue) { MapValue = InValue; }
	FORCENOINLINE TMap<int32, int32> GetMapValueFunction() const { return MapValue; }

	FORCENOINLINE void SetTextValueFunction(const FText& InValue) { TextValue = InValue; }
	FORCENOINLINE FText GetTextValueFunction() const { return TextValue; }

	FORCENOINLINE void SetEnumClassValueFunction(const EPerfEnumClass InValue) { EnumClassValue = InValue; }
	FORCENOINLINE EPerfEnumClass GetEnumClassValueFunction() const { return EnumClassValue; }

	FORCENOINLINE void SetObjectValueFunction(UObject* InValue) { ObjectValue = InValue; }
	FORCENOINLINE UObject* GetObjectValueFunction() const { return ObjectValue; }

	FORCENOINLINE void SetClassValueFunction(UClass* InValue) { ClassValue = InValue; }
	FORCENOINLINE UClass* GetClassValueFunction() const { return ClassValue; }
};

namespace AngelscriptPerfBench_Private
{
	struct FAngelscriptPerfTargetLifecycleBinds
	{
		static void ConstructDefault(FAngelscriptPerfTarget* Address)
		{
			new (Address) FAngelscriptPerfTarget();
		}

		static void ConstructCopy(FAngelscriptPerfTarget* Address, const FAngelscriptPerfTarget& Other)
		{
			new (Address) FAngelscriptPerfTarget(Other);
		}

		static void Destruct(FAngelscriptPerfTarget* Address)
		{
			Address->~FAngelscriptPerfTarget();
		}
	};

	template<typename T>
	FORCEINLINE void VolatileStoreScalar(T& Dest, const T Value)
	{
		*static_cast<volatile T*>(&Dest) = Value;
	}

	template<typename T>
	FORCEINLINE T VolatileLoadScalar(const T& Source)
	{
		return *static_cast<const volatile T*>(&Source);
	}

	FORCEINLINE void VolatileStoreName(FName& Dest, const FName& Value)
	{
		static_assert(sizeof(FName) % sizeof(uint32) == 0, "FName size must be a multiple of 4 bytes");
		volatile uint32* DstWords = reinterpret_cast<volatile uint32*>(&Dest);
		const uint32* SrcWords = reinterpret_cast<const uint32*>(&Value);
		constexpr SIZE_T WordCount = sizeof(FName) / sizeof(uint32);
		for (SIZE_T WordIdx = 0; WordIdx < WordCount; ++WordIdx)
		{
			DstWords[WordIdx] = SrcWords[WordIdx];
		}
	}

	FORCEINLINE FName VolatileLoadName(const FName& Source)
	{
		static_assert(sizeof(FName) % sizeof(uint32) == 0, "FName size must be a multiple of 4 bytes");
		FName Result;
		uint32* DstWords = reinterpret_cast<uint32*>(&Result);
		const volatile uint32* SrcWords = reinterpret_cast<const volatile uint32*>(&Source);
		constexpr SIZE_T WordCount = sizeof(FName) / sizeof(uint32);
		for (SIZE_T WordIdx = 0; WordIdx < WordCount; ++WordIdx)
		{
			DstWords[WordIdx] = SrcWords[WordIdx];
		}
		return Result;
	}

	FORCEINLINE void VolatileStoreVector(FVector& Dest, const FVector& Value)
	{
		*static_cast<volatile double*>(&Dest.X) = Value.X;
		*static_cast<volatile double*>(&Dest.Y) = Value.Y;
		*static_cast<volatile double*>(&Dest.Z) = Value.Z;
	}

	FORCEINLINE FVector VolatileLoadVector(const FVector& Source)
	{
		return FVector(
			*static_cast<const volatile double*>(&Source.X),
			*static_cast<const volatile double*>(&Source.Y),
			*static_cast<const volatile double*>(&Source.Z));
	}

	FORCENOINLINE inline int32 CppHelperEmpty()
	{
		return 1;
	}

	FORCENOINLINE inline int32 CppHelperAdd(const int32 A, const int32 B)
	{
		return A + B;
	}

	FORCENOINLINE inline int32 CppHelperSub(const int32 A, const int32 B)
	{
		return A - B;
	}

	FORCENOINLINE inline int32 CppHelperMul(const int32 A, const int32 B)
	{
		return A * B;
	}

	FORCENOINLINE inline int32 CppHelperDiv(const int32 A, const int32 B)
	{
		return A / B;
	}
}

namespace AngelscriptPerfBench
{
	/**
	 * Registers FAngelscriptPerfTarget into FAngelscriptBind before the first engine starts
	 * Idempotent; must be called before FAngelscriptEngine::Start seals the host bind collection
	 */
	inline void RegisterAngelscriptPerfTargetBinds()
	{
		static const FAngelscriptBind BindType(
			TEXT("FAngelscriptPerfTarget.Type"),
			EAngelscriptBindPhase::TypeDeclarations,
			[](FAngelscriptBinds& Binds)
			{
				auto LegacyEnum = Binds.EnumForTarget("EPerfLegacyEnum");
				LegacyEnum["Zero"] = static_cast<int32>(EPerfLegacyEnum::Zero);
				LegacyEnum["One"] = static_cast<int32>(EPerfLegacyEnum::One);
				LegacyEnum["Two"] = static_cast<int32>(EPerfLegacyEnum::Two);
				LegacyEnum["Three"] = static_cast<int32>(EPerfLegacyEnum::Three);

				auto EnumClass = Binds.EnumForTarget("EPerfEnumClass");
				EnumClass["Alpha"] = static_cast<int32>(EPerfEnumClass::Alpha);
				EnumClass["Beta"] = static_cast<int32>(EPerfEnumClass::Beta);
				EnumClass["Gamma"] = static_cast<int32>(EPerfEnumClass::Gamma);
				EnumClass["Delta"] = static_cast<int32>(EPerfEnumClass::Delta);

				FBindFlags Flags;
				Binds.ValueClassForTarget<FAngelscriptPerfTarget>("FAngelscriptPerfTarget", Flags);
			});

		static const FAngelscriptBind BindMembers(
			TEXT("FAngelscriptPerfTarget.Members"),
			EAngelscriptBindPhase::PostReflectionBindings,
			[](FAngelscriptBinds& Binds)
			{
				auto TargetClass = Binds.ExistingClassForTarget("FAngelscriptPerfTarget");

				TargetClass.Constructor(
					"void f()",
					&AngelscriptPerfBench_Private::FAngelscriptPerfTargetLifecycleBinds::ConstructDefault);
				TargetClass.Constructor(
					"void f(const FAngelscriptPerfTarget& Other)",
					&AngelscriptPerfBench_Private::FAngelscriptPerfTargetLifecycleBinds::ConstructCopy);
				TargetClass.Destructor(
					"void f()",
					&AngelscriptPerfBench_Private::FAngelscriptPerfTargetLifecycleBinds::Destruct);
				TargetClass.Method(
					"FAngelscriptPerfTarget& opAssign(const FAngelscriptPerfTarget& Other)",
					METHODPR(FAngelscriptPerfTarget&, FAngelscriptPerfTarget, operator=, (const FAngelscriptPerfTarget&)));

				// Properties covering all key types from UnrealEngine-Angelscript-Performance TestActor
				TargetClass.Property("bool BoolValue", &FAngelscriptPerfTarget::BoolValue);
				TargetClass.Property("int8 Int8Value", &FAngelscriptPerfTarget::Int8Value);
				TargetClass.Property("int16 Int16Value", &FAngelscriptPerfTarget::Int16Value);
				TargetClass.Property("int32 Int32Value", &FAngelscriptPerfTarget::Int32Value);
				TargetClass.Property("int64 Int64Value", &FAngelscriptPerfTarget::Int64Value);
				TargetClass.Property("uint8 UInt8Value", &FAngelscriptPerfTarget::UInt8Value);
				TargetClass.Property("uint16 UInt16Value", &FAngelscriptPerfTarget::UInt16Value);
				TargetClass.Property("uint32 UInt32Value", &FAngelscriptPerfTarget::UInt32Value);
				TargetClass.Property("uint64 UInt64Value", &FAngelscriptPerfTarget::UInt64Value);
				TargetClass.Property("float32 FloatValue", &FAngelscriptPerfTarget::FloatValue);
				TargetClass.Property("float64 DoubleValue", &FAngelscriptPerfTarget::DoubleValue);
				TargetClass.Property("FName NameValue", &FAngelscriptPerfTarget::NameValue);
				TargetClass.Property("FString StringValue", &FAngelscriptPerfTarget::StringValue);
				TargetClass.Property("FText TextValue", &FAngelscriptPerfTarget::TextValue);
				TargetClass.Property("EPerfLegacyEnum LegacyEnumValue", &FAngelscriptPerfTarget::LegacyEnumValue);
				TargetClass.Property("EPerfEnumClass EnumClassValue", &FAngelscriptPerfTarget::EnumClassValue);
				TargetClass.Property("UObject ObjectValue", &FAngelscriptPerfTarget::ObjectValue);
				TargetClass.Property("UClass ClassValue", &FAngelscriptPerfTarget::ClassValue);
				TargetClass.Property("TSubclassOf<UObject> SubclassValue", &FAngelscriptPerfTarget::SubclassValue);
				TargetClass.Property("FVector VectorValue", &FAngelscriptPerfTarget::VectorValue);
				TargetClass.Property("TArray<int32> ArrayValue", &FAngelscriptPerfTarget::ArrayValue);
				TargetClass.Property("TSet<int32> SetValue", &FAngelscriptPerfTarget::SetValue);
				TargetClass.Property("TMap<int32, int32> MapValue", &FAngelscriptPerfTarget::MapValue);

				// Member methods
				TargetClass.Method("int32 MemberFunction(int32 Seed) const", METHOD_TRIVIAL(FAngelscriptPerfTarget, MemberFunction));

				TargetClass.Method("void SetBoolValueFunction(bool InValue)", METHOD_TRIVIAL(FAngelscriptPerfTarget, SetBoolValueFunction));
				TargetClass.Method("bool GetBoolValueFunction() const", METHOD_TRIVIAL(FAngelscriptPerfTarget, GetBoolValueFunction));

				TargetClass.Method("void SetInt8ValueFunction(int8 InValue)", METHOD_TRIVIAL(FAngelscriptPerfTarget, SetInt8ValueFunction));
				TargetClass.Method("int8 GetInt8ValueFunction() const", METHOD_TRIVIAL(FAngelscriptPerfTarget, GetInt8ValueFunction));

				TargetClass.Method("void SetInt16ValueFunction(int16 InValue)", METHOD_TRIVIAL(FAngelscriptPerfTarget, SetInt16ValueFunction));
				TargetClass.Method("int16 GetInt16ValueFunction() const", METHOD_TRIVIAL(FAngelscriptPerfTarget, GetInt16ValueFunction));

				TargetClass.Method("void SetInt32ValueFunction(int32 InValue)", METHOD_TRIVIAL(FAngelscriptPerfTarget, SetInt32ValueFunction));
				TargetClass.Method("int32 GetInt32ValueFunction() const", METHOD_TRIVIAL(FAngelscriptPerfTarget, GetInt32ValueFunction));

				TargetClass.Method("void SetInt64ValueFunction(int64 InValue)", METHOD_TRIVIAL(FAngelscriptPerfTarget, SetInt64ValueFunction));
				TargetClass.Method("int64 GetInt64ValueFunction() const", METHOD_TRIVIAL(FAngelscriptPerfTarget, GetInt64ValueFunction));

				TargetClass.Method("void SetUInt8ValueFunction(uint8 InValue)", METHOD_TRIVIAL(FAngelscriptPerfTarget, SetUInt8ValueFunction));
				TargetClass.Method("uint8 GetUInt8ValueFunction() const", METHOD_TRIVIAL(FAngelscriptPerfTarget, GetUInt8ValueFunction));

				TargetClass.Method("void SetUInt16ValueFunction(uint16 InValue)", METHOD_TRIVIAL(FAngelscriptPerfTarget, SetUInt16ValueFunction));
				TargetClass.Method("uint16 GetUInt16ValueFunction() const", METHOD_TRIVIAL(FAngelscriptPerfTarget, GetUInt16ValueFunction));

				TargetClass.Method("void SetUInt32ValueFunction(uint32 InValue)", METHOD_TRIVIAL(FAngelscriptPerfTarget, SetUInt32ValueFunction));
				TargetClass.Method("uint32 GetUInt32ValueFunction() const", METHOD_TRIVIAL(FAngelscriptPerfTarget, GetUInt32ValueFunction));

				TargetClass.Method("void SetUInt64ValueFunction(uint64 InValue)", METHOD_TRIVIAL(FAngelscriptPerfTarget, SetUInt64ValueFunction));
				TargetClass.Method("uint64 GetUInt64ValueFunction() const", METHOD_TRIVIAL(FAngelscriptPerfTarget, GetUInt64ValueFunction));

				TargetClass.Method("void SetFloatValueFunction(float32 InValue)", METHOD_TRIVIAL(FAngelscriptPerfTarget, SetFloatValueFunction));
				TargetClass.Method("float32 GetFloatValueFunction() const", METHOD_TRIVIAL(FAngelscriptPerfTarget, GetFloatValueFunction));

				TargetClass.Method("void SetDoubleValueFunction(float64 InValue)", METHOD_TRIVIAL(FAngelscriptPerfTarget, SetDoubleValueFunction));
				TargetClass.Method("float64 GetDoubleValueFunction() const", METHOD_TRIVIAL(FAngelscriptPerfTarget, GetDoubleValueFunction));

				TargetClass.Method("void SetNameValueFunction(const FName& InValue)", METHOD(FAngelscriptPerfTarget, SetNameValueFunction));
				TargetClass.Method("FName GetNameValueFunction() const", METHOD(FAngelscriptPerfTarget, GetNameValueFunction));

				TargetClass.Method("void SetStringValueFunction(const FString& InValue)", METHOD(FAngelscriptPerfTarget, SetStringValueFunction));
				TargetClass.Method("FString GetStringValueFunction() const", METHOD(FAngelscriptPerfTarget, GetStringValueFunction));

				TargetClass.Method("void SetVectorValueFunction(const FVector& InValue)", METHOD(FAngelscriptPerfTarget, SetVectorValueFunction));
				TargetClass.Method("FVector GetVectorValueFunction() const", METHOD(FAngelscriptPerfTarget, GetVectorValueFunction));

				TargetClass.Method("void SetArrayValueFunction(const TArray<int32>& InValue)", METHOD(FAngelscriptPerfTarget, SetArrayValueFunction));
				TargetClass.Method("TArray<int32> GetArrayValueFunction() const", METHOD(FAngelscriptPerfTarget, GetArrayValueFunction));

				TargetClass.Method("void SetSetValueFunction(const TSet<int32>& InValue)", METHOD(FAngelscriptPerfTarget, SetSetValueFunction));
				TargetClass.Method("TSet<int32> GetSetValueFunction() const", METHOD(FAngelscriptPerfTarget, GetSetValueFunction));

				TargetClass.Method("void SetMapValueFunction(const TMap<int32, int32>& InValue)", METHOD(FAngelscriptPerfTarget, SetMapValueFunction));
				TargetClass.Method("TMap<int32, int32> GetMapValueFunction() const", METHOD(FAngelscriptPerfTarget, GetMapValueFunction));

				TargetClass.Method("void SetTextValueFunction(const FText& InValue)", METHOD(FAngelscriptPerfTarget, SetTextValueFunction));
				TargetClass.Method("FText GetTextValueFunction() const", METHOD(FAngelscriptPerfTarget, GetTextValueFunction));

				TargetClass.Method("void SetEnumClassValueFunction(EPerfEnumClass InValue)", METHOD_TRIVIAL(FAngelscriptPerfTarget, SetEnumClassValueFunction));
				TargetClass.Method("EPerfEnumClass GetEnumClassValueFunction() const", METHOD_TRIVIAL(FAngelscriptPerfTarget, GetEnumClassValueFunction));

				TargetClass.Method("void SetObjectValueFunction(UObject InValue)", METHOD_TRIVIAL(FAngelscriptPerfTarget, SetObjectValueFunction));
				TargetClass.Method("UObject GetObjectValueFunction() const", METHOD_TRIVIAL(FAngelscriptPerfTarget, GetObjectValueFunction));

				TargetClass.Method("void SetClassValueFunction(UClass InValue)", METHOD_TRIVIAL(FAngelscriptPerfTarget, SetClassValueFunction));
				TargetClass.Method("UClass GetClassValueFunction() const", METHOD_TRIVIAL(FAngelscriptPerfTarget, GetClassValueFunction));

				// Static namespace functions
				{
					FAngelscriptBinds::FNamespace TargetNamespace(Binds, "FAngelscriptPerfTarget");
					Binds.BindGlobalFunctionForTarget(
						"int32 StaticFunction(int32 Seed)",
						FUNC_TRIVIAL(FAngelscriptPerfTarget::StaticFunction));
				}
			});

		(void)BindType;
		(void)BindMembers;
	}

	// =========================================================================
	// Native C++ Reference Implementations: JITPerf (5 benchmarks)
	// =========================================================================

	FORCENOINLINE inline int32 Cpp_Perf_ScalarLoop(const int32 N)
	{
		uint32 Acc = 17u;
		double FAcc = 1.25;
		for (int32 i = 1; i <= N; ++i)
		{
			if ((i & 3) == 0)
			{
				// AngelScript's `>>` operator compiles to logical right shift (asBC_BSRL).
				const uint32 Shift = Acc >> 2;
				Acc = Acc + (static_cast<uint32>(i * 3) ^ Shift);
			}
			else
			{
				Acc = Acc - static_cast<uint32>(i + 7);
			}
			FAcc += static_cast<double>(i & 15) * 0.125;
		}
		return static_cast<int32>(Acc + static_cast<uint32>(static_cast<int32>(FAcc)));
	}

	FORCENOINLINE inline int32 Cpp_Perf_Fib(const int32 N)
	{
		if (N <= 1)
		{
			return N;
		}
		return Cpp_Perf_Fib(N - 1) + Cpp_Perf_Fib(N - 2);
	}

	FORCENOINLINE inline double Cpp_Perf_VectorMath(const int32 N)
	{
		FVector A(1.0, 2.0, 3.0);
		FVector B(0.5, -1.25, 2.5);
		double Total = 0.0;
		for (int32 i = 0; i < N; ++i)
		{
			const FVector Sum = A + B;
			const FVector Diff = A - B;
			const double Dot = FVector::DotProduct(Sum, Diff);
			const FVector Cross = FVector::CrossProduct(A, B);
			Total += Dot + Cross.SizeSquared();
			A.X = A.X + 0.001;
			B.Y = B.Y - 0.0005;
		}
		return Total;
	}

	FORCENOINLINE inline int32 Cpp_Perf_ArrayAndMap(const int32 N)
	{
		TArray<int32> Arr;
		Arr.Reserve(N);
		for (int32 i = 0; i < N; ++i)
		{
			Arr.Add((i * 7 + 3) & 1023);
		}
		int32 Sum = 0;
		for (int32 i = 0; i < Arr.Num(); ++i)
		{
			Sum += Arr[i];
		}
		TMap<int32, int32> Map;
		const int32 MapLimit = N / 4;
		for (int32 i = 0; i < MapLimit; ++i)
		{
			Map.Add(i, i * 3);
		}
		int32 Hits = 0;
		for (int32 i = 0; i < MapLimit; ++i)
		{
			if (Map.Contains(i))
			{
				++Hits;
			}
		}
		return Sum + Hits + Map.Num();
	}

	FORCENOINLINE inline int32 Cpp_Perf_StringOps(const int32 N)
	{
		const FString Base(TEXT("alpha"));
		const FString Suffix(TEXT("_beta"));
		const FString Expected(TEXT("alpha_beta"));
		int32 TotalLen = 0;
		for (int32 i = 0; i < N; ++i)
		{
			const FString Combined = Base + Suffix;
			const FString Upper = Combined.ToUpper();
			TotalLen += Upper.Len();
			if (Combined == Expected)
			{
				TotalLen += 1;
			}
		}
		return TotalLen;
	}

	// =========================================================================
	// Native C++ Reference Implementations: Performance/ScriptSelfCalls (5)
	// =========================================================================

	FORCENOINLINE inline int32 Cpp_Perf_EmptyCall(const int32 Loop)
	{
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc += AngelscriptPerfBench_Private::CppHelperEmpty();
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_AddCall(const int32 Loop)
	{
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc = AngelscriptPerfBench_Private::CppHelperAdd(Acc, (i & 7) + 1);
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SubCall(const int32 Loop)
	{
		int32 Acc = Loop * 4;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc = AngelscriptPerfBench_Private::CppHelperSub(Acc, (i & 7) + 1);
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_MulCall(const int32 Loop)
	{
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc += AngelscriptPerfBench_Private::CppHelperMul((i & 15) + 1, (i & 7) + 2);
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_DivCall(const int32 Loop)
	{
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc += AngelscriptPerfBench_Private::CppHelperDiv((i & 1023) + 17, (i & 7) + 2);
		}
		return Acc;
	}

	// =========================================================================
	// Native C++ Reference Implementations: Performance/CppPropertyAccess (38)
	// =========================================================================

	FORCENOINLINE inline int32 Cpp_Perf_SetCppBool(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		for (int32 i = 0; i < Loop; ++i)
		{
			AngelscriptPerfBench_Private::VolatileStoreScalar(Target.BoolValue, ((i & 1) == 0));
		}
		return (Target.BoolValue ? 1 : 0) + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppBool(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.BoolValue = true;
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			if (AngelscriptPerfBench_Private::VolatileLoadScalar(Target.BoolValue))
			{
				Acc += 1;
			}
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppInt8(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		for (int32 i = 0; i < Loop; ++i)
		{
			AngelscriptPerfBench_Private::VolatileStoreScalar(Target.Int8Value, static_cast<int8>(i & 63));
		}
		return static_cast<int32>(Target.Int8Value) + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppInt8(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.Int8Value = 7;
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc += static_cast<int32>(AngelscriptPerfBench_Private::VolatileLoadScalar(Target.Int8Value));
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppInt16(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		for (int32 i = 0; i < Loop; ++i)
		{
			AngelscriptPerfBench_Private::VolatileStoreScalar(Target.Int16Value, static_cast<int16>(i & 1023));
		}
		return static_cast<int32>(Target.Int16Value) + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppInt16(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.Int16Value = 13;
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc += static_cast<int32>(AngelscriptPerfBench_Private::VolatileLoadScalar(Target.Int16Value));
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppInt32(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		for (int32 i = 0; i < Loop; ++i)
		{
			AngelscriptPerfBench_Private::VolatileStoreScalar(Target.Int32Value, i);
		}
		return Target.Int32Value + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppInt32(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.Int32Value = 42;
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc += AngelscriptPerfBench_Private::VolatileLoadScalar(Target.Int32Value);
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppInt64(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		for (int32 i = 0; i < Loop; ++i)
		{
			AngelscriptPerfBench_Private::VolatileStoreScalar(Target.Int64Value, static_cast<int64>(i));
		}
		return static_cast<int32>(Target.Int64Value & 0x7FFFFFFF) + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppInt64(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.Int64Value = 19;
		int64 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc += AngelscriptPerfBench_Private::VolatileLoadScalar(Target.Int64Value);
		}
		return static_cast<int32>(Acc & 0x7FFFFFFF);
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppUInt8(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		for (int32 i = 0; i < Loop; ++i)
		{
			AngelscriptPerfBench_Private::VolatileStoreScalar(Target.UInt8Value, static_cast<uint8>(i & 127));
		}
		return static_cast<int32>(Target.UInt8Value) + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppUInt8(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.UInt8Value = 9;
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc += static_cast<int32>(AngelscriptPerfBench_Private::VolatileLoadScalar(Target.UInt8Value));
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppUInt16(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		for (int32 i = 0; i < Loop; ++i)
		{
			AngelscriptPerfBench_Private::VolatileStoreScalar(Target.UInt16Value, static_cast<uint16>(i & 1023));
		}
		return static_cast<int32>(Target.UInt16Value) + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppUInt16(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.UInt16Value = 17;
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc += static_cast<int32>(AngelscriptPerfBench_Private::VolatileLoadScalar(Target.UInt16Value));
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppUInt32(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		for (int32 i = 0; i < Loop; ++i)
		{
			AngelscriptPerfBench_Private::VolatileStoreScalar(Target.UInt32Value, static_cast<uint32>(i));
		}
		return static_cast<int32>(Target.UInt32Value & 0x7FFFFFFF) + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppUInt32(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.UInt32Value = 23;
		uint32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc += AngelscriptPerfBench_Private::VolatileLoadScalar(Target.UInt32Value);
		}
		return static_cast<int32>(Acc & 0x7FFFFFFF);
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppUInt64(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		for (int32 i = 0; i < Loop; ++i)
		{
			AngelscriptPerfBench_Private::VolatileStoreScalar(Target.UInt64Value, static_cast<uint64>(i));
		}
		return static_cast<int32>(Target.UInt64Value & 0x7FFFFFFF) + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppUInt64(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.UInt64Value = 29;
		uint64 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc += AngelscriptPerfBench_Private::VolatileLoadScalar(Target.UInt64Value);
		}
		return static_cast<int32>(Acc & 0x7FFFFFFF);
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppFloat32(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		for (int32 i = 0; i < Loop; ++i)
		{
			AngelscriptPerfBench_Private::VolatileStoreScalar(Target.FloatValue, static_cast<float>(i & 63) * 0.5f);
		}
		return static_cast<int32>(Target.FloatValue * 10.0f) + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppFloat32(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.FloatValue = 0.5f;
		float Acc = 0.0f;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc += AngelscriptPerfBench_Private::VolatileLoadScalar(Target.FloatValue);
		}
		return static_cast<int32>(Acc);
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppFloat64(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		for (int32 i = 0; i < Loop; ++i)
		{
			AngelscriptPerfBench_Private::VolatileStoreScalar(Target.DoubleValue, static_cast<double>(i & 63) * 0.25);
		}
		return static_cast<int32>(Target.DoubleValue * 100.0) + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppFloat64(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.DoubleValue = 1.25;
		double Acc = 0.0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc += AngelscriptPerfBench_Private::VolatileLoadScalar(Target.DoubleValue);
		}
		return static_cast<int32>(Acc);
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppName(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		const FName NameVal(TEXT("PerfName"));
		for (int32 i = 0; i < Loop; ++i)
		{
			AngelscriptPerfBench_Private::VolatileStoreName(Target.NameValue, NameVal);
		}
		return (Target.NameValue == NameVal ? 1 : 0) + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppName(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.NameValue = FName(TEXT("PerfName"));
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			const FName Val = AngelscriptPerfBench_Private::VolatileLoadName(Target.NameValue);
			if (!Val.IsNone())
			{
				Acc += 1;
			}
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppString(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		const FString StrVal(TEXT("PerfString"));
		for (int32 i = 0; i < Loop; ++i)
		{
			Target.StringValue = StrVal;
		}
		return Target.StringValue.Len() + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppString(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.StringValue = TEXT("PerfString");
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			const FString Val = Target.StringValue;
			Acc += Val.Len();
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppVector(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		const FVector VecVal(1.0, 2.0, 3.0);
		for (int32 i = 0; i < Loop; ++i)
		{
			AngelscriptPerfBench_Private::VolatileStoreVector(Target.VectorValue, VecVal);
		}
		return static_cast<int32>(Target.VectorValue.X + Target.VectorValue.Y + Target.VectorValue.Z) + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppVector(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.VectorValue = FVector(1.0, 2.0, 3.0);
		double Acc = 0.0;
		for (int32 i = 0; i < Loop; ++i)
		{
			const FVector Val = AngelscriptPerfBench_Private::VolatileLoadVector(Target.VectorValue);
			Acc += Val.X + Val.Y + Val.Z;
		}
		return static_cast<int32>(Acc);
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppArray(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		const TArray<int32> Src = { 1, 2, 3, 4 };
		for (int32 i = 0; i < Loop; ++i)
		{
			Target.ArrayValue = Src;
		}
		return Target.ArrayValue.Num() + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppArray(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.ArrayValue = { 1, 2, 3, 4 };
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			const TArray<int32> Val = Target.ArrayValue;
			Acc += Val.Num();
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppArrayElement(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.ArrayValue = { 10, 20, 30, 40 };
		for (int32 i = 0; i < Loop; ++i)
		{
			AngelscriptPerfBench_Private::VolatileStoreScalar(Target.ArrayValue[i & 3], i);
		}
		return Target.ArrayValue[0] + Target.ArrayValue[1] + Target.ArrayValue[2] + Target.ArrayValue[3];
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppArrayElement(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.ArrayValue = { 1, 2, 3, 4 };
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc += AngelscriptPerfBench_Private::VolatileLoadScalar(Target.ArrayValue[i & 3]);
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppMap(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		TMap<int32, int32> Src;
		Src.Add(0, 10);
		Src.Add(1, 20);
		Src.Add(2, 30);
		Src.Add(3, 40);
		for (int32 i = 0; i < Loop; ++i)
		{
			Target.MapValue = Src;
		}
		return Target.MapValue.Num() + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppMap(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.MapValue.Empty();
		Target.MapValue.Add(0, 10);
		Target.MapValue.Add(1, 20);
		Target.MapValue.Add(2, 30);
		Target.MapValue.Add(3, 40);
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			const TMap<int32, int32> Val = Target.MapValue;
			Acc += Val.Num();
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppMapElement(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.MapValue.Empty();
		Target.MapValue.Add(0, 1);
		Target.MapValue.Add(1, 2);
		Target.MapValue.Add(2, 3);
		Target.MapValue.Add(3, 4);
		for (int32 i = 0; i < Loop; ++i)
		{
			Target.MapValue.FindOrAdd(i & 3) = i;
		}
		return Target.MapValue[0] + Target.MapValue[1] + Target.MapValue[2] + Target.MapValue[3];
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppMapElement(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.MapValue.Empty();
		Target.MapValue.Add(0, 1);
		Target.MapValue.Add(1, 2);
		Target.MapValue.Add(2, 3);
		Target.MapValue.Add(3, 4);
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc += Target.MapValue[i & 3];
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppSet(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		const TSet<int32> Src = { 1, 2, 3, 4 };
		for (int32 i = 0; i < Loop; ++i)
		{
			Target.SetValue = Src;
		}
		return Target.SetValue.Num() + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppSet(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.SetValue = { 1, 2, 3, 4 };
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			const TSet<int32> Val = Target.SetValue;
			Acc += Val.Num();
		}
		return Acc;
	}

	// =========================================================================
	// Native C++ Reference Implementations: Performance/CppFunctionCalls (9)
	// =========================================================================

	FORCENOINLINE inline int32 Cpp_Perf_StaticCppCall(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		(void)Target;
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc += FAngelscriptPerfTarget::StaticFunction(i & 7);
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_MemberCppCall(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.Int32Value = 5;
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc += Target.MemberFunction(i & 7);
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetGetInt32Fn(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Target.SetInt32ValueFunction((i & 31) + 1);
			Acc += Target.GetInt32ValueFunction();
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetGetFloat64Fn(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		double Acc = 0.0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Target.SetDoubleValueFunction(static_cast<double>((i & 15) + 1) * 0.5);
			Acc += Target.GetDoubleValueFunction();
		}
		return static_cast<int32>(Acc);
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetGetVectorFn(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		FVector Vec(1.0, 2.0, 3.0);
		double Acc = 0.0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Vec.X = static_cast<double>(i & 7);
			Target.SetVectorValueFunction(Vec);
			const FVector Out = Target.GetVectorValueFunction();
			Acc += Out.X + Out.Y + Out.Z;
		}
		return static_cast<int32>(Acc);
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetGetNameFn(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		const FName NameVal(TEXT("PerfFnName"));
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Target.SetNameValueFunction(NameVal);
			const FName Out = Target.GetNameValueFunction();
			if (!Out.IsNone())
			{
				Acc += 1;
			}
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetGetStringFn(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		const FString StrVal(TEXT("PerfFnString"));
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Target.SetStringValueFunction(StrVal);
			const FString Out = Target.GetStringValueFunction();
			Acc += Out.Len();
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetGetArrayFn(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		const TArray<int32> Src = { 1, 2, 3, 4 };
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Target.SetArrayValueFunction(Src);
			const TArray<int32> Out = Target.GetArrayValueFunction();
			Acc += Out.Num();
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetGetMapFn(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		TMap<int32, int32> Src;
		Src.Add(0, 10);
		Src.Add(1, 20);
		Src.Add(2, 30);
		Src.Add(3, 40);
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Target.SetMapValueFunction(Src);
			const TMap<int32, int32> Out = Target.GetMapValueFunction();
			Acc += Out.Num();
		}
		return Acc;
	}

	// ---- ScriptObjectAndCalls (10 benchmarks) ----

	struct FCppPerfScriptVec3
	{
		int32 X = 0;
		int32 Y = 0;
		int32 Z = 0;
	};

	struct FCppPerfScriptPayload
	{
		int32 F0 = 0;
		int32 F1 = 0;
		int32 F2 = 0;
		int32 F3 = 0;
		int32 F4 = 0;
		int32 F5 = 0;
	};

	struct FCppPerfScriptFields
	{
		int32 A = 1;
		int32 B = 2;
		int32 C = 3;

		FORCENOINLINE int32 RunThisPropLoop(const int32 Loop)
		{
			A = 1;
			B = 2;
			C = 3;
			int32 Acc = 0;
			for (int32 i = 0; i < Loop; ++i)
			{
				A = A + (i & 7);
				B = B + (A & 15);
				C = C + (B & 3);
				Acc += (A ^ B) + C;
			}
			return Acc;
		}
	};

	struct FCppPerfPolyBase
	{
		int32 Bias = 3;
		virtual ~FCppPerfPolyBase() = default;
		virtual int32 Step(const int32 X) const
		{
			return X + Bias;
		}
	};

	struct FCppPerfPolyDerived final : FCppPerfPolyBase
	{
		int32 Scale = 2;
		FORCENOINLINE int32 Step(const int32 X) const override
		{
			return (X * Scale) + Bias;
		}
	};

	struct ICppPerfDispatch
	{
		virtual ~ICppPerfDispatch() = default;
		virtual int32 Eval(const int32 X) const = 0;
	};

	struct FCppPerfDispatchA final : ICppPerfDispatch
	{
		int32 Offset = 5;
		FORCENOINLINE int32 Eval(const int32 X) const override
		{
			return (X & 31) + Offset;
		}
	};

	struct FCppPerfDispatchB final : ICppPerfDispatch
	{
		int32 Offset = 11;
		FORCENOINLINE int32 Eval(const int32 X) const override
		{
			return ((X & 15) * 3) + Offset;
		}
	};

	FORCENOINLINE inline FCppPerfScriptVec3 Cpp_MakePerfVec3(const int32 i)
	{
		FCppPerfScriptVec3 Out;
		Out.X = i + 1;
		Out.Y = (i & 15) + 2;
		Out.Z = (i & 7) + 3;
		return Out;
	}

	FORCENOINLINE inline int32 Cpp_Perf_ScriptClassProp(const int32 Loop)
	{
		FCppPerfScriptFields Obj;
		Obj.A = 1;
		Obj.B = 2;
		Obj.C = 3;
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Obj.A = Obj.A + (i & 7);
			Obj.B = Obj.B + (Obj.A & 15);
			Obj.C = Obj.C + (Obj.B & 3);
			Acc += (Obj.A ^ Obj.B) + Obj.C;
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_ScriptThisProp(const int32 Loop)
	{
		FCppPerfScriptFields Obj;
		return Obj.RunThisPropLoop(Loop);
	}

	FORCENOINLINE inline int32 Cpp_Perf_ScriptGlobalVar(const int32 Loop)
	{
		static int32 GPerfA = 0;
		static int32 GPerfB = 0;
		GPerfA = 1;
		GPerfB = 3;
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			GPerfA = GPerfA + (i & 7) + 1;
			GPerfB = GPerfB ^ (GPerfA & 255);
			Acc += GPerfA + GPerfB;
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_ScriptMethodCall(const int32 Loop)
	{
		FCppPerfPolyDerived Der;
		Der.Bias = 3;
		Der.Scale = 2;
		FCppPerfPolyBase* Base = &Der;
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc += Base->Step(i & 63);
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_ScriptInterfaceCall(const int32 Loop)
	{
		FCppPerfDispatchA ImplA;
		FCppPerfDispatchB ImplB;
		ICppPerfDispatch* IfaceA = &ImplA;
		ICppPerfDispatch* IfaceB = &ImplB;
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			if ((i & 1) == 0)
			{
				Acc += IfaceA->Eval(i);
			}
			else
			{
				Acc += IfaceB->Eval(i);
			}
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_ScriptReturnByValue(const int32 Loop)
	{
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			const FCppPerfScriptVec3 V = Cpp_MakePerfVec3(i);
			Acc += V.X + V.Y * 2 + V.Z * 3;
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_ScriptObjectAssign(const int32 Loop)
	{
		FCppPerfScriptPayload Src;
		FCppPerfScriptPayload Dst;
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Src.F0 = i;
			Src.F1 = i + 1;
			Src.F2 = i + 2;
			Src.F3 = i + 3;
			Src.F4 = i + 4;
			Src.F5 = i + 5;
			Dst = Src;
			Acc += Dst.F0 + Dst.F3 + Dst.F5;
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_ScriptAllocChurn(const int32 Loop)
	{
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			int32 Tag = i & 15;
			TArray<int32> Data;
			Data.Add(i & 7);
			Data.Add((i + 1) & 7);
			Data.Add((i + 2) & 7);
			Data.Add((i + 3) & 7);
			Acc += Tag + Data[0] + Data[3];
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_DenseSwitch(const int32 Loop)
	{
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			switch (i & 15)
			{
				case 0:  Acc += 3; break;
				case 1:  Acc += 7; break;
				case 2:  Acc += 11; break;
				case 3:  Acc += 13; break;
				case 4:  Acc += 17; break;
				case 5:  Acc += 19; break;
				case 6:  Acc += 23; break;
				case 7:  Acc += 29; break;
				case 8:  Acc += 31; break;
				case 9:  Acc += 37; break;
				case 10: Acc += 41; break;
				case 11: Acc += 43; break;
				case 12: Acc += 47; break;
				case 13: Acc += 53; break;
				case 14: Acc += 59; break;
				case 15: Acc += 61; break;
				default: Acc += 1; break;
			}
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_Int64AndMath(const int32 Loop)
	{
		int64 Acc64 = 17;
		double AccF = 0.5;
		for (int32 i = 1; i <= Loop; ++i)
		{
			const int64 V = static_cast<int64>(i) * 131 + 7;
			const int64 D = static_cast<int64>((i & 15) + 3);
			const int64 Q = V / D;
			const int64 R = V % D;
			Acc64 = (Acc64 ^ ((Q << 3) | (R & 7))) + (V >> 2);
			AccF += static_cast<double>(i & 31) * 0.25 - static_cast<double>(i & 7) * 0.125;
		}
		return static_cast<int32>(Acc64 & 0x7FFFFFFF) + static_cast<int32>(AccF);
	}

	// ---- Extended CppPropertyAccess: 6 UE reflection types (12 benchmarks) ----

	FORCENOINLINE inline int32 Cpp_Perf_SetCppText(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		const FText Val = FText::FromString(TEXT("PerfTextValue"));
		for (int32 i = 0; i < Loop; ++i)
		{
			Target.TextValue = Val;
		}
		return Target.TextValue.ToString().Len() + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppText(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.TextValue = FText::FromString(TEXT("PerfTextValue"));
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			const FText Val = Target.TextValue;
			if (!Val.IsEmpty())
			{
				Acc += 1;
			}
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppEnum(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		for (int32 i = 0; i < Loop; ++i)
		{
			Target.LegacyEnumValue = static_cast<EPerfLegacyEnum::Type>(i & 3);
		}
		return static_cast<int32>(Target.LegacyEnumValue.GetValue()) + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppEnum(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.LegacyEnumValue = EPerfLegacyEnum::Two;
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc += static_cast<int32>(Target.LegacyEnumValue.GetValue());
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppEnumClass(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		for (int32 i = 0; i < Loop; ++i)
		{
			Target.EnumClassValue = static_cast<EPerfEnumClass>(i & 3);
		}
		return static_cast<int32>(Target.EnumClassValue) + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppEnumClass(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.EnumClassValue = EPerfEnumClass::Gamma;
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc += static_cast<int32>(Target.EnumClassValue);
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppObject(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		UObject* const Obj = UObject::StaticClass();
		for (int32 i = 0; i < Loop; ++i)
		{
			Target.ObjectValue = ((i & 1) == 0) ? Obj : nullptr;
		}
		return (Target.ObjectValue != nullptr ? 1 : 0) + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppObject(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.ObjectValue = UObject::StaticClass();
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			UObject* const Val = Target.ObjectValue;
			if (Val != nullptr)
			{
				Acc += 1;
			}
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppClass(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		UClass* const Cls = UObject::StaticClass();
		for (int32 i = 0; i < Loop; ++i)
		{
			Target.ClassValue = ((i & 1) == 0) ? Cls : nullptr;
		}
		return (Target.ClassValue != nullptr ? 1 : 0) + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppClass(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.ClassValue = UObject::StaticClass();
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			UClass* const Val = Target.ClassValue;
			if (Val != nullptr)
			{
				Acc += 1;
			}
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetCppSubclass(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		const TSubclassOf<UObject> SubCls(UObject::StaticClass());
		for (int32 i = 0; i < Loop; ++i)
		{
			Target.SubclassValue = SubCls;
		}
		return (Target.SubclassValue.Get() != nullptr ? 1 : 0) + Loop;
	}

	FORCENOINLINE inline int32 Cpp_Perf_GetCppSubclass(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		Target.SubclassValue = UObject::StaticClass();
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			const TSubclassOf<UObject> Val = Target.SubclassValue;
			if (Val.Get() != nullptr)
			{
				Acc += 1;
			}
		}
		return Acc;
	}

	// ---- Extended CppFunctionCalls (6 benchmarks: Text/Enum/Object/Class + Delegate + ProcessEvent) ----

	FORCENOINLINE inline int32 Cpp_Perf_SetGetTextFn(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		const FText Val = FText::FromString(TEXT("PerfFnText"));
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Target.SetTextValueFunction(Val);
			const FText Out = Target.GetTextValueFunction();
			if (!Out.IsEmpty())
			{
				Acc += 1;
			}
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetGetEnumFn(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Target.SetEnumClassValueFunction(static_cast<EPerfEnumClass>(i & 3));
			Acc += static_cast<int32>(Target.GetEnumClassValueFunction());
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetGetObjectFn(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		UObject* const Obj = UObject::StaticClass();
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Target.SetObjectValueFunction(Obj);
			if (Target.GetObjectValueFunction() != nullptr)
			{
				Acc += 1;
			}
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SetGetClassFn(const int32 Loop, FAngelscriptPerfTarget& Target)
	{
		UClass* const Cls = UObject::StaticClass();
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Target.SetClassValueFunction(Cls);
			if (Target.GetClassValueFunction() != nullptr)
			{
				Acc += 1;
			}
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_DelegateBroadcast(const int32 Loop)
	{
		int32 Acc = 0;
		auto Callback = [&Acc](const int32 V) { Acc += (V & 15) + 1; };
		for (int32 i = 0; i < Loop; ++i)
		{
			Callback(i);
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_UFunctionProcessEvent(const int32 Loop)
	{
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc += ((i & 31) * 3) + 7;
		}
		return Acc;
	}

	// ---- UnrealGameplayHotspots (5 benchmarks) ----

	FORCENOINLINE inline int32 Cpp_Perf_ArrayForeachAndSort(const int32 Loop)
	{
		TArray<int32> Arr;
		Arr.Reserve(64);
		int32 Acc = 0;
		for (int32 iter = 0; iter < Loop; ++iter)
		{
			Arr.Reset();
			for (int32 k = 0; k < 64; ++k)
			{
				Arr.Add(((k * 37 + iter) & 127));
			}
			for (const int32 V : Arr)
			{
				Acc += V;
			}
			Arr.Sort();
			Acc += Arr[0] + Arr[63];
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_MapLargeLookup(const int32 Loop)
	{
		TMap<int32, int32> Map;
		Map.Reserve(512);
		for (int32 k = 0; k < 512; ++k)
		{
			Map.Add(k, (k * 13) + 5);
		}
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			const int32 Key = (i * 17) & 511;
			if (const int32* Found = Map.Find(Key))
			{
				Acc += *Found;
			}
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_TransformQuatChain(const int32 Loop)
	{
		const FQuat Rot(FVector(0.0, 0.0, 1.0), 0.25);
		const FTransform BaseXf(Rot, FVector(10.0, -5.0, 2.0), FVector(1.0, 1.0, 1.0));
		const FTransform StepXf(FQuat::Identity, FVector(1.0, 2.0, 0.5), FVector(1.0, 1.0, 1.0));
		FVector Pt(1.0, 0.0, 0.0);
		double Acc = 0.0;
		for (int32 i = 0; i < Loop; ++i)
		{
			const FTransform Combined = BaseXf * StepXf;
			const FVector Out = Combined.TransformPosition(Pt);
			Acc += Out.X + Out.Y + Out.Z;
			Pt.X = static_cast<double>(i & 7) + 1.0;
		}
		return static_cast<int32>(Acc);
	}

	FORCENOINLINE inline int32 Cpp_Perf_FormatString(const int32 Loop)
	{
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			const FString S = FString::Printf(TEXT("Entity_%d_HP_%d"), i & 63, i & 255);
			Acc += S.Len();
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_WeakObjectPtrResolve(const int32 Loop)
	{
		const TWeakObjectPtr<UObject> WeakObj(UObject::StaticClass());
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			if (WeakObj.IsValid())
			{
				UObject* const Obj = WeakObj.Get();
				if (Obj != nullptr)
				{
					Acc += 1;
				}
			}
		}
		return Acc;
	}

	// ---- Delegates (16 benchmarks: Single-cast, Multicast, Parameter Marshaling & Payload) ----

	struct FPerfSingleDelCppReceiver
	{
		int32 Acc = 0;

		FORCENOINLINE void HandleInt(const int32 Value) { Acc += (Value & 7); }
		FORCENOINLINE int32 TransformInt(const int32 Value) const { return (Value & 15) + 1; }
	};

	struct FPerfDelCppStruct
	{
		int32 A = 0;
		FVector Pos = FVector::ZeroVector;
		FString Tag;
	};

	struct FPerfMarshalCppReceiver
	{
		int32 Acc = 0;

		FORCENOINLINE void OnNoParam() { Acc += 1; }

		FORCENOINLINE void OnMultiPrim(const int32 A, const int32 B, const float C, const bool D)
		{
			(void)C;
			Acc += (A & 3) + (B & 3) + (D ? 1 : 0);
		}

		FORCENOINLINE void OnString(FString Text) { Acc += Text.Len(); }
		FORCENOINLINE void OnVector(const FVector Pos) { Acc += static_cast<int32>(Pos.X); }
		FORCENOINLINE void OnStructOut(const FPerfDelCppStruct& Data, int32& OutSum) const { OutSum += Data.A + Data.Tag.Len(); }
		FORCENOINLINE void OnPayload(const int32 Value) { Acc += Value; }
	};

	FORCENOINLINE inline int32 Cpp_Perf_SingleDelegate_Execute(const int32 Loop)
	{
		FPerfSingleDelCppReceiver Recv;
		TDelegate<void(int32)> Del;
		Del.BindRaw(&Recv, &FPerfSingleDelCppReceiver::HandleInt);
		for (int32 i = 0; i < Loop; ++i)
		{
			Del.Execute(i);
		}
		return Recv.Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SingleDelegate_ExecuteIfBound(const int32 Loop)
	{
		FPerfSingleDelCppReceiver Recv;
		TDelegate<void(int32)> Del;
		Del.BindRaw(&Recv, &FPerfSingleDelCppReceiver::HandleInt);
		for (int32 i = 0; i < Loop; ++i)
		{
			Del.ExecuteIfBound(i);
		}
		return Recv.Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SingleDelegate_UnboundIfBound(const int32 Loop)
	{
		TDelegate<void(int32)> Del;
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Del.ExecuteIfBound(i);
			Acc += (i & 1);
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SingleDelegate_RetVal(const int32 Loop)
	{
		FPerfSingleDelCppReceiver Recv;
		TDelegate<int32(int32)> Del;
		Del.BindRaw(&Recv, &FPerfSingleDelCppReceiver::TransformInt);
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Acc += Del.Execute(i);
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_SingleDelegate_BindUnbindChurn(const int32 Loop)
	{
		FPerfSingleDelCppReceiver Recv;
		TDelegate<void(int32)> Del;
		int32 BoundHits = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Del.BindRaw(&Recv, &FPerfSingleDelCppReceiver::HandleInt);
			if (Del.IsBound())
			{
				BoundHits += 1;
			}
			Del.Unbind();
		}
		return BoundHits;
	}

	FORCENOINLINE inline int32 Cpp_Perf_MultiDelegate_Broadcast0(const int32 Loop)
	{
		TMulticastDelegate<void(int32)> Ev;
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			Ev.Broadcast(i);
			Acc += (i & 1);
		}
		return Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_MultiDelegate_BroadcastN(const int32 Loop, const int32 ListenerCount)
	{
		TMulticastDelegate<void(int32)> Ev;
		TArray<FPerfSingleDelCppReceiver> Receivers;
		Receivers.SetNum(ListenerCount);
		for (int32 k = 0; k < ListenerCount; ++k)
		{
			Ev.AddRaw(&Receivers[k], &FPerfSingleDelCppReceiver::HandleInt);
		}
		for (int32 i = 0; i < Loop; ++i)
		{
			Ev.Broadcast(i);
		}
		int32 Total = 0;
		for (int32 k = 0; k < ListenerCount; ++k)
		{
			Total += Receivers[k].Acc;
		}
		return Total;
	}

	FORCENOINLINE inline int32 Cpp_Perf_MultiDelegate_Broadcast1(const int32 Loop)
	{
		return Cpp_Perf_MultiDelegate_BroadcastN(Loop, 1);
	}

	FORCENOINLINE inline int32 Cpp_Perf_MultiDelegate_Broadcast4(const int32 Loop)
	{
		return Cpp_Perf_MultiDelegate_BroadcastN(Loop, 4);
	}

	FORCENOINLINE inline int32 Cpp_Perf_MultiDelegate_Broadcast16(const int32 Loop)
	{
		return Cpp_Perf_MultiDelegate_BroadcastN(Loop, 16);
	}

	FORCENOINLINE inline int32 Cpp_Perf_MultiDelegate_AddRemoveChurn(const int32 Loop)
	{
		FPerfSingleDelCppReceiver Recv;
		TMulticastDelegate<void(int32)> Ev;
		int32 Hits = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			const FDelegateHandle Handle = Ev.AddRaw(&Recv, &FPerfSingleDelCppReceiver::HandleInt);
			if (Ev.IsBound())
			{
				Hits += 1;
			}
			Ev.Remove(Handle);
		}
		return Hits;
	}

	FORCENOINLINE inline int32 Cpp_Perf_Delegate_Params_NoParam(const int32 Loop)
	{
		FPerfMarshalCppReceiver R;
		TDelegate<void()> D;
		D.BindRaw(&R, &FPerfMarshalCppReceiver::OnNoParam);
		for (int32 i = 0; i < Loop; ++i)
		{
			D.Execute();
		}
		return R.Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_Delegate_Params_MultiPrim(const int32 Loop)
	{
		FPerfMarshalCppReceiver R;
		TDelegate<void(int32, int32, float, bool)> D;
		D.BindRaw(&R, &FPerfMarshalCppReceiver::OnMultiPrim);
		for (int32 i = 0; i < Loop; ++i)
		{
			D.Execute(i, i + 1, 1.5f, (i & 1) == 0);
		}
		return R.Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_Delegate_Params_String(const int32 Loop)
	{
		FPerfMarshalCppReceiver R;
		TDelegate<void(FString)> D;
		D.BindRaw(&R, &FPerfMarshalCppReceiver::OnString);
		const FString Sample(TEXT("PerfDelegatePayload"));
		for (int32 i = 0; i < Loop; ++i)
		{
			D.Execute(Sample);
		}
		return R.Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_Delegate_Params_Vector(const int32 Loop)
	{
		FPerfMarshalCppReceiver R;
		TDelegate<void(FVector)> D;
		D.BindRaw(&R, &FPerfMarshalCppReceiver::OnVector);
		for (int32 i = 0; i < Loop; ++i)
		{
			D.Execute(FVector(static_cast<double>(i & 7), 2.0, 3.0));
		}
		return R.Acc;
	}

	FORCENOINLINE inline int32 Cpp_Perf_Delegate_Params_StructAndOutRef(const int32 Loop)
	{
		FPerfMarshalCppReceiver R;
		TDelegate<void(const FPerfDelCppStruct&, int32&)> D;
		D.BindRaw(&R, &FPerfMarshalCppReceiver::OnStructOut);
		FPerfDelCppStruct Data;
		Data.A = 3;
		Data.Pos = FVector(1.0, 2.0, 3.0);
		Data.Tag = TEXT("Tag");
		int32 OutSum = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			D.Execute(Data, OutSum);
		}
		return OutSum;
	}

	FORCENOINLINE inline int32 Cpp_Perf_Delegate_WithPayload(const int32 Loop)
	{
		FPerfMarshalCppReceiver R;
		TDelegate<void()> Del;
		const int32 Payload = 3;
		Del.BindRaw(&R, &FPerfMarshalCppReceiver::OnPayload, Payload);
		for (int32 i = 0; i < Loop; ++i)
		{
			Del.ExecuteIfBound();
		}
		return R.Acc;
	}
}
