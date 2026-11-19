#include "RuntimePreprocessorTestUtils.h"
#include "Components/ActorTestSpawner.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"
#include "StartAngelscriptHeaders.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
	using namespace AngelscriptPreprocessorTestUtils;

	template<typename T> struct TStringFunctionType;
	template<> struct TStringFunctionType<FString> { using Property = FStrProperty; static constexpr auto Name = TEXT("FString"); };
	template<> struct TStringFunctionType<FName> { using Property = FNameProperty; static constexpr auto Name = TEXT("FName"); };
	template<> struct TStringFunctionType<FText> { using Property = FTextProperty; static constexpr auto Name = TEXT("FText"); };

	static FString FormatType(asIScriptEngine& Engine, int32 Id)
	{
		if (Id == asTYPEID_VOID) return TEXT("void");
		const auto* Type = Engine.GetTypeInfoById(Id);
		return Type && !(Id & asTYPEID_OBJHANDLE) ? FString(UTF8_TO_TCHAR(Type->GetName())) : FString();
	}

	static bool BorrowsAuthoredValue(const asIScriptFunction& Function, asUINT Index)
	{
		const auto& Borrows = static_cast<const asCScriptFunction&>(Function).sourceValueParameterBorrows;
		return Index < Borrows.GetLength() && Borrows[Index];
	}

	static asIScriptFunction* FindOriginalGlobal(asIScriptModule& Module, const TCHAR* Declaration)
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

	static UFunction* FindOwnStringFamilyFunction(UClass* Class, const TCHAR* Name)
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

