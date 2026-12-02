#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASStruct.h"
#include "ClassGenerator/AngelscriptClassGenerator.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"
#include "StartAngelscriptHeaders.h"
#include "angelscript.h"
#include "as_module.h"
#include "EndAngelscriptHeaders.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#define ASTEST_AS(Source) AngelscriptRuntimeStructuralStructReloadTests::NormalizeInlineASSource(TEXT(Source))
namespace AngelscriptRuntimeStructuralStructReloadTests
{
inline bool IsInlineASWhitespace(const TCHAR Character)
	{
		return Character == TEXT(' ') || Character == TEXT('\t') || Character == TEXT('\r');
	}

	inline bool IsInlineASWhitespaceOnlyLine(const FString& Line)
	{
		for (const TCHAR Character : Line)
		{
			if (!IsInlineASWhitespace(Character))
			{
				return false;
			}
		}

		return true;
	}

	inline int32 CountInlineASIndent(const FString& Line)
	{
		int32 Count = 0;
		for (const TCHAR Character : Line)
		{
			if (!IsInlineASWhitespace(Character))
			{
				break;
			}

			++Count;
		}

		return Count;
	}

	inline FString NormalizeInlineASSource(const TCHAR* Source)
	{
		if (Source == nullptr)
		{
			return FString();
		}

		FString Text(Source);
		Text.ReplaceInline(TEXT("\r\n"), TEXT("\n"));
		Text.ReplaceInline(TEXT("\r"), TEXT("\n"));

		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines, false);
		while (Lines.Num() > 0 && IsInlineASWhitespaceOnlyLine(Lines[0]))
		{
			Lines.RemoveAt(0, 1, EAllowShrinking::No);
		}
		while (Lines.Num() > 0 && IsInlineASWhitespaceOnlyLine(Lines.Last()))
		{
			Lines.Pop(EAllowShrinking::No);
		}

		int32 CommonIndent = MAX_int32;
		for (const FString& Line : Lines)
		{
			if (!IsInlineASWhitespaceOnlyLine(Line))
			{
				CommonIndent = FMath::Min(CommonIndent, CountInlineASIndent(Line));
			}
		}
		if (CommonIndent == MAX_int32)
		{
			CommonIndent = 0;
		}

		FString Result;
		for (int32 LineIndex = 0; LineIndex < Lines.Num(); ++LineIndex)
		{
			FString Line = Lines[LineIndex];
			if (!IsInlineASWhitespaceOnlyLine(Line) && CommonIndent > 0)
			{
				Line.RightChopInline(CommonIndent, EAllowShrinking::No);
			}

			if (LineIndex > 0)
			{
				Result += TEXT("\n");
			}
			Result += Line;
		}

		return Result;
	}

    struct FRuntimeStructFixture
    {
        FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/structural-structs") / Id);
        FAngelscriptRuntime Runtime;
        FOnAngelscriptStructReload UnavailableStructReload;
        FAngelscriptEngine& Context() const
        {
            auto* Context = FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine());
            check(Context); return *Context;
        }
        bool Write(const FString& Filename, const FString& Source)
        {
            return IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Source, *(Root / Filename));
        }
        bool Start()
        {
            FAngelscriptRuntimeStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASStructuralStruct_") + Id;
            Runtime.Start(Request); return Runtime.IsReady();
        }
        auto GetModule(const FString& Name) { return Context().GetModule(Name); }
        auto GetClass(const FString& Name) { return Context().GetClass(Name); }
        auto& GetOnStructReload()
        {
            auto* Context = FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine());
            return Context ? Context->GetOnStructReload() : UnavailableStructReload;
        }
        void DiscardModule(const TCHAR*) { Runtime.Stop(); }
    };
}
using namespace AngelscriptRuntimeStructuralStructReloadTests;

