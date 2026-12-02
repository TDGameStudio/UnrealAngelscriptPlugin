// Migrated from Legacy/FunctionLibraries/AngelscriptFunctionLibrarySignatureTests.cpp (all 5 methods).
#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptType.h"
#include "Binds/Helper_FunctionSignature.h"
#include "FunctionLibraries/AngelscriptFrameTimeMixinLibrary.h"
#include "FunctionLibraries/AngelscriptMathLibrary.h"
#include "FunctionLibraries/SubsystemLibrary.h"
#include "FunctionLibraries/WidgetBlueprintStatics.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"

#include "StartAngelscriptHeaders.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace RuntimeFunctionLibrarySignatureTestsPrivate
{
static void CDECL NoOpGeneric(asIScriptGeneric*) {}

struct FSignatureRuntime
{
	FAngelscriptRuntime Runtime;
	bool bReady = false;

	explicit FSignatureRuntime(FAutomationTestBase& Test)
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/funclib-sig-tests") / Id);
		if (!IFileManager::Get().MakeDirectory(*Root, true)
			|| !FFileHelper::SaveStringToFile(TEXT("int FuncLibSigSeed() { return 1; }\n"), *(Root / TEXT("FuncLibSigSeed.as"))))
		{
			Test.AddError(TEXT("Failed to create seed script for FunctionLibrary signature tests."));
			return;
		}
		FAngelscriptRuntimeStartupRequest Request{ true, true };
		Request.SourceRoots.Add(Root);
		Request.ScriptPackageName = TEXT("/Script/AngelscriptFuncLibSig_") + Id;
		Runtime.Start(Request);
		bReady = Runtime.IsReady();
		if (!bReady)
		{
			Test.AddError(FString::Printf(TEXT("FunctionLibrary signature seed runtime failed: %s"), *Runtime.GetDiagnostic()));
		}
	}

	FAngelscriptEngine* GetRuntimeEngine() const
	{
		return (bReady && Runtime.GetScriptEngine())
			? FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine())
			: nullptr;
	}
};

struct FSubsystemGetterExpectation
{
	const TCHAR* FunctionName;
	const TCHAR* ExpectedNamespace;
	bool bExpectHiddenWorldContext = false;
	int32 ExpectedHiddenArgumentIndex = -1;
	bool bExpectWorldContextTrait = false;
	const TCHAR* RequiredDeclarationFragment = nullptr;
};

struct FMathHelperExpectation
{
	const TCHAR* FunctionName;
	const TCHAR* ExpectedScriptName;
	const TCHAR* ExpectedNamespace;
};

struct FProductionScriptMixinExpectation
{
	UClass* FunctionLibraryClass = nullptr;
	const TCHAR* FunctionName = nullptr;
	const TCHAR* ExpectedClassName = nullptr;
	int32 ExpectedPublicArgumentCount = 0;
	const TCHAR* RequiredDeclarationFragment = nullptr;
	const TCHAR* ForbiddenDeclarationFragment = nullptr;
	bool bExpectConstMethod = false;
};

static TSharedPtr<FAngelscriptType> ResolveHostTypeFromFirstParameter(UFunction* Function)
{
	for (TFieldIterator<FProperty> It(Function); It && (It->PropertyFlags & CPF_Parm); ++It)
	{
		FProperty* Property = *It;
		if (Property->HasAnyPropertyFlags(CPF_ReturnParm)) continue;
		if (const FObjectPropertyBase* ObjProp = CastField<FObjectPropertyBase>(Property))
			return FAngelscriptType::GetByClass(ObjProp->PropertyClass);
		if (const FStructProperty* StructProp = CastField<FStructProperty>(Property))
			return FAngelscriptTypeUsage::FromStruct(StructProp->Struct).Type;
		return FAngelscriptTypeUsage::FromProperty(Property).Type;
	}
	return nullptr;
}

static asCScriptFunction* FindBoundGlobalFunction(asIScriptEngine* SE, const FString& Namespace, const FString& Name)
{
	if (!SE) return nullptr;
	const FTCHARToUTF8 NsUtf8(*Namespace);
	const FTCHARToUTF8 NameUtf8(*Name);
	for (asUINT i = 0, Count = SE->GetGlobalFunctionCount(); i < Count; ++i)
	{
		asIScriptFunction* Fn = SE->GetGlobalFunctionByIndex(i);
		if (Fn && FCStringAnsi::Strcmp(Fn->GetNamespace(), NsUtf8.Get()) == 0
			&& FCStringAnsi::Strcmp(Fn->GetName(), NameUtf8.Get()) == 0)
		{
			return static_cast<asCScriptFunction*>(Fn);
		}
	}
	return nullptr;
}

