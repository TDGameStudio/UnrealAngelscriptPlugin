#pragma once

#include "CoreMinimal.h"
#include "Binds/AngelscriptModuleBindingABI.h"
#include "GameFramework/Actor.h"
#include "UObject/Class.h"
#include "UObject/NameTypes.h"

#include <atomic>
#include <cstring>

namespace AngelscriptModuleBindingTestFixtures
{
	inline std::atomic<int32> GScopedCounterLiveInstances{ 0 };
	inline const uint64 GFixtureGlobalCounter = 123456789ull;

	namespace ModBindConfig
	{
		inline const int32 MaxSlots = 64;
		constexpr int32 MaxRetries = 7;
	}

	namespace ModBindMath
	{
		inline float ClampF32(float Value, float MinVal, float MaxVal)
		{
			return Value < MinVal ? MinVal : (Value > MaxVal ? MaxVal : Value);
		}
	}

	inline bool ModBind_IsReady()
	{
		return true;
	}

	// 16-byte aligned SIMD pure C++ struct (tests Align16, copy/assign, ==, GetTypeHash, raw UObject* accessors, methods, fields)
	struct alignas(16) FModBindSimdVec4
	{
		float X = 0.0f;
		float Y = 0.0f;
		float Z = 0.0f;
		float W = 1.0f;
		UObject* OwnerObj = nullptr;
		uint32 bArmed : 1;
		uint32 ModeBits : 3;

		FModBindSimdVec4()
			: bArmed(0)
			, ModeBits(0)
		{
		}

		FModBindSimdVec4(float InX, float InY, float InZ, float InW)
			: X(InX)
			, Y(InY)
			, Z(InZ)
			, W(InW)
			, bArmed(0)
			, ModeBits(0)
		{
		}

		bool operator==(const FModBindSimdVec4& Other) const
		{
			return X == Other.X && Y == Other.Y && Z == Other.Z && W == Other.W;
		}

		float ComputeDot(const FModBindSimdVec4& Other) const
		{
			return X * Other.X + Y * Other.Y + Z * Other.Z + W * Other.W;
		}

		void ScaleBy(float Factor)
		{
			X *= Factor;
			Y *= Factor;
			Z *= Factor;
			W *= Factor;
		}
	};

	inline uint32 GetTypeHash(const FModBindSimdVec4& Value)
	{
		return HashCombine(::GetTypeHash(Value.X), HashCombine(::GetTypeHash(Value.Y), HashCombine(::GetTypeHash(Value.Z), ::GetTypeHash(Value.W))));
	}

	// Non-trivially destructible struct for TArray<T> lifecycle & zero-leak verification
	struct FModBindScopedCounter
	{
		int32 Tag = 0;

		FModBindScopedCounter()
		{
			GScopedCounterLiveInstances.fetch_add(1, std::memory_order_relaxed);
		}

		explicit FModBindScopedCounter(int32 InTag)
			: Tag(InTag)
		{
			GScopedCounterLiveInstances.fetch_add(1, std::memory_order_relaxed);
		}

		FModBindScopedCounter(const FModBindScopedCounter& Other)
			: Tag(Other.Tag)
		{
			GScopedCounterLiveInstances.fetch_add(1, std::memory_order_relaxed);
		}

		FModBindScopedCounter& operator=(const FModBindScopedCounter& Other)
		{
			Tag = Other.Tag;
			return *this;
		}

		~FModBindScopedCounter()
		{
			GScopedCounterLiveInstances.fetch_sub(1, std::memory_order_relaxed);
		}

		bool operator==(const FModBindScopedCounter& Other) const
		{
			return Tag == Other.Tag;
		}
	};

	inline uint32 GetTypeHash(const FModBindScopedCounter& Value)
	{
		return ::GetTypeHash(Value.Tag);
	}

	// Non-copyable handle struct (CopyConstruct == nullptr, Assign == nullptr)
	struct FModBindUniqueHandle
	{
		int32 HandleId = 77;
		const double ReadOnlyStamp = 42.5;
		int32 FinalizedBadge = 88;
		int32 ConflictingIdStorage = 99;

