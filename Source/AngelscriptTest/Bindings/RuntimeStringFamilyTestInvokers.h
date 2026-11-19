#pragma once

#include "RuntimePreprocessorTestUtils.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"
#include "StartAngelscriptHeaders.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptStringFamilyTest
{
	using namespace AngelscriptPreprocessorTestUtils;

	template<typename T> struct TStringFunctionType;
	template<> struct TStringFunctionType<int32> { using Property = FIntProperty; static constexpr auto Name = TEXT("int"); };
	template<> struct TStringFunctionType<FString> { using Property = FStrProperty; static constexpr auto Name = TEXT("FString"); };
	template<> struct TStringFunctionType<FName> { using Property = FNameProperty; static constexpr auto Name = TEXT("FName"); };
	template<> struct TStringFunctionType<FText> { using Property = FTextProperty; static constexpr auto Name = TEXT("FText"); };

	inline FString FormatType(asIScriptEngine& Engine, int32 Id)
	{
		if (Id == asTYPEID_VOID) return TEXT("void");
		if (Id == asTYPEID_BOOL) return TEXT("bool");
		if (Id == asTYPEID_INT32) return TEXT("int");
		const auto* Type = Engine.GetTypeInfoById(Id);
		return Type && !(Id & asTYPEID_OBJHANDLE) ? FString(UTF8_TO_TCHAR(Type->GetName())) : FString();
	}

	inline bool BorrowsAuthoredValue(const asIScriptFunction& Function, asUINT Index)
	{
		const auto& Borrows = static_cast<const asCScriptFunction&>(Function).sourceValueParameterBorrows;
		return Index < Borrows.GetLength() && Borrows[Index];
	}

	inline asIScriptFunction* FindOriginalGlobal(asIScriptModule& Module, const TCHAR* Declaration)
	{
		const FString Signature(Declaration);
		int32 Open = INDEX_NONE;
		FString ReturnType, Name;
		if (!Signature.FindChar(TEXT('('), Open) || !Signature.EndsWith(TEXT(")")) ||
			!Signature.Left(Open).Split(TEXT(" "), &ReturnType, &Name)) return nullptr;

		TArray<FString> Params;
		Signature.Mid(Open + 1, Signature.Len() - Open - 2).ParseIntoArray(Params, TEXT(","), true);
		for (FString& Param : Params) Param.ReplaceInline(TEXT(" "), TEXT(""));

		asIScriptEngine& Engine = *Module.GetEngine();
		asIScriptFunction* Match = nullptr;
		for (asUINT Index = 0; Index < Module.GetFunctionCount(); ++Index)
		{
			auto* Function = Module.GetFunctionByIndex(Index);
			if (!Function || Function->GetObjectType() || *Function->GetNamespace() ||
				Name != UTF8_TO_TCHAR(Function->GetName()) || Function->GetParamCount() != asUINT(Params.Num()) ||
				ReturnType != FormatType(Engine, Function->GetReturnTypeId())) continue;

			bool bMatches = true;
			for (int32 ParamIndex = 0; ParamIndex < Params.Num(); ++ParamIndex)
			{
				int32 TypeId = 0;
				asDWORD Flags = 0;
				if (Function->GetParam(ParamIndex, &TypeId, &Flags) < 0) { bMatches = false; break; }
				FString Param = FormatType(Engine, TypeId);
				// The callable metadata preserves which references were authored as values.
				const asDWORD Reference = BorrowsAuthoredValue(*Function, ParamIndex) ? 0 : Flags & asTM_INOUTREF;
				if (Reference && (Flags & asTM_CONST)) Param = TEXT("const") + Param;
				switch (Reference)
				{
				case asTM_INREF: Param += TEXT("&in"); break;
				case asTM_OUTREF: Param += TEXT("&out"); break;
				case asTM_INOUTREF: Param += TEXT("&inout"); break;
				default: break;
				}
				if (Param != Params[ParamIndex]) { bMatches = false; break; }
			}
			if (!bMatches) continue;
			if (Match) return nullptr;
			Match = Function;
		}
		return Match;
	}

	class FNativeStringFamilyVmInvoker
	{
	public:
		FNativeStringFamilyVmInvoker(FAutomationTestBase& InTest, asIScriptModule& Module, const TCHAR* Declaration)
			: Test(InTest), SDK(*Module.GetEngine()), Owner(FAngelscriptEngine::TryGetByScriptEngine(&SDK))
		{
			Function = FindOriginalGlobal(Module, Declaration);
			if (!Test.TestNotNull(Declaration, Function) ||
				!Test.TestNotNull(TEXT("Find the owning Runtime SDK"), Owner)) return;
			FAngelscriptEngineScope Scope(*Owner);
			Context = SDK.CreateContext();
			if (Test.TestNotNull(TEXT("Create original VM context"), Context))
				bPrepared = Test.TestEqual(TEXT("Prepare original VM function"), Context->Prepare(Function), int32(asSUCCESS));
		}

		~FNativeStringFamilyVmInvoker()
		{
			if (Context)
			{
				FAngelscriptEngineScope Scope(*Owner);
				Context->Release();
			}
		}

		bool IsValid() const { return bPrepared && bArgumentsValid; }

		FNativeStringFamilyVmInvoker(const FNativeStringFamilyVmInvoker&) = delete;
		FNativeStringFamilyVmInvoker& operator=(const FNativeStringFamilyVmInvoker&) = delete;

		template<typename T> FNativeStringFamilyVmInvoker& AddArgStruct(T& Value)
		{
			SetArgument(Value, false);
			return *this;
		}
		template<typename T> FNativeStringFamilyVmInvoker& AddArgRef(T& Value)
		{
			SetArgument(Value, true);
			return *this;
		}

		bool Execute()
		{
			if (!IsValid() || !Test.TestEqual(TEXT("Supply every original SDK argument"), asUINT(NextArg), Function->GetParamCount())) return false;
			FAngelscriptEngineScope Scope(*Owner);
			const bool bComplete = Test.TestEqual(TEXT("Execute original SDK function"), Context->Execute(), int32(asEXECUTION_FINISHED));
			if (bComplete) Test.AddInfo(FString::Printf(TEXT("StringFamilyVmCall %s"), UTF8_TO_TCHAR(Function->GetName())));
			return bComplete;
		}

		template<typename T> T CallAndReturn(T Fallback)
		{
			static_assert(std::is_same_v<T, int32> || std::is_same_v<T, bool>);
			constexpr int32 TypeId = std::is_same_v<T, bool> ? asTYPEID_BOOL : asTYPEID_INT32;
			if (!IsValid() || !Test.TestEqual(TEXT("Original SDK scalar return"), Function->GetReturnTypeId(), TypeId) ||
				!Execute()) return Fallback;
			if constexpr (std::is_same_v<T, bool>) return Context->GetReturnByte() != 0;
			else return static_cast<int32>(Context->GetReturnDWord());
		}

		template<typename T> bool ExecuteAndExtractStruct(T& Result)
		{
			if (!IsValid() || !Test.TestEqual(TEXT("Original SDK return type"), FormatType(SDK, Function->GetReturnTypeId()),
				FString(TStringFunctionType<T>::Name)) || !Execute()) return false;
			const auto* Returned = static_cast<const T*>(Context->GetReturnObject());
			if (!Test.TestNotNull(TEXT("Original SDK returns a value"), Returned)) return false;
			Result = *Returned;
			return true;
		}

	private:
		template<typename T> void SetArgument(T& Value, bool bByReference)
		{
			if (!IsValid()) return;
			int32 TypeId = 0;
			asDWORD Flags = 0;
			const bool bParameterExists = Function->GetParam(NextArg, &TypeId, &Flags) >= 0;
			const bool bStorageReference = (Flags & asTM_INOUTREF) != 0;
			const bool bBorrowedValue = BorrowsAuthoredValue(*Function, NextArg);
			const bool bSourceReference = bStorageReference && !bBorrowedValue;
			bArgumentsValid = Test.TestTrue(TEXT("Match the original SDK argument type and reference mode"),
				bParameterExists && FormatType(SDK, TypeId) == TStringFunctionType<T>::Name &&
				bSourceReference == bByReference &&
				(!bBorrowedValue || ((Flags & asTM_INOUTREF) == asTM_INREF && (Flags & asTM_CONST))));
			if (!bArgumentsValid) return;
			FAngelscriptEngineScope Scope(*Owner);
			const int32 Status = bStorageReference ? Context->SetArgAddress(NextArg, &Value) : Context->SetArgObject(NextArg, &Value);
			bArgumentsValid = Test.TestEqual(TEXT("Store original SDK argument"), Status, int32(asSUCCESS));
			++NextArg;
		}

		FAutomationTestBase& Test;
		asIScriptEngine& SDK;
		FAngelscriptEngine* Owner;
		asIScriptFunction* Function = nullptr;
		asIScriptContext* Context = nullptr;
		int32 NextArg = 0;
		bool bPrepared = false;
		bool bArgumentsValid = true;
	};

	inline UFunction* FindOwnStringFamilyFunction(UClass* Class, const TCHAR* Name)
	{
		return Class->FindFunctionByName(FName(Name), EIncludeSuperFlag::ExcludeSuper);
	}

	class FNativeStringFamilyUFunctionInvoker
	{
	public:
		FNativeStringFamilyUFunctionInvoker(FAutomationTestBase& InTest, UObject* InActor, const TCHAR* Name)
			: Test(InTest), Actor(InActor), Function(FindOwnStringFamilyFunction(Actor->GetClass(), Name)), Parameters(Function)
		{
			if (!Test.TestNotNull(Name, Function)) return;
			for (TFieldIterator<FProperty> It(Function, EFieldIteratorFlags::ExcludeSuper); It; ++It)
				if (It->HasAnyPropertyFlags(CPF_Parm) && !It->HasAnyPropertyFlags(CPF_ReturnParm)) Inputs.Add(*It);
		}

		bool IsValid() const { return Function && Parameters.GetStructMemory() && bArgumentsValid; }

		template<typename T> void AddParam(const T& Value)
		{
			if (!IsValid()) return;
			using Property = typename TStringFunctionType<T>::Property;
			const auto* Param = Inputs.IsValidIndex(NextArg) ? CastField<Property>(Inputs[NextArg]) : nullptr;
			bArgumentsValid = Test.TestNotNull(TEXT("Match original reflected argument type"), Param);
			if (!bArgumentsValid) return;
			Param->SetPropertyValue_InContainer(Parameters.GetStructMemory(), Value);
			++NextArg;
		}

		bool Call()
		{
			if (!IsValid() || !Test.TestEqual(TEXT("Supply every original reflected argument"), NextArg, Inputs.Num())) return false;
			Actor->ProcessEvent(Function, Parameters.GetStructMemory());
			Test.AddInfo(TEXT("StringFamilyProcessEvent ") + Function->GetName());
			bCalled = true;
			return true;
		}

		template<typename T> T CallAndReturn(T Fallback = T())
		{
			if (!IsValid()) return Fallback;
			using Property = typename TStringFunctionType<T>::Property;
			const auto* Return = CastField<Property>(Function->GetReturnProperty());
			if (!Test.TestNotNull(TEXT("Match original reflected return type"), Return) || !Call()) return Fallback;
			return Return->GetPropertyValue_InContainer(Parameters.GetStructMemory());
		}

		template<typename T> bool ReadParamAfterCall(int32 Index, T& Value)
		{
			using Property = typename TStringFunctionType<T>::Property;
			const auto* Param = Inputs.IsValidIndex(Index) ? CastField<Property>(Inputs[Index]) : nullptr;
			if (!Test.TestNotNull(TEXT("Match original reflected out argument type"), Param) ||
				!Test.TestTrue(TEXT("Read actual reflected out argument"), bCalled && Param->HasAnyPropertyFlags(CPF_OutParm))) return false;
			Value = Param->GetPropertyValue_InContainer(Parameters.GetStructMemory());
			return true;
		}

	private:
		FAutomationTestBase& Test;
		UObject* Actor;
		UFunction* Function;
		FStructOnScope Parameters;
		TArray<FProperty*> Inputs;
		int32 NextArg = 0;
		bool bArgumentsValid = true;
		bool bCalled = false;
	};
}

#endif