TEST_CLASS_WITH_FLAGS(FunctionLibrarySignature, "Angelscript.UnitTest.Bindings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(SubsystemGetterMetadata)
	{
		FSignatureRuntime Seed(*TestRunner);
		FAngelscriptEngine* Engine = Seed.GetRuntimeEngine();
		ASSERT_THAT(IsNotNull(Engine));
		if (!Engine) return;
		FAngelscriptEngineScope Scope(*Engine);

		TSharedPtr<FAngelscriptType> HostType = FAngelscriptType::GetByClass(USubsystemLibrary::StaticClass());
		ASSERT_THAT(IsTrue(HostType.IsValid()));

		const TArray<FSubsystemGetterExpectation> Expectations = {
			{ TEXT("GetEngineSubsystem"), TEXT("USubsystemLibrary"), false, -1, false, TEXT("GetEngineSubsystem") },
			{ TEXT("GetGameInstanceSubsystem"), TEXT("USubsystemLibrary"), true, 0, true, nullptr },
			{ TEXT("GetLocalPlayerSubsystem"), TEXT("USubsystemLibrary"), true, 0, true, nullptr },
			{ TEXT("GetWorldSubsystem"), TEXT("USubsystemLibrary"), true, 0, true, nullptr },
			{ TEXT("GetLocalPlayerSubsystemFromPlayerController"), TEXT("USubsystemLibrary"), false, -1, false, nullptr },
			{ TEXT("GetLocalPlayerSubsystemFromLocalPlayer"), TEXT("USubsystemLibrary"), false, -1, false, TEXT("LocalPlayer") },
		};

		for (const FSubsystemGetterExpectation& Exp : Expectations)
		{
			UFunction* Function = USubsystemLibrary::StaticClass()->FindFunctionByName(Exp.FunctionName);
			ASSERT_THAT(IsNotNull(Function));
			if (!Function) continue;

			FAngelscriptFunctionSignature Signature(HostType.ToSharedRef(), Function);
			asCScriptFunction* ScriptFn = FindBoundGlobalFunction(Engine->GetScriptEngine(), Exp.ExpectedNamespace, Exp.FunctionName);
			ASSERT_THAT(IsNotNull(ScriptFn));
			if (!ScriptFn) continue;

			ASSERT_THAT(AreEqual(FString(Exp.ExpectedNamespace), Signature.ClassName));
			ASSERT_THAT(IsTrue(Signature.bStaticInScript));
			ASSERT_THAT(IsTrue(Signature.Declaration.Contains(TEXT("no_discard"))));
			if (Exp.RequiredDeclarationFragment)
			{
				ASSERT_THAT(IsTrue(Signature.Declaration.Contains(Exp.RequiredDeclarationFragment)));
			}
			ASSERT_THAT(AreEqual(Exp.bExpectHiddenWorldContext ? Exp.ExpectedHiddenArgumentIndex : -1,
				static_cast<int32>(Signature.WorldContextArgument)));
		}
	}

	TEST_METHOD(SubsystemHelperNamespaceBinds)
	{
		FSignatureRuntime Seed(*TestRunner);
		FAngelscriptEngine* Engine = Seed.GetRuntimeEngine();
		ASSERT_THAT(IsNotNull(Engine));
		if (!Engine) return;
		FAngelscriptEngineScope Scope(*Engine);
		asIScriptEngine* ScriptEngine = Engine->GetScriptEngine();
		ASSERT_THAT(IsNotNull(ScriptEngine));

		const TArray<const ANSICHAR*> ExpectedNames = {
			"GetEngineSubsystem",
			"GetGameInstanceSubsystem",
			"GetLocalPlayerSubsystem",
			"GetWorldSubsystem",
			"GetLocalPlayerSubsystemFromLocalPlayer",
			"GetLocalPlayerSubsystemFromPlayerController"
		};

		for (const ANSICHAR* ExpectedName : ExpectedNames)
		{
			bool bFound = false;
			for (asUINT i = 0, Count = ScriptEngine->GetGlobalFunctionCount(); i < Count; ++i)
			{
				asIScriptFunction* Fn = ScriptEngine->GetGlobalFunctionByIndex(i);
				if (Fn && FCStringAnsi::Strcmp(Fn->GetNamespace(), "USubsystemLibrary") == 0
					&& FCStringAnsi::Strcmp(Fn->GetName(), ExpectedName) == 0)
				{
					bFound = true;
					break;
				}
			}
			ASSERT_THAT(IsTrue(bFound, FString::Printf(TEXT("USubsystemLibrary should bind %hs"), ExpectedName)));
		}

		for (asUINT i = 0, Count = ScriptEngine->GetGlobalFunctionCount(); i < Count; ++i)
		{
			asIScriptFunction* Fn = ScriptEngine->GetGlobalFunctionByIndex(i);
			if (Fn && FCStringAnsi::Strcmp(Fn->GetNamespace(), "Subsystem") == 0)
			{
				TestRunner->AddError(FString::Printf(TEXT("Unexpected legacy Subsystem::%hs binding"), Fn->GetName()));
			}
		}
	}

	TEST_METHOD(MathReturnValueHelperMetadata)
	{
		FSignatureRuntime Seed(*TestRunner);
		FAngelscriptEngine* Engine = Seed.GetRuntimeEngine();
		ASSERT_THAT(IsNotNull(Engine));
		if (!Engine) return;
		FAngelscriptEngineScope Scope(*Engine);

		TSharedPtr<FAngelscriptType> HostType = FAngelscriptType::GetByClass(UAngelscriptMathLibrary::StaticClass());
		ASSERT_THAT(IsTrue(HostType.IsValid()));

		const TArray<FMathHelperExpectation> Expectations = {
			{ TEXT("LerpShortestPath"), TEXT("LerpShortestPath"), TEXT("Math") },
			{ TEXT("RInterpShortestPathTo"), TEXT("RInterpShortestPathTo"), TEXT("Math") },
			{ TEXT("RInterpConstantShortestPathTo"), TEXT("RInterpConstantShortestPathTo"), TEXT("Math") },
			{ TEXT("TInterpTo"), TEXT("TInterpTo"), TEXT("Math") },
			{ TEXT("Modf_32"), TEXT("Modf"), TEXT("Math") },
			{ TEXT("Modf_64"), TEXT("Modf"), TEXT("Math") },
			{ TEXT("WrapDouble"), TEXT("Wrap"), TEXT("Math") },
			{ TEXT("WrapFloat"), TEXT("Wrap"), TEXT("Math") },
			{ TEXT("WrapInt"), TEXT("Wrap"), TEXT("Math") },
			{ TEXT("WrapIndex"), TEXT("WrapIndex"), TEXT("Math") }
		};

		for (const FMathHelperExpectation& Exp : Expectations)
		{
			UFunction* Function = UAngelscriptMathLibrary::StaticClass()->FindFunctionByName(Exp.FunctionName);
			ASSERT_THAT(IsNotNull(Function));
			if (!Function) continue;

			FAngelscriptFunctionSignature Signature(HostType.ToSharedRef(), Function);
			ASSERT_THAT(AreEqual(FString(Exp.ExpectedNamespace), Signature.ClassName));
			ASSERT_THAT(IsTrue(Signature.bStaticInScript));
			ASSERT_THAT(AreEqual(FString(Exp.ExpectedScriptName), Signature.ScriptName));
			ASSERT_THAT(IsTrue(Signature.Declaration.Contains(TEXT("no_discard"))));
			ASSERT_THAT(IsTrue(Signature.Declaration.Contains(Exp.ExpectedScriptName)));
			ASSERT_THAT(IsTrue(Signature.bTrivial));
			ASSERT_THAT(AreEqual(-1, static_cast<int32>(Signature.WorldContextArgument)));
			ASSERT_THAT(AreEqual(-1, static_cast<int32>(Signature.DeterminesOutputTypeArgument)));
			if (FCString::Strcmp(Exp.FunctionName, Exp.ExpectedScriptName) != 0)
			{
				ASSERT_THAT(IsFalse(Signature.Declaration.Contains(Exp.FunctionName)));
			}
		}
	}

	TEST_METHOD(WidgetBlueprintCreateWidgetMetadata)
	{
		FSignatureRuntime Seed(*TestRunner);
		FAngelscriptEngine* Engine = Seed.GetRuntimeEngine();
		ASSERT_THAT(IsNotNull(Engine));
		if (!Engine) return;
		FAngelscriptEngineScope Scope(*Engine);

		UFunction* Function = UWidgetBlueprintStatics::StaticClass()->FindFunctionByName(TEXT("CreateWidget"));
		ASSERT_THAT(IsNotNull(Function));
		TSharedPtr<FAngelscriptType> HostType = FAngelscriptType::GetByClass(UWidgetBlueprintStatics::StaticClass());
		ASSERT_THAT(IsTrue(HostType.IsValid()));

		FAngelscriptFunctionSignature Signature(HostType.ToSharedRef(), Function);
		asCScriptFunction* ScriptFn = FindBoundGlobalFunction(Engine->GetScriptEngine(), TEXT("UWidgetBlueprintStatics"), TEXT("CreateWidget"));
		ASSERT_THAT(IsNotNull(ScriptFn));
		if (!ScriptFn) return;

		ASSERT_THAT(AreEqual(1, static_cast<int32>(Signature.DeterminesOutputTypeArgument)));
		ASSERT_THAT(AreEqual(1, static_cast<int32>(ScriptFn->determinesOutputTypeArgumentIndex)));
	}

	TEST_METHOD(ProductionScriptMixinSignatures)
	{
		FSignatureRuntime Seed(*TestRunner);
		FAngelscriptEngine* Engine = Seed.GetRuntimeEngine();
		ASSERT_THAT(IsNotNull(Engine));
		if (!Engine) return;
		FAngelscriptEngineScope Scope(*Engine);

		const TArray<FProductionScriptMixinExpectation> Expectations = {
			{ UAngelscriptFrameTimeMixinLibrary::StaticClass(), TEXT("AsSeconds"), TEXT("FQualifiedFrameTime"), 0, TEXT("AsSeconds"), nullptr, true },
			{ UAngelscriptWidgetMixinLibrary::StaticClass(), TEXT("GetRenderTransform"), TEXT("UWidget"), 0, TEXT("GetRenderTransform"), TEXT("WorldContextObject"), false }
		};

		for (const FProductionScriptMixinExpectation& Exp : Expectations)
		{
			UFunction* Function = Exp.FunctionLibraryClass->FindFunctionByName(Exp.FunctionName);
			ASSERT_THAT(IsNotNull(Function));
			if (!Function) continue;

			TSharedPtr<FAngelscriptType> HostType = ResolveHostTypeFromFirstParameter(Function);
			ASSERT_THAT(IsTrue(HostType.IsValid()));
			if (!HostType.IsValid()) continue;

			FAngelscriptFunctionSignature Signature(HostType.ToSharedRef(), Function);
			asITypeInfo* TypeInfo = Engine->GetScriptEngine()->GetTypeInfoByName(TCHAR_TO_UTF8(Exp.ExpectedClassName));
			ASSERT_THAT(IsNotNull(TypeInfo));
			auto* ScriptFn = TypeInfo ? static_cast<asCScriptFunction*>(TypeInfo->GetMethodByName(TCHAR_TO_UTF8(Exp.FunctionName))) : nullptr;
			ASSERT_THAT(IsNotNull(ScriptFn));
			if (!ScriptFn) continue;

			const FString ScriptDecl = ANSI_TO_TCHAR(ScriptFn->GetDeclaration(true, false, true, true));
			ASSERT_THAT(IsTrue(Signature.bStaticInUnreal));
			ASSERT_THAT(IsFalse(Signature.bStaticInScript));
			ASSERT_THAT(AreEqual(FString(Exp.ExpectedClassName), FString(ANSI_TO_TCHAR(TypeInfo->GetName()))));
			ASSERT_THAT(AreEqual(Exp.ExpectedPublicArgumentCount, static_cast<int32>(ScriptFn->GetParamCount())));
			ASSERT_THAT(AreEqual(-1, static_cast<int32>(Signature.WorldContextArgument)));
			ASSERT_THAT(AreEqual(-1, static_cast<int32>(ScriptFn->hiddenArgumentIndex)));
			ASSERT_THAT(IsFalse(ScriptFn->traits.GetTrait(asTRAIT_USES_WORLDCONTEXT)));
			if (Exp.RequiredDeclarationFragment)
			{
				ASSERT_THAT(IsTrue(ScriptDecl.Contains(Exp.RequiredDeclarationFragment)));
			}
			if (Exp.ForbiddenDeclarationFragment)
			{
				ASSERT_THAT(IsFalse(ScriptDecl.Contains(Exp.ForbiddenDeclarationFragment)));
			}
			if (Exp.bExpectConstMethod)
			{
				ASSERT_THAT(IsTrue(ScriptDecl.Contains(TEXT("const"))));
			}
		}
	}
};
}
#endif