		FModBindUniqueHandle() = default;
		FModBindUniqueHandle(const FModBindUniqueHandle&) = delete;
		FModBindUniqueHandle& operator=(const FModBindUniqueHandle&) = delete;

		int32 GetId() const { return HandleId; }
		int32 OverloadedTag(FName Tag) const { return Tag.IsNone() ? 0 : 100; }
		int32 OverloadedTag(int32 TagId) const { return TagId * 2; }

	protected:
		int32 ProtectedScore = 15;
		int32 GetProtectedScore() const { return ProtectedScore; }

	private:
		int32 SecretCode = 9001;
		void ResetSecretCode() { SecretCode = 0; }

		friend struct FModBindPrivateFriend;
	};

	struct FModBindPrivateFriend
	{
		static int32 GetSecretCode(const FModBindUniqueHandle* Self) { return Self->SecretCode; }
		static void ResetSecretCode(FModBindUniqueHandle* Self) { Self->ResetSecretCode(); }
	};

	struct FModBindUniqueHandleAccessor : public FModBindUniqueHandle
	{
		using FModBindUniqueHandle::ProtectedScore;
		static int32 Prot_GetProtectedScore(const FModBindUniqueHandle* Self)
		{
			return static_cast<const FModBindUniqueHandleAccessor*>(Self)->GetProtectedScore();
		}
	};

	// Direct-forwarding ABI service functions (testing float32, float64, const FVector&, int32&, const FString&, by-value FString)
	struct FModBindService
	{
		static int32 AddInts(int32 A, int32 B)
		{
			return A + B;
		}

		static double MixNumbers(float A, double B, const FVector& Offset, int32& OutDelta)
		{
			OutDelta += static_cast<int32>(Offset.Z);
			return static_cast<double>(A) + B + Offset.X + Offset.Y;
		}

		static FString ConcatStrings(const FString& A, const FString& B)
		{
			return A + TEXT(":") + B;
		}
	};

	// Direct C forwarding wrappers matching AngelscriptClangBindTool CodeEmitter output
	namespace Wrappers
	{
		static void Op_Simd_Construct(void* P) { new (P) FModBindSimdVec4(); }
		static void Op_Simd_Copy(void* P, const void* Other) { new (P) FModBindSimdVec4(*static_cast<const FModBindSimdVec4*>(Other)); }
		static void* Op_Simd_Assign(void* P, const void* Other) { *static_cast<FModBindSimdVec4*>(P) = *static_cast<const FModBindSimdVec4*>(Other); return P; }
		static bool Op_Simd_Equals(const void* A, const void* B) { return *static_cast<const FModBindSimdVec4*>(A) == *static_cast<const FModBindSimdVec4*>(B); }
		static uint32_t Op_Simd_Hash(const void* P) { return static_cast<uint32_t>(GetTypeHash(*static_cast<const FModBindSimdVec4*>(P))); }

		static void Op_Scoped_Construct(void* P) { new (P) FModBindScopedCounter(); }
		static void Op_Scoped_Copy(void* P, const void* Other) { new (P) FModBindScopedCounter(*static_cast<const FModBindScopedCounter*>(Other)); }
		static void Op_Scoped_Destruct(void* P) { static_cast<FModBindScopedCounter*>(P)->~FModBindScopedCounter(); }
		static void* Op_Scoped_Assign(void* P, const void* Other) { *static_cast<FModBindScopedCounter*>(P) = *static_cast<const FModBindScopedCounter*>(Other); return P; }
		static bool Op_Scoped_Equals(const void* A, const void* B) { return *static_cast<const FModBindScopedCounter*>(A) == *static_cast<const FModBindScopedCounter*>(B); }
		static uint32_t Op_Scoped_Hash(const void* P) { return static_cast<uint32_t>(GetTypeHash(*static_cast<const FModBindScopedCounter*>(P))); }

		static void Op_Handle_Construct(void* P) { new (P) FModBindUniqueHandle(); }