TEST_CLASS_WITH_FLAGS(StructuralStructReload, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:

	inline static const FName VersionChainModuleName = FName(TEXT("HotReloadStructVersionChain"));
	inline static const FString VersionChainFilename = FString(TEXT("HotReloadStructVersionChain.as"));
	inline static const FString VersionChainStructName = FString(TEXT("FHotReloadStructPayload"));

	inline static const FName PropertyRetargetModuleName = FName(TEXT("HotReloadStructPropertyRetarget"));
	inline static const FString PropertyRetargetFilename = FString(TEXT("HotReloadStructPropertyRetarget.as"));
	inline static const FString PropertyRetargetStructName = FString(TEXT("FHotReloadStructPropertyPayload"));
	inline static const FName PropertyRetargetOwnerClassName = FName(TEXT("UHotReloadStructPropertyOwner"));

	inline static const FName FunctionParameterModuleName = FName(TEXT("HotReloadStructFunctionParameter"));
	inline static const FString FunctionParameterFilename = FString(TEXT("HotReloadStructFunctionParameter.as"));
	inline static const FString FunctionParameterStructName = FString(TEXT("FHotReloadStructFunctionPayload"));
	inline static const FName FunctionParameterReceiverClassName = FName(TEXT("UHotReloadStructFunctionReceiver"));

	struct FStructReloadObservation
	{
		int32 StructReloadCount = 0;
		UScriptStruct* OldStructSeenDuringReload = nullptr;
		UScriptStruct* NewStructSeenDuringReload = nullptr;
	};

	static bool IsHandledReloadResult(const ECompileResult ReloadResult)
	{
		return ReloadResult == ECompileResult::FullyHandled || ReloadResult == ECompileResult::PartiallyHandled;
	}

	static asIScriptModule* FindScriptModule(FRuntimeStructFixture& Engine, const FName ModuleName)
	{
		const TSharedPtr<FAngelscriptModuleDesc> ModuleDesc = Engine.GetModule(ModuleName.ToString());
		return ModuleDesc.IsValid() ? ModuleDesc->ScriptModule : nullptr;
	}

	static UASStruct* FindScriptStruct(FRuntimeStructFixture& Engine, const FString& StructName)
	{
		const TSharedPtr<FAngelscriptClassDesc> StructDesc = Engine.GetClass(StructName);
		return StructDesc.IsValid() ? Cast<UASStruct>(StructDesc->Struct) : nullptr;
	}

	static bool CompileReload(
		FRuntimeStructFixture& Engine,
		const FName ModuleName,
		const FString& Filename,
		const FString& Source,
		ECompileResult& OutReloadResult)
	{
		if (!CompileModuleWithResult(&Engine, ECompileType::FullReload, ModuleName, Filename, Source, OutReloadResult))
		{
			return false;
		}

		return IsHandledReloadResult(OutReloadResult);
	}

	static UObject* CreateObjectForClass(FAutomationTestBase& Test, UClass* ObjectClass, const TCHAR* Context)
	{
		FNoDiscardAsserter LocalAssert(Test);
		if (!LocalAssert.IsNotNull(ObjectClass, Context))
		{
			return nullptr;
		}

		UObject* Object = NewObject<UObject>(GetTransientPackage(), ObjectClass);
		if (!LocalAssert.IsNotNull(Object, TEXT("HotReload struct test should create a UObject instance")))
		{
			return nullptr;
		}

		return Object;
	}


    // The retained executor also falls back to function name/index lookup.
    // Keep the original exact single-object/int probe shape without the dormant parser.
    static bool ExecuteIntGlobal(FAutomationTestBase& Test, FRuntimeStructFixture& Engine,
        FName ModuleName, const TCHAR* Declaration, UObject* ObjectArgument,
        int32 ExpectedResult, const TCHAR* Context)
    {
        FNoDiscardAsserter LocalAssert(Test);
        asIScriptModule* Module = FindScriptModule(Engine, ModuleName);
        if (!LocalAssert.IsNotNull(Module, TEXT("HotReload struct test should expose the script module"))) return false;
        const FString Signature(Declaration);
        int32 Open = INDEX_NONE, Close = INDEX_NONE;
        if (!LocalAssert.IsTrue(Signature.StartsWith(TEXT("int ")) && Signature.FindChar(TEXT('('), Open)
            && Signature.FindLastChar(TEXT(')'), Close) && Close == Signature.Len() - 1 && Open > 4,
            TEXT("Struct probe must use its original exact declaration"))) return false;
        const FString FunctionName = Signature.Mid(4, Open - 4);
        const FString ArgumentType = Signature.Mid(Open + 1, Close - Open - 1);
        asIScriptFunction* Function = Module->GetFunctionByName(TCHAR_TO_UTF8(*FunctionName));
        if (!Function)
            for (asUINT Index = 0; Index < Module->GetFunctionCount(); ++Index)
            {
                asIScriptFunction* Candidate = Module->GetFunctionByIndex(Index);
                if (Candidate && FunctionName.Equals(UTF8_TO_TCHAR(Candidate->GetName()))
                    && Candidate->GetParamCount() == 1 && Candidate->GetReturnTypeId() == asTYPEID_INT32)
                { Function = Candidate; break; }
            }
        if (!LocalAssert.IsNotNull(Function, TEXT("HotReload struct test should resolve the global entry function"))) return false;
        if (!LocalAssert.AreEqual(asUINT(1), Function->GetParamCount(), TEXT("Struct probe must take one object"))
            || !LocalAssert.AreEqual(int32(asTYPEID_INT32), Function->GetReturnTypeId(), TEXT("Struct probe must return int"))) return false;
        int ParameterType = 0;
        if (!LocalAssert.AreEqual(int32(asSUCCESS), Function->GetParam(0, &ParameterType), TEXT("Struct probe parameter must resolve"))) return false;
        asIScriptEngine* Sdk = Engine.Runtime.GetScriptEngine();
        asITypeInfo* ParameterInfo = Sdk->GetTypeInfoById(ParameterType);
        if (!LocalAssert.IsNotNull(ParameterInfo, TEXT("Struct probe must retain the original object type"))
            || !LocalAssert.AreEqual(ArgumentType, FString(UTF8_TO_TCHAR(ParameterInfo->GetName())), TEXT("Struct probe object type must match"))) return false;
        asIScriptContext* Execution = Sdk->RequestContext();
        if (!LocalAssert.IsNotNull(Execution, TEXT("Struct Runtime execution context must exist"))) return false;
        ON_SCOPE_EXIT { Sdk->ReturnContext(Execution); };
        FAngelscriptEngineScope Scope(Engine.Context());
        if (!LocalAssert.AreEqual(int32(asSUCCESS), Execution->Prepare(Function), TEXT("Struct probe must prepare"))
            || !LocalAssert.AreEqual(int32(asSUCCESS), Execution->SetArgObject(0, ObjectArgument), TEXT("Struct probe must receive the original object"))
            || !LocalAssert.AreEqual(int32(asEXECUTION_FINISHED), Execution->Execute(), TEXT("Struct probe must finish"))) return false;
        return LocalAssert.AreEqual(ExpectedResult, int32(Execution->GetReturnDWord()), Context);
    }

	static bool ValidateStructProperty(
		FAutomationTestBase& Test,
		UStruct* Owner,
		const TCHAR* PropertyName,
		UScriptStruct* ExpectedStruct,
		FStructProperty*& OutProperty,
		const TCHAR* Context)
	{
		FNoDiscardAsserter LocalAssert(Test);
		OutProperty = FindFProperty<FStructProperty>(Owner, PropertyName);
		if (!LocalAssert.IsNotNull(OutProperty, Context))
		{
			return false;
		}

		return LocalAssert.AreEqual(ExpectedStruct, OutProperty->Struct, Context);
	}

	static bool ValidateStructFunctionParameter(
		FAutomationTestBase& Test,
		UFunction* Function,
		const TCHAR* ParameterName,
		UScriptStruct* ExpectedStruct,
		const TCHAR* Context)
	{
		FStructProperty* ParameterProperty = FindFProperty<FStructProperty>(Function, ParameterName);
		FNoDiscardAsserter LocalAssert(Test);
		if (!LocalAssert.IsNotNull(ParameterProperty, Context))
		{
			return false;
		}

		return LocalAssert.AreEqual(ExpectedStruct, ParameterProperty->Struct, Context);
	}

    static UClass* FindGeneratedClass(FRuntimeStructFixture* Fixture, FName Name)
    { return Fixture->Runtime.FindScriptClass(Name.ToString()); }
    static bool CompileAnnotatedModuleFromMemory(FRuntimeStructFixture* Fixture, FName Name,
        const FString& Filename, const FString& Source)
    {
        return FPaths::GetBaseFilename(Filename) == Name.ToString() && Fixture->Write(Filename, Source) && Fixture->Start();
    }
    static bool CompileModuleWithResult(FRuntimeStructFixture* Fixture, ECompileType Type, FName Name,
        const FString& Filename, const FString& Source, ECompileResult& Result)
    {
        Result = ECompileResult::Error;
        if (Type != ECompileType::FullReload || FPaths::GetBaseFilename(Filename) != Name.ToString() || !Fixture->Write(Filename, Source)) return false;
        const auto Reload = Fixture->Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural);
        Result = Reload == EAngelscriptSourceReloadResult::Applied ? ECompileResult::FullyHandled
            : Reload == EAngelscriptSourceReloadResult::RequiresStructuralReload ? ECompileResult::ErrorNeedFullReload : ECompileResult::Error;
        return Result == ECompileResult::FullyHandled;
    }