TEST_CLASS_WITH_FLAGS(StringFunctionCoverage, "Angelscript.UnitTest.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(FunctionParametersValue)
	{
		using namespace AngelscriptPreprocessorTestUtils;
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;

		const FString Source = TEXT(R"AS(
		FString AcceptString(FString x)
		{
			return x + " World";
		}

		FName AcceptName(FName x)
		{
			return x;
		}

		FString AcceptText(FText x)
		{
			return x.ToString();
		}
		)AS");
		const FName ModuleName(TEXT("ASCovFStringFunc_ParamValue"));
		const bool bCompiled = Runtime.Compile(ModuleName, ModuleName.ToString() + TEXT(".as"), Source, Observation);
		asIScriptModule* Module = bCompiled ?
			Runtime.CompiledOwner->GetScriptEngine()->GetModule("ASCovFStringFunc_ParamValue") : nullptr;
		ASSERT_THAT(IsNotNull(Module, TEXT("FString function value-parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("FString AcceptString(FString)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("AcceptString should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FString InputString = TEXT("Hello");
			Invoker.AddArgStruct(InputString);
			FString Result;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			ASSERT_THAT(AreEqual(FString(TEXT("Hello World")), Result, TEXT("FString value parameter")));
		}
		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("FName AcceptName(FName)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("AcceptName should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FName InputName = TEXT("Test");
			Invoker.AddArgStruct(InputName);
			FName Result;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			ASSERT_THAT(AreEqual(FName(TEXT("Test")), Result, TEXT("FName value parameter")));
		}
		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("FString AcceptText(FText)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("AcceptText should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FText InputText = FText::FromString(TEXT("Text"));
			Invoker.AddArgStruct(InputText);
			FString Result;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			ASSERT_THAT(AreEqual(FString(TEXT("Text")), Result, TEXT("FText value parameter")));
		}
	}

	// -------------------------------------------------------------------------
	// Function parameters: &in (const reference).
	// -------------------------------------------------------------------------
	TEST_METHOD(FunctionParametersIn)
	{
		using namespace AngelscriptPreprocessorTestUtils;
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;

		const FString Source = TEXT(R"AS(
		FString AcceptStringIn(FString&in x)
		{
			return "Received: " + x;
		}

		FName AcceptNameIn(FName&in x)
		{
			return x;
		}

		FString AcceptTextIn(FText&in x)
		{
			return x.ToString();
		}
		)AS");
		const FName ModuleName(TEXT("ASCovFStringFunc_ParamIn"));
		const bool bCompiled = Runtime.Compile(ModuleName, ModuleName.ToString() + TEXT(".as"), Source, Observation);
		asIScriptModule* Module = bCompiled ?
			Runtime.CompiledOwner->GetScriptEngine()->GetModule("ASCovFStringFunc_ParamIn") : nullptr;
		ASSERT_THAT(IsNotNull(Module, TEXT("FString function &in-parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("FString AcceptStringIn(FString&in)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("AcceptStringIn should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FString InputString = TEXT("Test");
			Invoker.AddArgRef(InputString);
			FString Result;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			ASSERT_THAT(AreEqual(FString(TEXT("Received: Test")), Result, TEXT("FString &in parameter")));
		}
		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("FName AcceptNameIn(FName&in)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("AcceptNameIn should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FName InputName = TEXT("MyName");
			Invoker.AddArgRef(InputName);
			FName Result;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			ASSERT_THAT(AreEqual(FName(TEXT("MyName")), Result, TEXT("FName &in parameter")));
		}
		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("FString AcceptTextIn(FText&in)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("AcceptTextIn should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FText InputText = FText::FromString(TEXT("InputText"));
			Invoker.AddArgRef(InputText);
			FString Result;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			ASSERT_THAT(AreEqual(FString(TEXT("InputText")), Result, TEXT("FText &in parameter")));
		}
	}

	// -------------------------------------------------------------------------
	// Function parameters: &out (output parameter).
	// -------------------------------------------------------------------------
	TEST_METHOD(FunctionParametersOut)
	{
		using namespace AngelscriptPreprocessorTestUtils;
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;

		const FString Source = TEXT(R"AS(
		void WriteString(FString&out x)
		{
			x = "Output";
		}

		void WriteName(FName&out x)
		{
			x = n"OutputName";
		}

		void WriteText(FText&out x)
		{
			x = FText::FromString("OutputText");
		}

		void WriteMultiple(FString&out a, FString&out b)
		{
			a = "First";
			b = "Second";
		}
		)AS");
		const FName ModuleName(TEXT("ASCovFStringFunc_ParamOut"));
		const bool bCompiled = Runtime.Compile(ModuleName, ModuleName.ToString() + TEXT(".as"), Source, Observation);
		asIScriptModule* Module = bCompiled ?
			Runtime.CompiledOwner->GetScriptEngine()->GetModule("ASCovFStringFunc_ParamOut") : nullptr;
		ASSERT_THAT(IsNotNull(Module, TEXT("FString function &out-parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("void WriteString(FString&out)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("WriteString should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FString OutValue;
			Invoker.AddArgRef(OutValue);
			ASSERT_THAT(IsTrue(Invoker.Execute(), TEXT("WriteString should execute")));
			ASSERT_THAT(AreEqual(FString(TEXT("Output")), OutValue, TEXT("FString &out parameter")));
		}
		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("void WriteName(FName&out)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("WriteName should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FName OutValue;
			Invoker.AddArgRef(OutValue);
			ASSERT_THAT(IsTrue(Invoker.Execute(), TEXT("WriteName should execute")));
			ASSERT_THAT(AreEqual(FName(TEXT("OutputName")), OutValue, TEXT("FName &out parameter")));
		}
		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("void WriteText(FText&out)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("WriteText should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FText OutValue;
			Invoker.AddArgRef(OutValue);
			ASSERT_THAT(IsTrue(Invoker.Execute(), TEXT("WriteText should execute")));
			ASSERT_THAT(IsTrue(OutValue.EqualTo(FText::FromString(TEXT("OutputText"))), TEXT("FText &out parameter")));
		}
		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("void WriteMultiple(FString&out, FString&out)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("WriteMultiple should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FString OutA, OutB;
			Invoker.AddArgRef(OutA).AddArgRef(OutB);
			ASSERT_THAT(IsTrue(Invoker.Execute(), TEXT("WriteMultiple should execute")));
			ASSERT_THAT(AreEqual(FString(TEXT("First")), OutA, TEXT("multiple &out parameter A")));
			ASSERT_THAT(AreEqual(FString(TEXT("Second")), OutB, TEXT("multiple &out parameter B")));
		}
	}

	// -------------------------------------------------------------------------
	// Function parameters: &inout (read-write parameter).
	// -------------------------------------------------------------------------
	TEST_METHOD(FunctionParametersInOut)
	{
		using namespace AngelscriptPreprocessorTestUtils;
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;

		const FString Source = TEXT(R"AS(
		void AppendToString(FString&inout x)
		{
			x += " Appended";
		}

		void ReplaceName(FName&inout x)
		{
			if (x == n"OriginalName")
			{
				x = n"UpdatedName";
			}
		}

		void ReplaceText(FText&inout x)
		{
			if (x.ToString() == "OriginalText")
			{
				x = FText::FromString("UpdatedText");
			}
		}
		)AS");
		const FName ModuleName(TEXT("ASCovFStringFunc_ParamInOut"));
		const bool bCompiled = Runtime.Compile(ModuleName, ModuleName.ToString() + TEXT(".as"), Source, Observation);
		asIScriptModule* Module = bCompiled ?
			Runtime.CompiledOwner->GetScriptEngine()->GetModule("ASCovFStringFunc_ParamInOut") : nullptr;
		ASSERT_THAT(IsNotNull(Module, TEXT("FString function &inout-parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("void AppendToString(FString&inout)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("AppendToString should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FString Value = TEXT("Original");
			Invoker.AddArgRef(Value);
			ASSERT_THAT(IsTrue(Invoker.Execute(), TEXT("AppendToString should execute")));
			ASSERT_THAT(AreEqual(FString(TEXT("Original Appended")), Value, TEXT("FString &inout parameter modifies in place")));
		}
		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("void ReplaceName(FName&inout)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("ReplaceName should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FName Value(TEXT("OriginalName"));
			Invoker.AddArgRef(Value);
			ASSERT_THAT(IsTrue(Invoker.Execute(), TEXT("ReplaceName should execute")));
			ASSERT_THAT(AreEqual(FName(TEXT("UpdatedName")), Value, TEXT("FName &inout parameter modifies in place")));
		}
		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("void ReplaceText(FText&inout)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("ReplaceText should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FText Value = FText::FromString(TEXT("OriginalText"));
			Invoker.AddArgRef(Value);
			ASSERT_THAT(IsTrue(Invoker.Execute(), TEXT("ReplaceText should execute")));
			ASSERT_THAT(IsTrue(Value.EqualTo(FText::FromString(TEXT("UpdatedText"))), TEXT("FText &inout parameter modifies in place")));
		}
	}

	// -------------------------------------------------------------------------
	// Function return values.
	// -------------------------------------------------------------------------
	TEST_METHOD(FunctionReturnValues)
	{
		using namespace AngelscriptPreprocessorTestUtils;
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;

		const FString Source = TEXT(R"AS(
		FString ReturnString()
		{
			return "Hello World";
		}

		FName ReturnName()
		{
			return n"MyName";
		}

		FString ReturnEmpty()
		{
			return "";
		}

		FText ReturnText()
		{
			return FText::FromString("ReturnText");
		}
		)AS");
		const FName ModuleName(TEXT("ASCovFStringFunc_Return"));
		const bool bCompiled = Runtime.Compile(ModuleName, ModuleName.ToString() + TEXT(".as"), Source, Observation);
		asIScriptModule* Module = bCompiled ?
			Runtime.CompiledOwner->GetScriptEngine()->GetModule("ASCovFStringFunc_Return") : nullptr;
		ASSERT_THAT(IsNotNull(Module, TEXT("FString function return-value module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("FString ReturnString()"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("ReturnString should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FString Result;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			ASSERT_THAT(AreEqual(FString(TEXT("Hello World")), Result, TEXT("FString return value")));
		}
		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("FName ReturnName()"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("ReturnName should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FName Result;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			ASSERT_THAT(AreEqual(FName(TEXT("MyName")), Result, TEXT("FName return value")));
		}
		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("FString ReturnEmpty()"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("ReturnEmpty should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FString Result;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			ASSERT_THAT(AreEqual(FString(TEXT("")), Result, TEXT("FString return empty")));
		}
		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("FText ReturnText()"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("ReturnText should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FText Result;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			ASSERT_THAT(IsTrue(Result.EqualTo(FText::FromString(TEXT("ReturnText"))), TEXT("FText return value")));
		}
	}

	// -------------------------------------------------------------------------
	// Function default parameters.
	// -------------------------------------------------------------------------
	TEST_METHOD(FunctionDefaultParameters)
	{
		using namespace AngelscriptPreprocessorTestUtils;
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;

		const FString Source = TEXT(R"AS(
		FString ConcatWithDefault(FString a, FString b = " Default")
		{
			return a + b;
		}

		FString ConcatWithImplicitDefault(FString a)
		{
			return ConcatWithDefault(a);
		}

		FString GreetWithDefault(FString name = "World")
		{
			return "Hello " + name;
		}

		FString GreetWithImplicitDefault()
		{
			return GreetWithDefault();
		}

		FString TextWithDefault(FText text)
		{
			return text.ToString();
		}

		FString NameWithDefault(FName name = n"DefaultName")
		{
			return name.ToString();
		}

		FString NameWithImplicitDefault()
		{
			return NameWithDefault();
		}

		)AS");
		const FName ModuleName(TEXT("ASCovFStringFunc_Default"));
		const bool bCompiled = Runtime.Compile(ModuleName, ModuleName.ToString() + TEXT(".as"), Source, Observation);
		asIScriptModule* Module = bCompiled ?
			Runtime.CompiledOwner->GetScriptEngine()->GetModule("ASCovFStringFunc_Default") : nullptr;
		ASSERT_THAT(IsNotNull(Module, TEXT("FString function default-parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		// Call with all arguments
		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("FString ConcatWithDefault(FString, FString)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("ConcatWithDefault with explicit args should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FString Arg1 = TEXT("Test");
			FString Arg2 = TEXT(" Custom");
			Invoker.AddArgStruct(Arg1).AddArgStruct(Arg2);
			FString Result;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			ASSERT_THAT(AreEqual(FString(TEXT("Test Custom")), Result, TEXT("default parameter when explicitly provided")));
		}

		// Call with default (omit second argument)
		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("FString ConcatWithImplicitDefault(FString)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("ConcatWithImplicitDefault should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FString Arg1 = TEXT("Test");
			Invoker.AddArgStruct(Arg1);
			FString Result;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			ASSERT_THAT(AreEqual(FString(TEXT("Test Default")), Result, TEXT("default parameter used")));
		}

		// Call with default name
		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("FString GreetWithImplicitDefault()"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("GreetWithImplicitDefault should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FString Result;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			ASSERT_THAT(AreEqual(FString(TEXT("Hello World")), Result, TEXT("default parameter (no args)")));
		}

		// FText explicit default-like path
		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("FString TextWithDefault(FText)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("TextWithDefault should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FText TextValue = FText::FromString(TEXT("DefaultText"));
			Invoker.AddArgStruct(TextValue);
			FString Result;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			ASSERT_THAT(AreEqual(FString(TEXT("DefaultText")), Result, TEXT("FText explicit parameter mirrors default-value coverage path")));
		}

		// FName default
		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("FString NameWithImplicitDefault()"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("NameWithImplicitDefault should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FString Result;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			ASSERT_THAT(AreEqual(FString(TEXT("DefaultName")), Result, TEXT("FName default parameter used")));
		}

	}

	// -------------------------------------------------------------------------
	// Function overloading (FString vs FName).
	// -------------------------------------------------------------------------
	TEST_METHOD(FunctionOverloading)
	{
		using namespace AngelscriptPreprocessorTestUtils;
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;

		const FString Source = TEXT(R"AS(
		FString Process(FString x)
		{
			return "String: " + x;
		}

		FString Process(FName x)
		{
			return "Name: " + x.ToString();
		}

		FString Process(FText x)
		{
			return "Text: " + x.ToString();
		}

		FString CallProcessString()
		{
			return Process("Test");
		}

		FString CallProcessName()
		{
			return Process(n"Test");
		}

		FString CallProcessText()
		{
			return Process(FText::FromString("Test"));
		}
		)AS");
		const FName ModuleName(TEXT("ASCovFStringFunc_Overload"));
		const bool bCompiled = Runtime.Compile(ModuleName, ModuleName.ToString() + TEXT(".as"), Source, Observation);
		asIScriptModule* Module = bCompiled ?
			Runtime.CompiledOwner->GetScriptEngine()->GetModule("ASCovFStringFunc_Overload") : nullptr;
		ASSERT_THAT(IsNotNull(Module, TEXT("FString function overload module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("FString CallProcessString()"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("CallProcessString should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FString Result;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			ASSERT_THAT(AreEqual(FString(TEXT("String: Test")), Result, TEXT("overload resolves to FString version")));
		}
		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("FString CallProcessName()"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("CallProcessName should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FString Result;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			ASSERT_THAT(AreEqual(FString(TEXT("Name: Test")), Result, TEXT("overload resolves to FName version")));
		}
		{
			FNativeStringFamilyVmInvoker Invoker(*TestRunner, *Module, TEXT("FString CallProcessText()"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("CallProcessText should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FString Result;
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
			ASSERT_THAT(AreEqual(FString(TEXT("Text: Test")), Result, TEXT("overload resolves to FText version")));
		}
	}

	TEST_METHOD(UnsupportedFunctionSignatureBoundaries)
	{
		using namespace AngelscriptPreprocessorTestUtils;
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;


		const FString Source = TEXT(R"AS(
			FString TextDefaultLiteral(FText text = "DefaultText")
			{
				return text.ToString();
			}

			FString TextDefaultLiteralImplicit()
			{
				return TextDefaultLiteral();
			}
			)AS");
		const FName ModuleName(TEXT("ASCovFStringFunc_FTextLiteralDefault"));
		const bool bCompiled = Runtime.Compile(ModuleName, ModuleName.ToString() + TEXT(".as"), Source, Observation);
		ASSERT_THAT(IsFalse(bCompiled, TEXT("FText string-literal defaults should remain an unsupported boundary")));
		ASSERT_THAT(AreEqual(0, Observation.CompiledModuleCount));
		ASSERT_THAT(IsTrue(Observation.Diagnostics.ContainsByPredicate([](const FCompileDiagnosticObservation& Diagnostic)
		{
			return Diagnostic.bIsError && Diagnostic.Message.Contains(
				TEXT("ASCovFStringFunc_FTextLiteralDefault:1:44: incompatible declaration initializer"));
		}),
			TEXT("FText literal default rejection should identify the default argument")));
	}

	// -------------------------------------------------------------------------
	// UFUNCTION parameter and return values.
	// -------------------------------------------------------------------------
	TEST_METHOD(UFunctionParametersAndReturn)
	{
		using namespace AngelscriptPreprocessorTestUtils;
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;

		const FString Source = TEXT(R"AS(
			UCLASS()
			class ACoverageFStringFunctionActor : AActor
			{
				UFUNCTION()
				FString ConcatStrings(FString a, FString b)
				{
					return a + b;
				}

				UFUNCTION()
				FName GetName()
				{
					return n"ActorName";
				}

				UFUNCTION()
				FText EchoText(FText value)
				{
					return value;
				}

				UFUNCTION()
				FString DescribeReferences(const FString&in label, FName&in name, FText&in text)
				{
					return label + "|" + name.ToString() + "|" + text.ToString();
				}

				UFUNCTION()
				FString FormatTextResult()
				{
					return FText::Format(FText::FromString("{0}:{1}"), FText::FromString("Count"), 7).ToString();
				}

				UFUNCTION()
				FString DefaultString(FString value = "UFunctionDefaultString")
				{
					return value + "|Seen";
				}

				UFUNCTION()
				FString DefaultName(FName value = n"UFunctionDefaultName")
				{
					return value.ToString() + "|Seen";
				}

				UFUNCTION()
				void WriteOut(FString&out result)
				{
					result = "UFUNCTION Output";
				}

				UFUNCTION()
				void WriteNameAndText(FName&out outName, FText&out outText)
				{
					outName = n"UFunctionNameOut";
					outText = FText::FromString("UFunctionTextOut");
				}

				UFUNCTION()
				void MutateAll(FString&inout label, FName&inout name, FText&inout text)
				{
					label += "|Mutated";
					name = FName(name.ToString() + "Mutated");
					text = FText::FromString(text.ToString() + "Mutated");
				}
			}
			)AS");
		const FName ModuleName(TEXT("ASCoverageFStringFunction_UFUNCTION"));
		const bool bCompiled = Runtime.Compile(ModuleName, ModuleName.ToString() + TEXT(".as"), Source, Observation);
		UClass* ScriptClass = bCompiled ? Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageFStringFunctionActor")) : nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FString-function UFUNCTION actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FString-function UFUNCTION actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(Owner));
		{
			FAngelscriptEngineScope Scope(*Owner, Actor);
			if (!Actor->HasActorBegunPlay()) Actor->DispatchBeginPlay();
		}
		ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));

		UFunction* DescribeFunction = FindOwnStringFamilyFunction(ScriptClass, TEXT("DescribeReferences"));
		ASSERT_THAT(IsNotNull(DescribeFunction, TEXT("DescribeReferences UFUNCTION should be generated")));
		if (DescribeFunction == nullptr)
		{
			return;
		}

		UFunction* ConcatFunction = FindOwnStringFamilyFunction(ScriptClass, TEXT("ConcatStrings"));
		UFunction* GetNameFunction = FindOwnStringFamilyFunction(ScriptClass, TEXT("GetName"));
		UFunction* EchoTextFunction = FindOwnStringFamilyFunction(ScriptClass, TEXT("EchoText"));
		ASSERT_THAT(IsNotNull(ConcatFunction, TEXT("ConcatStrings UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(GetNameFunction, TEXT("GetName UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(EchoTextFunction, TEXT("EchoText UFUNCTION should be generated")));
		if (ConcatFunction == nullptr || GetNameFunction == nullptr || EchoTextFunction == nullptr)
		{
			return;
		}

		const FProperty* ConcatAParam = FindFProperty<FProperty>(ConcatFunction, TEXT("a"));
		const FProperty* ConcatBParam = FindFProperty<FProperty>(ConcatFunction, TEXT("b"));
		const FProperty* ConcatReturnParam = ConcatFunction->GetReturnProperty();
		const FProperty* GetNameReturnParam = GetNameFunction->GetReturnProperty();
		const FProperty* EchoTextValueParam = FindFProperty<FProperty>(EchoTextFunction, TEXT("value"));
		const FProperty* EchoTextReturnParam = EchoTextFunction->GetReturnProperty();
		ASSERT_THAT(IsNotNull(CastField<FStrProperty>(ConcatAParam), TEXT("ConcatStrings FString parameter a should reflect as FStrProperty")));
		ASSERT_THAT(IsNotNull(CastField<FStrProperty>(ConcatBParam), TEXT("ConcatStrings FString parameter b should reflect as FStrProperty")));
		ASSERT_THAT(IsNotNull(CastField<FStrProperty>(ConcatReturnParam), TEXT("ConcatStrings FString return should reflect as FStrProperty")));
		ASSERT_THAT(IsNotNull(CastField<FNameProperty>(GetNameReturnParam), TEXT("GetName FName return should reflect as FNameProperty")));
		ASSERT_THAT(IsNotNull(CastField<FTextProperty>(EchoTextValueParam), TEXT("EchoText FText parameter should reflect as FTextProperty")));
		ASSERT_THAT(IsNotNull(CastField<FTextProperty>(EchoTextReturnParam), TEXT("EchoText FText return should reflect as FTextProperty")));
		if (ConcatAParam == nullptr || ConcatBParam == nullptr || ConcatReturnParam == nullptr || GetNameReturnParam == nullptr
			|| EchoTextValueParam == nullptr || EchoTextReturnParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ConcatReturnParam->HasAnyPropertyFlags(CPF_ReturnParm), TEXT("ConcatStrings FString return should carry CPF_ReturnParm")));
		ASSERT_THAT(IsTrue(GetNameReturnParam->HasAnyPropertyFlags(CPF_ReturnParm), TEXT("GetName FName return should carry CPF_ReturnParm")));
		ASSERT_THAT(IsTrue(EchoTextReturnParam->HasAnyPropertyFlags(CPF_ReturnParm), TEXT("EchoText FText return should carry CPF_ReturnParm")));

		const FProperty* LabelParam = FindFProperty<FProperty>(DescribeFunction, TEXT("label"));
		const FProperty* NameParam = FindFProperty<FProperty>(DescribeFunction, TEXT("name"));
		const FProperty* TextParam = FindFProperty<FProperty>(DescribeFunction, TEXT("text"));
		ASSERT_THAT(IsNotNull(LabelParam, TEXT("DescribeReferences label parameter should exist")));
		ASSERT_THAT(IsNotNull(NameParam, TEXT("DescribeReferences name parameter should exist")));
		ASSERT_THAT(IsNotNull(TextParam, TEXT("DescribeReferences text parameter should exist")));
		if (LabelParam == nullptr || NameParam == nullptr || TextParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(LabelParam->HasAnyPropertyFlags(CPF_ConstParm), TEXT("const FString&in UFUNCTION parameter should carry CPF_ConstParm")));
		ASSERT_THAT(IsTrue(LabelParam->HasAnyPropertyFlags(CPF_OutParm), TEXT("const FString&in UFUNCTION parameter should carry CPF_OutParm reference metadata")));
		ASSERT_THAT(IsTrue(NameParam->HasAnyPropertyFlags(CPF_OutParm), TEXT("FName&in UFUNCTION parameter should carry CPF_OutParm reference metadata")));
		ASSERT_THAT(IsTrue(TextParam->HasAnyPropertyFlags(CPF_OutParm), TEXT("FText&in UFUNCTION parameter should carry CPF_OutParm reference metadata")));

		UFunction* WriteOutFunction = FindOwnStringFamilyFunction(ScriptClass, TEXT("WriteOut"));
		UFunction* WriteNameAndTextFunction = FindOwnStringFamilyFunction(ScriptClass, TEXT("WriteNameAndText"));
		UFunction* MutateAllFunction = FindOwnStringFamilyFunction(ScriptClass, TEXT("MutateAll"));
		ASSERT_THAT(IsNotNull(WriteOutFunction, TEXT("WriteOut UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(WriteNameAndTextFunction, TEXT("WriteNameAndText UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(MutateAllFunction, TEXT("MutateAll UFUNCTION should be generated")));
		if (WriteOutFunction == nullptr || WriteNameAndTextFunction == nullptr || MutateAllFunction == nullptr)
		{
			return;
		}

		const FProperty* WriteOutResultParam = FindFProperty<FProperty>(WriteOutFunction, TEXT("result"));
		const FProperty* WriteNameOutParam = FindFProperty<FProperty>(WriteNameAndTextFunction, TEXT("outName"));
		const FProperty* WriteTextOutParam = FindFProperty<FProperty>(WriteNameAndTextFunction, TEXT("outText"));
		const FProperty* MutateLabelParam = FindFProperty<FProperty>(MutateAllFunction, TEXT("label"));
		const FProperty* MutateNameParam = FindFProperty<FProperty>(MutateAllFunction, TEXT("name"));
		const FProperty* MutateTextParam = FindFProperty<FProperty>(MutateAllFunction, TEXT("text"));
		ASSERT_THAT(IsNotNull(CastField<FStrProperty>(WriteOutResultParam), TEXT("FString &out UFUNCTION parameter should reflect as FStrProperty")));
		ASSERT_THAT(IsNotNull(CastField<FNameProperty>(WriteNameOutParam), TEXT("FName &out UFUNCTION parameter should reflect as FNameProperty")));
		ASSERT_THAT(IsNotNull(CastField<FTextProperty>(WriteTextOutParam), TEXT("FText &out UFUNCTION parameter should reflect as FTextProperty")));
		ASSERT_THAT(IsNotNull(CastField<FStrProperty>(MutateLabelParam), TEXT("FString &inout UFUNCTION parameter should reflect as FStrProperty")));
		ASSERT_THAT(IsNotNull(CastField<FNameProperty>(MutateNameParam), TEXT("FName &inout UFUNCTION parameter should reflect as FNameProperty")));
		ASSERT_THAT(IsNotNull(CastField<FTextProperty>(MutateTextParam), TEXT("FText &inout UFUNCTION parameter should reflect as FTextProperty")));
		if (WriteOutResultParam == nullptr || WriteNameOutParam == nullptr || WriteTextOutParam == nullptr
			|| MutateLabelParam == nullptr || MutateNameParam == nullptr || MutateTextParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(WriteOutResultParam->HasAnyPropertyFlags(CPF_OutParm), TEXT("FString &out UFUNCTION parameter should carry CPF_OutParm")));
		ASSERT_THAT(IsTrue(WriteNameOutParam->HasAnyPropertyFlags(CPF_OutParm), TEXT("FName &out UFUNCTION parameter should carry CPF_OutParm")));
		ASSERT_THAT(IsTrue(WriteTextOutParam->HasAnyPropertyFlags(CPF_OutParm), TEXT("FText &out UFUNCTION parameter should carry CPF_OutParm")));
		ASSERT_THAT(IsTrue(MutateLabelParam->HasAnyPropertyFlags(CPF_OutParm), TEXT("FString &inout UFUNCTION parameter should carry CPF_OutParm")));
		ASSERT_THAT(IsTrue(MutateNameParam->HasAnyPropertyFlags(CPF_OutParm), TEXT("FName &inout UFUNCTION parameter should carry CPF_OutParm")));
		ASSERT_THAT(IsTrue(MutateTextParam->HasAnyPropertyFlags(CPF_OutParm), TEXT("FText &inout UFUNCTION parameter should carry CPF_OutParm")));

		UFunction* DefaultStringFunction = FindOwnStringFamilyFunction(ScriptClass, TEXT("DefaultString"));
		UFunction* DefaultNameFunction = FindOwnStringFamilyFunction(ScriptClass, TEXT("DefaultName"));
		ASSERT_THAT(IsNotNull(DefaultStringFunction, TEXT("DefaultString UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(DefaultNameFunction, TEXT("DefaultName UFUNCTION should be generated")));
		if (DefaultStringFunction == nullptr || DefaultNameFunction == nullptr)
		{
			return;
		}

		const FProperty* DefaultStringValueParam = FindFProperty<FProperty>(DefaultStringFunction, TEXT("value"));
		const FProperty* DefaultNameValueParam = FindFProperty<FProperty>(DefaultNameFunction, TEXT("value"));
		ASSERT_THAT(IsNotNull(CastField<FStrProperty>(DefaultStringValueParam), TEXT("DefaultString FString default parameter should reflect as FStrProperty")));
		ASSERT_THAT(IsNotNull(CastField<FNameProperty>(DefaultNameValueParam), TEXT("DefaultName FName default parameter should reflect as FNameProperty")));
		if (DefaultStringValueParam == nullptr || DefaultNameValueParam == nullptr)
		{
			return;
		}

		// UFUNCTION with FString parameters and return
		{
			FNativeStringFamilyUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("ConcatStrings"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("ConcatStrings UFUNCTION should resolve")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddParam(FString(TEXT("Hello")));
			Invoker.AddParam(FString(TEXT(" World")));
			const FString Result = Invoker.CallAndReturn<FString>();
			ASSERT_THAT(AreEqual(FString(TEXT("Hello World")), Result, TEXT("UFUNCTION FString parameters and return")));
		}

		// UFUNCTION with FName return
		{
			FNativeStringFamilyUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("GetName"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("GetName UFUNCTION should resolve")));
			if (!Invoker.IsValid())
			{
				return;
			}
			const FName Result = Invoker.CallAndReturn<FName>();
			ASSERT_THAT(AreEqual(FName(TEXT("ActorName")), Result, TEXT("UFUNCTION FName return")));
		}

		// UFUNCTION with FText parameter and return
		{
			FNativeStringFamilyUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("EchoText"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("EchoText UFUNCTION should resolve")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddParam(FText::FromString(TEXT("EchoedText")));
			const FText Result = Invoker.CallAndReturn<FText>(FText::GetEmpty());
			ASSERT_THAT(IsTrue(Result.EqualTo(FText::FromString(TEXT("EchoedText"))), TEXT("UFUNCTION FText parameter and return")));
		}

		// UFUNCTION with string-family const-reference parameters
		{
			FNativeStringFamilyUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("DescribeReferences"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("DescribeReferences UFUNCTION should resolve")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddParam(FString(TEXT("Label")));
			Invoker.AddParam(FName(TEXT("NameValue")));
			Invoker.AddParam(FText::FromString(TEXT("TextValue")));
			const FString Result = Invoker.CallAndReturn<FString>();
			ASSERT_THAT(AreEqual(FString(TEXT("Label|NameValue|TextValue")), Result, TEXT("UFUNCTION string-family const-reference parameters")));
		}

		// UFUNCTION with FText formatting return
		{
			FNativeStringFamilyUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("FormatTextResult"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("FormatTextResult UFUNCTION should resolve")));
			if (!Invoker.IsValid())
			{
				return;
			}
			const FString Result = Invoker.CallAndReturn<FString>();
			ASSERT_THAT(AreEqual(FString(TEXT("Count:7")), Result, TEXT("UFUNCTION FText format result should round-trip")));
		}

		// UFUNCTION with string-family default parameters populated through reflection
		{
			FNativeStringFamilyUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("DefaultString"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("DefaultString UFUNCTION should resolve")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddParam(FString(TEXT("ExplicitString")));
			const FString Result = Invoker.CallAndReturn<FString>();
			ASSERT_THAT(AreEqual(FString(TEXT("ExplicitString|Seen")), Result, TEXT("UFUNCTION FString default-parameter signature should execute when populated explicitly")));
		}
		{
			FNativeStringFamilyUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("DefaultName"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("DefaultName UFUNCTION should resolve")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddParam(FName(TEXT("ExplicitName")));
			const FString Result = Invoker.CallAndReturn<FString>();
			ASSERT_THAT(AreEqual(FString(TEXT("ExplicitName|Seen")), Result, TEXT("UFUNCTION FName default-parameter signature should execute when populated explicitly")));
		}

		// UFUNCTION with &out parameter
		{
			FNativeStringFamilyUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("WriteOut"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("WriteOut UFUNCTION should resolve")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FString OutValue;
			Invoker.AddParam(FString());
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("WriteOut UFUNCTION should execute")));
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall(0, OutValue), TEXT("WriteOut should expose FString out value after call")));
			ASSERT_THAT(AreEqual(FString(TEXT("UFUNCTION Output")), OutValue, TEXT("UFUNCTION FString &out parameter")));
		}

		// UFUNCTION with FName/FText &out parameters
		{
			FNativeStringFamilyUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("WriteNameAndText"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("WriteNameAndText UFUNCTION should resolve")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FName OutName;
			FText OutText;
			Invoker.AddParam(FName());
			Invoker.AddParam(FText::GetEmpty());
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("WriteNameAndText UFUNCTION should execute")));
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall(0, OutName), TEXT("WriteNameAndText should expose FName out value after call")));
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall(1, OutText), TEXT("WriteNameAndText should expose FText out value after call")));
			ASSERT_THAT(AreEqual(FName(TEXT("UFunctionNameOut")), OutName, TEXT("UFUNCTION FName &out parameter")));
			ASSERT_THAT(AreEqual(FString(TEXT("UFunctionTextOut")), OutText.ToString(), TEXT("UFUNCTION FText &out parameter")));
		}

		// UFUNCTION with string-family &inout parameters
		{
			FNativeStringFamilyUFunctionInvoker Invoker(*TestRunner, Actor, TEXT("MutateAll"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("MutateAll UFUNCTION should resolve")));
			if (!Invoker.IsValid())
			{
				return;
			}
			FString Label = TEXT("Label");
			FName Name(TEXT("Name"));
			FText Text = FText::FromString(TEXT("Text"));
			Invoker.AddParam(Label);
			Invoker.AddParam(Name);
			Invoker.AddParam(Text);
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("MutateAll UFUNCTION should execute")));
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall(0, Label), TEXT("MutateAll should expose FString inout value after call")));
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall(1, Name), TEXT("MutateAll should expose FName inout value after call")));
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall(2, Text), TEXT("MutateAll should expose FText inout value after call")));
			ASSERT_THAT(AreEqual(FString(TEXT("Label|Mutated")), Label, TEXT("UFUNCTION FString &inout parameter")));
			ASSERT_THAT(AreEqual(FName(TEXT("NameMutated")), Name, TEXT("UFUNCTION FName &inout parameter")));
			ASSERT_THAT(AreEqual(FString(TEXT("TextMutated")), Text.ToString(), TEXT("UFUNCTION FText &inout parameter")));
		}
	}
};

#endif