		// NoExport UScriptStruct proxy (exercises StructIsUnrealStruct | StructNoExport -> GetUnrealStruct() / CanCreateProperty())
		static UScriptStruct* Op_NoExportProxy_GetUnrealStruct() { return TBaseStructure<FVector>::Get(); }
		static void Op_NoExportProxy_Construct(void* P) { new (P) FVector(ForceInitToZero); }
		static void Op_NoExportProxy_Copy(void* P, const void* Other) { new (P) FVector(*static_cast<const FVector*>(Other)); }
		static void* Op_NoExportProxy_Assign(void* P, const void* Other) { *static_cast<FVector*>(P) = *static_cast<const FVector*>(Other); return P; }

		// Direct UFUNCTION wrapper injected into ClassFunctionBindings for Phase 5 Bind_BlueprintCallable upgrade
		static bool Call_AActor_IsActorTickEnabled(const AActor* Self) { return Self != nullptr && Self->IsActorTickEnabled(); }

		static void Call_Simd_Ctor4(FModBindSimdVec4* Self, float X, float Y, float Z, float W) { new (Self) FModBindSimdVec4(X, Y, Z, W); }
		static float Call_Simd_ComputeDot(const FModBindSimdVec4* Self, const FModBindSimdVec4& Other) { return Self->ComputeDot(Other); }
		static void Call_Simd_ScaleBy(FModBindSimdVec4* Self, float Factor) { Self->ScaleBy(Factor); }
		static bool Call_Simd_GetbArmed(const FModBindSimdVec4* Self) { return Self->bArmed != 0; }
		static void Call_Simd_SetbArmed(FModBindSimdVec4* Self, bool Value) { Self->bArmed = Value ? 1u : 0u; }
		static uint32 Call_Simd_GetModeBits(const FModBindSimdVec4* Self) { return static_cast<uint32>(Self->ModeBits); }
		static void Call_Simd_SetModeBits(FModBindSimdVec4* Self, uint32 Value) { Self->ModeBits = Value; }
		static UObject* Call_Simd_GetOwnerObj(const FModBindSimdVec4* Self) { return Self->OwnerObj; }
		static void Call_Simd_SetOwnerObj(FModBindSimdVec4* Self, UObject* Value) { Self->OwnerObj = Value; }

		static void Call_Scoped_Ctor1(FModBindScopedCounter* Self, int32 InTag) { new (Self) FModBindScopedCounter(InTag); }

		static int32 Call_Handle_GetId(const FModBindUniqueHandle* Self) { return Self->GetId(); }
		static int32 Call_Handle_OverloadName(const FModBindUniqueHandle* Self, FName Tag) { return Self->OverloadedTag(Tag); }
		static int32 Call_Handle_OverloadInt(const FModBindUniqueHandle* Self, int32 TagId) { return Self->OverloadedTag(TagId); }
		static int32 Call_Handle_GetProtectedScore(const FModBindUniqueHandle* Self) { return FModBindUniqueHandleAccessor::Prot_GetProtectedScore(Self); }
		static int32 Call_Handle_GetSecretCode(const FModBindUniqueHandle* Self) { return FModBindPrivateFriend::GetSecretCode(Self); }
		static void Call_Handle_ResetSecretCode(FModBindUniqueHandle* Self) { FModBindPrivateFriend::ResetSecretCode(Self); }

		static int32 Call_Service_AddInts(int32 A, int32 B) { return FModBindService::AddInts(A, B); }
		static double Call_Service_MixNumbers(float A, double B, const FVector& Offset, int32& OutDelta) { return FModBindService::MixNumbers(A, B, Offset, OutDelta); }
		static FString Call_Service_ConcatStrings(const FString& A, const FString& B) { return FModBindService::ConcatStrings(A, B); }

		static bool Call_Global_IsReady() { return ModBind_IsReady(); }
		static int32 Call_ModBindConfig_GetMaxRetries() { return ModBindConfig::MaxRetries; }
		static float Call_ModBindMath_ClampF32(float V, float Lo, float Hi) { return ModBindMath::ClampF32(V, Lo, Hi); }
	}