public:
	TEST_METHOD(StructFullReloadReplacesScriptStructAndKeepsVersionChain)
	{
		FRuntimeStructFixture Engine;

		FStructReloadObservation Observation;
		FDelegateHandle StructReloadHandle;

		ON_SCOPE_EXIT
		{
			Engine.GetOnStructReload().Remove(StructReloadHandle);
			Engine.DiscardModule(*VersionChainModuleName.ToString());
		};

		const FString ReloadV1Source = ASTEST_AS(R"AS(
			USTRUCT()
			struct FHotReloadStructPayload
			{
				UPROPERTY()
				int Value = 1;
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, VersionChainModuleName, VersionChainFilename, ReloadV1Source),
			TEXT("Initial script struct version-chain compile should succeed")));

		UASStruct* StructBeforeReload = FindScriptStruct(Engine, VersionChainStructName);
		ASSERT_THAT(IsNotNull(StructBeforeReload, TEXT("Script struct should exist before full reload")));
		ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(StructBeforeReload, TEXT("Value")), TEXT("Script struct should expose Value before full reload")));
		ASSERT_THAT(IsNull(FindFProperty<FIntProperty>(StructBeforeReload, TEXT("Bonus")), TEXT("Script struct should not expose Bonus before full reload")));

		StructReloadHandle = Engine.GetOnStructReload().AddLambda(
			[&Observation](UScriptStruct* OldStruct, UScriptStruct* NewStruct)
			{
				++Observation.StructReloadCount;
				Observation.OldStructSeenDuringReload = OldStruct;
				Observation.NewStructSeenDuringReload = NewStruct;
			});

		const FString ReloadV2Source = ASTEST_AS(R"AS(
			USTRUCT()
			struct FHotReloadStructPayload
			{
				UPROPERTY()
				int Value = 1;

				UPROPERTY()
				int Bonus = 2;
			}
			)AS");

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileReload(Engine, VersionChainModuleName, VersionChainFilename, ReloadV2Source, ReloadResult),
			TEXT("Script struct full reload should compile and be handled")));

		UASStruct* StructAfterReload = FindScriptStruct(Engine, VersionChainStructName);
		ASSERT_THAT(IsNotNull(StructAfterReload, TEXT("Script struct should exist after full reload")));
		ASSERT_THAT(AreNotEqual(static_cast<UScriptStruct*>(StructBeforeReload), static_cast<UScriptStruct*>(StructAfterReload), TEXT("Full reload should replace the script struct object")));
		ASSERT_THAT(AreEqual(static_cast<UScriptStruct*>(StructAfterReload), StructBeforeReload->GetNewestVersion(), TEXT("Old struct should resolve to the reloaded struct as newest version")));
		ASSERT_THAT(AreEqual(static_cast<UScriptStruct*>(StructAfterReload), StructAfterReload->GetNewestVersion(), TEXT("Reloaded struct should resolve to itself as newest version")));
		ASSERT_THAT(IsNull(FindFProperty<FIntProperty>(StructBeforeReload, TEXT("Bonus")), TEXT("Old script struct should keep its original layout")));
		ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(StructAfterReload, TEXT("Value")), TEXT("Reloaded script struct should expose Value")));
		ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(StructAfterReload, TEXT("Bonus")), TEXT("Reloaded script struct should expose Bonus")));
		ASSERT_THAT(AreEqual(1, Observation.StructReloadCount, TEXT("Script struct full reload should broadcast struct reload exactly once")));
		ASSERT_THAT(AreEqual(static_cast<UScriptStruct*>(StructBeforeReload), Observation.OldStructSeenDuringReload, TEXT("Struct reload should expose the old struct")));
		ASSERT_THAT(AreEqual(static_cast<UScriptStruct*>(StructAfterReload), Observation.NewStructSeenDuringReload, TEXT("Struct reload should expose the new struct")));
        TestRunner->AddInfo(TEXT("Retained structural struct reload: StructFullReloadReplacesScriptStructAndKeepsVersionChain originalAssertions=15 originalScripts=2"));
	}

	TEST_METHOD(StructPropertyRetargetsToReloadedStruct)
	{
		FRuntimeStructFixture Engine;

		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*PropertyRetargetModuleName.ToString());
		};

		const FString ReloadV1Source = ASTEST_AS(R"AS(
			USTRUCT()
			struct FHotReloadStructPropertyPayload
			{
				UPROPERTY()
				int Value = 0;
			}

			UCLASS()
			class UHotReloadStructPropertyOwner : UObject
			{
				UPROPERTY()
				FHotReloadStructPropertyPayload Payload;

				UFUNCTION()
				int ConfigureAndRead()
				{
					Payload.Value = 12;
					return Payload.Value;
				}
			}

			int RunOwner(UHotReloadStructPropertyOwner Owner)
			{
				return Owner.ConfigureAndRead();
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, PropertyRetargetModuleName, PropertyRetargetFilename, ReloadV1Source),
			TEXT("Initial script struct property-retarget compile should succeed")));

		UASStruct* StructBeforeReload = FindScriptStruct(Engine, PropertyRetargetStructName);
		ASSERT_THAT(IsNotNull(StructBeforeReload, TEXT("Property payload struct should exist before full reload")));
		UClass* OwnerClassBeforeReload = FindGeneratedClass(&Engine, PropertyRetargetOwnerClassName);
		ASSERT_THAT(IsNotNull(OwnerClassBeforeReload, TEXT("Property owner class should exist before full reload")));

		FStructProperty* PayloadPropertyBeforeReload = nullptr;
		ASSERT_THAT(IsTrue(ValidateStructProperty(
			*TestRunner,
			OwnerClassBeforeReload,
			TEXT("Payload"),
			StructBeforeReload,
			PayloadPropertyBeforeReload,
			TEXT("Owner Payload property should point at the initial script struct"))));

		UObject* OwnerBeforeReload = CreateObjectForClass(*TestRunner, OwnerClassBeforeReload, TEXT("Property owner class should instantiate before reload"));
		ASSERT_THAT(IsNotNull(OwnerBeforeReload));
		ASSERT_THAT(IsTrue(ExecuteIntGlobal(
			*TestRunner,
			Engine,
			PropertyRetargetModuleName,
			TEXT("int RunOwner(UHotReloadStructPropertyOwner)"),
			OwnerBeforeReload,
			12,
			TEXT("Property owner V1 should execute against the initial script struct layout"))));

		const FString ReloadV2Source = ASTEST_AS(R"AS(
			USTRUCT()
			struct FHotReloadStructPropertyPayload
			{
				UPROPERTY()
				int Value = 0;

				UPROPERTY()
				int Bonus = 0;
			}

			UCLASS()
			class UHotReloadStructPropertyOwner : UObject
			{
				UPROPERTY()
				FHotReloadStructPropertyPayload Payload;

				UFUNCTION()
				int ConfigureAndRead()
				{
					Payload.Value = 20;
					Payload.Bonus = 22;
					return Payload.Value + Payload.Bonus;
				}
			}

			int RunOwner(UHotReloadStructPropertyOwner Owner)
			{
				return Owner.ConfigureAndRead();
			}
			)AS");

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileReload(Engine, PropertyRetargetModuleName, PropertyRetargetFilename, ReloadV2Source, ReloadResult),
			TEXT("Script struct property-retarget full reload should compile and be handled")));

		UASStruct* StructAfterReload = FindScriptStruct(Engine, PropertyRetargetStructName);
		ASSERT_THAT(IsNotNull(StructAfterReload, TEXT("Property payload struct should exist after full reload")));
		ASSERT_THAT(AreNotEqual(static_cast<UScriptStruct*>(StructBeforeReload), static_cast<UScriptStruct*>(StructAfterReload), TEXT("Property payload struct should be replaced by full reload")));
		ASSERT_THAT(IsNull(FindFProperty<FIntProperty>(StructBeforeReload, TEXT("Bonus")), TEXT("Old property payload struct should keep its original layout")));
		ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(StructAfterReload, TEXT("Bonus")), TEXT("Reloaded property payload struct should expose Bonus")));

		UClass* OwnerClassAfterReload = FindGeneratedClass(&Engine, PropertyRetargetOwnerClassName);
		ASSERT_THAT(IsNotNull(OwnerClassAfterReload, TEXT("Property owner class should exist after full reload")));
		ASSERT_THAT(AreNotEqual(OwnerClassBeforeReload, OwnerClassAfterReload, TEXT("Property owner class should be replaced by structural full reload")));

		FStructProperty* PayloadPropertyAfterReload = nullptr;
		ASSERT_THAT(IsTrue(ValidateStructProperty(
			*TestRunner,
			OwnerClassAfterReload,
			TEXT("Payload"),
			StructAfterReload,
			PayloadPropertyAfterReload,
			TEXT("Reloaded owner Payload property should point at the reloaded script struct"))));
		ASSERT_THAT(AreNotEqual(PayloadPropertyBeforeReload, PayloadPropertyAfterReload, TEXT("Full reload should publish a replacement owner Payload property")));
		ASSERT_THAT(AreEqual(static_cast<UScriptStruct*>(StructBeforeReload), PayloadPropertyBeforeReload->Struct, TEXT("Old owner Payload property should remain pointed at the old struct")));

		UObject* OwnerAfterReload = CreateObjectForClass(*TestRunner, OwnerClassAfterReload, TEXT("Property owner class should instantiate after reload"));
		ASSERT_THAT(IsNotNull(OwnerAfterReload));
		ASSERT_THAT(IsTrue(ExecuteIntGlobal(
			*TestRunner,
			Engine,
			PropertyRetargetModuleName,
			TEXT("int RunOwner(UHotReloadStructPropertyOwner)"),
			OwnerAfterReload,
			42,
			TEXT("Property owner V2 should execute against the reloaded script struct layout"))));
        TestRunner->AddInfo(TEXT("Retained structural struct reload: StructPropertyRetargetsToReloadedStruct originalAssertions=18 originalScripts=2"));
	}

	TEST_METHOD(StructUFunctionParameterExecutesAfterReload)
	{
		FRuntimeStructFixture Engine;

		FStructReloadObservation Observation;
		FDelegateHandle StructReloadHandle;

		ON_SCOPE_EXIT
		{
			Engine.GetOnStructReload().Remove(StructReloadHandle);
			Engine.DiscardModule(*FunctionParameterModuleName.ToString());
		};

		const FString ReloadV1Source = ASTEST_AS(R"AS(
			USTRUCT()
			struct FHotReloadStructFunctionPayload
			{
				UPROPERTY()
				int Value = 0;
			}

			UCLASS()
			class UHotReloadStructFunctionReceiver : UObject
			{
				UFUNCTION()
				int ConsumePayload(const FHotReloadStructFunctionPayload& Payload)
				{
					return Payload.Value;
				}
			}

			int RunPayload(UHotReloadStructFunctionReceiver Receiver)
			{
				FHotReloadStructFunctionPayload Payload;
				Payload.Value = 12;
				return Receiver.ConsumePayload(Payload);
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, FunctionParameterModuleName, FunctionParameterFilename, ReloadV1Source),
			TEXT("Initial script struct function-parameter compile should succeed")));

		UASStruct* StructBeforeReload = FindScriptStruct(Engine, FunctionParameterStructName);
		ASSERT_THAT(IsNotNull(StructBeforeReload, TEXT("Function payload struct should exist before full reload")));
		UClass* ReceiverClassBeforeReload = FindGeneratedClass(&Engine, FunctionParameterReceiverClassName);
		ASSERT_THAT(IsNotNull(ReceiverClassBeforeReload, TEXT("Function receiver class should exist before full reload")));
		UFunction* FunctionBeforeReload = ReceiverClassBeforeReload->FindFunctionByName(TEXT("ConsumePayload"));
		ASSERT_THAT(IsNotNull(FunctionBeforeReload, TEXT("Function receiver should expose ConsumePayload before reload")));
		ASSERT_THAT(IsTrue(ValidateStructFunctionParameter(
			*TestRunner,
			FunctionBeforeReload,
			TEXT("Payload"),
			StructBeforeReload,
			TEXT("ConsumePayload parameter should point at the initial script struct"))));

		UObject* ReceiverBeforeReload = CreateObjectForClass(*TestRunner, ReceiverClassBeforeReload, TEXT("Function receiver class should instantiate before reload"));
		ASSERT_THAT(IsNotNull(ReceiverBeforeReload));
		ASSERT_THAT(IsTrue(ExecuteIntGlobal(
			*TestRunner,
			Engine,
			FunctionParameterModuleName,
			TEXT("int RunPayload(UHotReloadStructFunctionReceiver)"),
			ReceiverBeforeReload,
			12,
			TEXT("Function parameter V1 should pass the initial script struct fields"))));

		StructReloadHandle = Engine.GetOnStructReload().AddLambda(
			[&Observation](UScriptStruct* OldStruct, UScriptStruct* NewStruct)
			{
				++Observation.StructReloadCount;
				Observation.OldStructSeenDuringReload = OldStruct;
				Observation.NewStructSeenDuringReload = NewStruct;
			});

		const FString ReloadV2Source = ASTEST_AS(R"AS(
			USTRUCT()
			struct FHotReloadStructFunctionPayload
			{
				UPROPERTY()
				int Value = 0;

				UPROPERTY()
				int Bonus = 0;
			}

			UCLASS()
			class UHotReloadStructFunctionReceiver : UObject
			{
				UFUNCTION()
				int ConsumePayload(const FHotReloadStructFunctionPayload& Payload)
				{
					return Payload.Value + Payload.Bonus;
				}
			}

			int RunPayload(UHotReloadStructFunctionReceiver Receiver)
			{
				FHotReloadStructFunctionPayload Payload;
				Payload.Value = 20;
				Payload.Bonus = 22;
				return Receiver.ConsumePayload(Payload);
			}
			)AS");

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileReload(Engine, FunctionParameterModuleName, FunctionParameterFilename, ReloadV2Source, ReloadResult),
			TEXT("Script struct function-parameter full reload should compile and be handled")));

		UASStruct* StructAfterReload = FindScriptStruct(Engine, FunctionParameterStructName);
		ASSERT_THAT(IsNotNull(StructAfterReload, TEXT("Function payload struct should exist after full reload")));
		ASSERT_THAT(AreNotEqual(static_cast<UScriptStruct*>(StructBeforeReload), static_cast<UScriptStruct*>(StructAfterReload), TEXT("Function payload struct should be replaced by full reload")));
		ASSERT_THAT(AreEqual(1, Observation.StructReloadCount, TEXT("Function payload full reload should broadcast struct reload exactly once")));
		ASSERT_THAT(AreEqual(static_cast<UScriptStruct*>(StructBeforeReload), Observation.OldStructSeenDuringReload, TEXT("Function payload struct reload should expose the old struct")));
		ASSERT_THAT(AreEqual(static_cast<UScriptStruct*>(StructAfterReload), Observation.NewStructSeenDuringReload, TEXT("Function payload struct reload should expose the new struct")));

		UClass* ReceiverClassAfterReload = FindGeneratedClass(&Engine, FunctionParameterReceiverClassName);
		ASSERT_THAT(IsNotNull(ReceiverClassAfterReload, TEXT("Function receiver class should exist after full reload")));
		UFunction* FunctionAfterReload = ReceiverClassAfterReload->FindFunctionByName(TEXT("ConsumePayload"));
		ASSERT_THAT(IsNotNull(FunctionAfterReload, TEXT("Function receiver should expose ConsumePayload after reload")));
		ASSERT_THAT(IsTrue(ValidateStructFunctionParameter(
			*TestRunner,
			FunctionAfterReload,
			TEXT("Payload"),
			StructAfterReload,
			TEXT("Reloaded ConsumePayload parameter should point at the reloaded script struct"))));

		UObject* ReceiverAfterReload = CreateObjectForClass(*TestRunner, ReceiverClassAfterReload, TEXT("Function receiver class should instantiate after reload"));
		ASSERT_THAT(IsNotNull(ReceiverAfterReload));
		ASSERT_THAT(IsTrue(ExecuteIntGlobal(
			*TestRunner,
			Engine,
			FunctionParameterModuleName,
			TEXT("int RunPayload(UHotReloadStructFunctionReceiver)"),
			ReceiverAfterReload,
			42,
			TEXT("Function parameter V2 should pass the reloaded script struct fields"))));
        TestRunner->AddInfo(TEXT("Retained structural struct reload: StructUFunctionParameterExecutesAfterReload originalAssertions=18 originalScripts=2"));
	}
};
#undef ASTEST_AS
#endif