	inline const AngelscriptBindingABI::FModuleBindingTable* GetTestModuleBindingTable()
	{
		using namespace AngelscriptBindingABI;
		static struct FStaticTableHolder
		{
			TArray<char> Pool;
			FStructRuntimeOps StructOps[4];
			FStructBindMeta StructMeta[4];
			FFieldMeta Fields[9];
			FTypeErasedFuncPtr FuncPtrs[23];
			FModuleBindingCallerFn FuncCallers[23];
			FFuncMeta FuncMeta[23];
			const void* GlobalVarPtrs[2];
			FGlobalVarMeta GlobalVarMeta[2];
			FClassGroup ClassGroups[5];
			FNamespaceGroup NamespaceGroups[3];
			FModuleBindingTable Table;

			uint32 AddStr(const char* S)
			{
				const uint32 Offset = static_cast<uint32>(Pool.Num());
				const size_t Len = std::strlen(S);
				Pool.Append(S, static_cast<int32>(Len) + 1);
				return Offset;
			}

			FStaticTableHolder()
			{
				const uint32 ModOff = AddStr("ModuleBindingTestFixtures");

				// Structs sorted by ASCII: FModBindNoExportProxy, FModBindScopedCounter, FModBindSimdVec4, FModBindUniqueHandle
				const uint32 NoExportProxyNameOff = AddStr("FModBindNoExportProxy");
				const uint32 ScopedNameOff = AddStr("FModBindScopedCounter");
				const uint32 SimdNameOff = AddStr("FModBindSimdVec4");
				const uint32 HandleNameOff = AddStr("FModBindUniqueHandle");
				const uint32 ServiceNameOff = AddStr("FModBindService");
				const uint32 ActorNameOff = AddStr("AActor");

				// Fields: [0]=ScopedCounter.Tag, [1..4]=SimdVec4.{X,Y,Z,W}, [5..6]=UniqueHandle.{HandleId,ReadOnlyStamp},
				//         [7..8]=Phase 7 class fields on FModBindUniqueHandle (Phase7AliasId binds; Id conflicts with GetId() and must be skipped)
				Fields[0] = { AddStr("int32 Tag"), static_cast<uint32_t>(offsetof(FModBindScopedCounter, Tag)), EFieldFlags::None };
				Fields[1] = { AddStr("float32 X"), static_cast<uint32_t>(offsetof(FModBindSimdVec4, X)), EFieldFlags::None };
				Fields[2] = { AddStr("float32 Y"), static_cast<uint32_t>(offsetof(FModBindSimdVec4, Y)), EFieldFlags::None };
				Fields[3] = { AddStr("float32 Z"), static_cast<uint32_t>(offsetof(FModBindSimdVec4, Z)), EFieldFlags::None };
				Fields[4] = { AddStr("float32 W"), static_cast<uint32_t>(offsetof(FModBindSimdVec4, W)), EFieldFlags::None };
				Fields[5] = { AddStr("int32 HandleId"), static_cast<uint32_t>(offsetof(FModBindUniqueHandle, HandleId)), EFieldFlags::None };
				Fields[6] = { AddStr("const float64 ReadOnlyStamp"), static_cast<uint32_t>(offsetof(FModBindUniqueHandle, ReadOnlyStamp)), EFieldFlags::FieldReadOnly };
				Fields[7] = { AddStr("const int32 FinalizedBadge"), static_cast<uint32_t>(offsetof(FModBindUniqueHandle, FinalizedBadge)), EFieldFlags::FieldReadOnly };
				Fields[8] = { AddStr("const int32 Id"), static_cast<uint32_t>(offsetof(FModBindUniqueHandle, ConflictingIdStorage)), EFieldFlags::FieldReadOnly };

				// StructOps (matching angelscript.h exact AppClassFlags)
				constexpr uint32 AsAppClass = 0x00000100u;
				constexpr uint32 AsCtor = 0x00000200u;
				constexpr uint32 AsDtor = 0x00000400u;
				constexpr uint32 AsAssign = 0x00000800u;
				constexpr uint32 AsCopyCtor = 0x00001000u;
				constexpr uint32 AsAllInts = 0x00010000u;
				constexpr uint32 AsAlign8 = 0x00080000u;
				constexpr uint32 AsAlign16 = 0x40000000u;

				StructOps[0] = {
					static_cast<uint32_t>(sizeof(FVector)),
					static_cast<uint32_t>(alignof(FVector)),
					AngelscriptBindingABI::EStructFlags::StructIsUnrealStruct | AngelscriptBindingABI::EStructFlags::StructNoExport | AngelscriptBindingABI::EStructFlags::StructCopyable,
					0u, &Wrappers::Op_NoExportProxy_GetUnrealStruct,
					&Wrappers::Op_NoExportProxy_Construct, &Wrappers::Op_NoExportProxy_Copy, nullptr,
					&Wrappers::Op_NoExportProxy_Assign, nullptr, nullptr
				};
				StructMeta[0] = { NoExportProxyNameOff, AsAppClass | AsCtor | AsAssign | AsCopyCtor | AsAlign8, 0u, 0u };

				StructOps[1] = {
					static_cast<uint32_t>(sizeof(FModBindScopedCounter)),
					static_cast<uint32_t>(alignof(FModBindScopedCounter)),
					AngelscriptBindingABI::EStructFlags::StructCopyable | AngelscriptBindingABI::EStructFlags::StructHasEquals | AngelscriptBindingABI::EStructFlags::StructHasHash,
					0u, nullptr,
					&Wrappers::Op_Scoped_Construct, &Wrappers::Op_Scoped_Copy, &Wrappers::Op_Scoped_Destruct,
					&Wrappers::Op_Scoped_Assign, &Wrappers::Op_Scoped_Equals, &Wrappers::Op_Scoped_Hash
				};
				StructMeta[1] = { ScopedNameOff, AsAppClass | AsCtor | AsDtor | AsAssign | AsCopyCtor | AsAllInts, 0u, 1u };

				StructOps[2] = {
					static_cast<uint32_t>(sizeof(FModBindSimdVec4)),
					static_cast<uint32_t>(alignof(FModBindSimdVec4)),
					AngelscriptBindingABI::EStructFlags::StructCopyable | AngelscriptBindingABI::EStructFlags::StructHasEquals | AngelscriptBindingABI::EStructFlags::StructHasHash,
					0u, nullptr,
					&Wrappers::Op_Simd_Construct, &Wrappers::Op_Simd_Copy, nullptr,
					&Wrappers::Op_Simd_Assign, &Wrappers::Op_Simd_Equals, &Wrappers::Op_Simd_Hash
				};
				StructMeta[2] = { SimdNameOff, AsAppClass | AsCtor | AsAssign | AsCopyCtor | AsAlign8 | AsAlign16, 1u, 4u };

				StructOps[3] = {
					static_cast<uint32_t>(sizeof(FModBindUniqueHandle)),
					static_cast<uint32_t>(alignof(FModBindUniqueHandle)),
					AngelscriptBindingABI::EStructFlags::None,
					0u, nullptr,
					&Wrappers::Op_Handle_Construct, nullptr, nullptr,
					nullptr, nullptr, nullptr
				};
				StructMeta[3] = { HandleNameOff, AsAppClass | AsCtor | AsAlign8, 5u, 2u };

#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable: 4191)
#endif
				uint32 f = 0;
				auto PushFn = [&](auto FnPtr, const char* Sig, const char* Name, uint32 Flags, uint16 Params)
				{
					FuncPtrs[f] = reinterpret_cast<FTypeErasedFuncPtr>(FnPtr);
					FuncCallers[f] = MakeCaller(FnPtr);
					FuncMeta[f] = { AddStr(Sig), AddStr(Name), Flags, Params, 0u };
					++f;
				};

				// Group 0: AActor (1 injected UFUNCTION direct wrapper for Phase 5 Bind_BlueprintCallable)
				const uint32 ActorFuncStart = f;
				PushFn(&Wrappers::Call_AActor_IsActorTickEnabled, "bool IsActorTickEnabled() const", "IsActorTickEnabled", EFuncFlags::FuncConst | EFuncFlags::FuncIsUFunction, 1u);
				ClassGroups[0] = { ActorNameOff, 0u, 0u, ActorFuncStart, f - ActorFuncStart };

				// Group 1: FModBindScopedCounter (1 func: custom ctor)
				const uint32 ScopedFuncStart = f;
				PushFn(&Wrappers::Call_Scoped_Ctor1, "void f(int32 InTag)", "f", EFuncFlags::FuncIsConstructor, 2u);
				ClassGroups[1] = { ScopedNameOff, 0u, 0u, ScopedFuncStart, f - ScopedFuncStart };

				// Group 2: FModBindService (3 static funcs in namespace FModBindService)
				const uint32 ServiceFuncStart = f;
				PushFn(&Wrappers::Call_Service_AddInts, "int32 AddInts(int32 A, int32 B)", "AddInts", EFuncFlags::FuncIsStatic, 2u);
				PushFn(&Wrappers::Call_Service_ConcatStrings, "FString ConcatStrings(const FString& A, const FString& B)", "ConcatStrings", EFuncFlags::FuncIsStatic, 2u);
				PushFn(&Wrappers::Call_Service_MixNumbers, "float64 MixNumbers(float32 A, float64 B, const FVector& Offset, int32& OutDelta)", "MixNumbers", EFuncFlags::FuncIsStatic, 4u);
				ClassGroups[2] = { ServiceNameOff, 0u, 0u, ServiceFuncStart, f - ServiceFuncStart };

				// Group 3: FModBindSimdVec4 (9 funcs: ctor + methods + bitfields + raw UObject* accessors)
				const uint32 SimdFuncStart = f;
				PushFn(&Wrappers::Call_Simd_ComputeDot, "float32 ComputeDot(const FModBindSimdVec4& Other) const", "ComputeDot", EFuncFlags::FuncConst, 2u);
				PushFn(&Wrappers::Call_Simd_GetModeBits, "uint32 GetModeBits() const", "GetModeBits", EFuncFlags::FuncConst | EFuncFlags::FuncGeneratedAccessor, 1u);
				PushFn(&Wrappers::Call_Simd_GetOwnerObj, "UObject GetOwnerObj() const", "GetOwnerObj", EFuncFlags::FuncConst | EFuncFlags::FuncGeneratedAccessor, 1u);
				PushFn(&Wrappers::Call_Simd_GetbArmed, "bool GetbArmed() const", "GetbArmed", EFuncFlags::FuncConst | EFuncFlags::FuncGeneratedAccessor, 1u);
				PushFn(&Wrappers::Call_Simd_ScaleBy, "void ScaleBy(float32 Factor)", "ScaleBy", EFuncFlags::None, 2u);
				PushFn(&Wrappers::Call_Simd_SetModeBits, "void SetModeBits(uint32 Value)", "SetModeBits", EFuncFlags::FuncGeneratedAccessor, 2u);
				PushFn(&Wrappers::Call_Simd_SetOwnerObj, "void SetOwnerObj(UObject Value)", "SetOwnerObj", EFuncFlags::FuncGeneratedAccessor, 2u);
				PushFn(&Wrappers::Call_Simd_SetbArmed, "void SetbArmed(bool Value)", "SetbArmed", EFuncFlags::FuncGeneratedAccessor, 2u);
				PushFn(&Wrappers::Call_Simd_Ctor4, "void f(float32 InX, float32 InY, float32 InZ, float32 InW)", "f", EFuncFlags::FuncIsConstructor, 5u);
				ClassGroups[3] = { SimdNameOff, 0u, 0u, SimdFuncStart, f - SimdFuncStart };

				// Group 4: FModBindUniqueHandle (6 funcs + 2 Phase 7 class fields)
				const uint32 HandleFuncStart = f;
				PushFn(&Wrappers::Call_Handle_GetId, "int32 GetId() const", "GetId", EFuncFlags::FuncConst, 1u);
				PushFn(&Wrappers::Call_Handle_GetProtectedScore, "int32 GetProtectedScore() const", "GetProtectedScore", EFuncFlags::FuncConst | EFuncFlags::FuncProtected, 1u);
				PushFn(&Wrappers::Call_Handle_GetSecretCode, "int32 GetSecretCode() const", "GetSecretCode", EFuncFlags::FuncConst | EFuncFlags::FuncPrivate | EFuncFlags::FuncGeneratedAccessor, 1u);
				PushFn(&Wrappers::Call_Handle_OverloadName, "int32 OverloadedTag(FName Tag) const", "OverloadedTag", EFuncFlags::FuncConst, 2u);
				PushFn(&Wrappers::Call_Handle_OverloadInt, "int32 OverloadedTag(int32 TagId) const", "OverloadedTag", EFuncFlags::FuncConst, 2u);
				PushFn(&Wrappers::Call_Handle_ResetSecretCode, "void ResetSecretCode()", "ResetSecretCode", EFuncFlags::FuncPrivate, 1u);
				ClassGroups[4] = { HandleNameOff, 7u, 2u, HandleFuncStart, f - HandleFuncStart };

				// Global vars & namespace groups: "", "ModBindConfig", "ModBindMath"
				GlobalVarPtrs[0] = static_cast<const void*>(&GFixtureGlobalCounter);
				GlobalVarMeta[0] = { AddStr("const uint64 GFixtureGlobalCounter"), EFieldFlags::FieldReadOnly };
				GlobalVarPtrs[1] = static_cast<const void*>(&ModBindConfig::MaxSlots);
				GlobalVarMeta[1] = { AddStr("const int32 MaxSlots"), EFieldFlags::FieldReadOnly };

				const uint32 RootNsOff = AddStr("");
				const uint32 ConfigNsOff = AddStr("ModBindConfig");
				const uint32 MathNsOff = AddStr("ModBindMath");

				const uint32 RootFnStart = f;
				PushFn(&Wrappers::Call_Global_IsReady, "bool ModBind_IsReady()", "ModBind_IsReady", EFuncFlags::FuncIsStatic, 0u);
				NamespaceGroups[0] = { RootNsOff, 0u, 1u, RootFnStart, 1u };

				const uint32 ConfigFnStart = f;
				PushFn(&Wrappers::Call_ModBindConfig_GetMaxRetries, "int32 GetMaxRetries()", "GetMaxRetries", EFuncFlags::FuncIsStatic | EFuncFlags::FuncGeneratedAccessor, 0u);
				NamespaceGroups[1] = { ConfigNsOff, 1u, 1u, ConfigFnStart, 1u };

				const uint32 MathFnStart = f;
				PushFn(&Wrappers::Call_ModBindMath_ClampF32, "float32 ClampF32(float32 Value, float32 MinVal, float32 MaxVal)", "ClampF32", EFuncFlags::FuncIsStatic, 3u);
				NamespaceGroups[2] = { MathNsOff, 2u, 0u, MathFnStart, 1u };
#if defined(_MSC_VER)
#pragma warning(pop)
#endif

				Table = {
					TableMagic,
					AbiVersion,
					static_cast<uint32_t>(sizeof(FModuleBindingTable)),
					ETableFlags::None,
					ModOff,
					static_cast<uint32_t>(Pool.Num()),
					Pool.GetData(),
					StructOps,
					StructMeta,
					4u,
					9u,
					Fields,
					FuncPtrs,
					FuncCallers,
					FuncMeta,
					f,
					2u,
					GlobalVarPtrs,
					GlobalVarMeta,
					ClassGroups,
					5u,
					3u,
					NamespaceGroups
				};
			}
		} Holder;
		return &Holder.Table;
	}
}
