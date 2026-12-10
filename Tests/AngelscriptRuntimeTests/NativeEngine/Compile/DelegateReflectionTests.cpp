#include "Framework/RuntimeCompilationTestOwner.h"
#include "BindTestHarness.h"
#include "AngelscriptBinds.h"
#include "AngelscriptEngine.h"
#include "AngelscriptDescriptors.h"
#include "frontend/Unreal/AngelscriptSinglePassASTLowering.h"

#include "StartAngelscriptHeaders.h"
#include "as_module.h"
#include "EndAngelscriptHeaders.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/Class.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/ObjectMacros.h"

#if WITH_ANGELSCRIPT_TESTS

namespace DelegateReflectionTests
{
	FAngelscriptRuntimeTestOwner MakeHostEngine(FString& OutDiagnostic)
	{
		return FAngelscriptRuntimeTestOwner::Create(OutDiagnostic);
	}

	TSharedRef<FAngelscriptModuleDesc> MakeModule(const TCHAR* Token, const FString& Code)
	{
		TSharedRef<FAngelscriptModuleDesc> Module = MakeShared<FAngelscriptModuleDesc>();
		Module->ModuleName = FString::Printf(TEXT("DelegateReflection.%s"), Token);
		FAngelscriptModuleDesc::FCodeSection Section;
		Section.AbsoluteFilename = Module->ModuleName + TEXT(".as");
		Section.RelativeFilename = Section.AbsoluteFilename;
		Section.Code = Code;
		Module->Code.Add(MoveTemp(Section));
		return Module;
	}

	bool Compile(
		FAngelscriptEngine& Engine,
		TArray<TSharedRef<FAngelscriptModuleDesc>>& InModules,
		FString& OutError)
	{
		TArray<TSharedRef<FAngelscriptModuleDesc>> OutModules;
		const ECompileResult Result = Engine.CompileModules(ECompileType::Initial, InModules, OutModules);
		if (Result != ECompileResult::FullyHandled && Result != ECompileResult::PartiallyHandled)
		{
			OutError = FString::Printf(TEXT("CompileModules=%d diagnostics=%s"), int32(Result), *Engine.FormatDiagnostics());
			return false;
		}
		for (const TSharedRef<FAngelscriptModuleDesc>& Module : InModules)
		{
			if (Module->bCompileError || Module->ScriptModule == nullptr)
			{
				OutError = FString::Printf(
					TEXT("compileError=%d scriptModule=%d diagnostics=%s"),
					Module->bCompileError ? 1 : 0,
					Module->ScriptModule ? 1 : 0,
					*Engine.FormatDiagnostics());
				return false;
			}
		}
		return true;
	}

	FString SignatureObjectName(const TCHAR* DelegateName)
	{
		return FString(DelegateName) + HEADER_GENERATED_DELEGATE_SIGNATURE_SUFFIX;
	}

	bool WriteAndPreprocess(
		const TCHAR* RelativeFilename,
		const FString& Script,
		TArray<TSharedRef<FAngelscriptModuleDesc>>& OutModules,
		FString& OutError)
	{
		const FString AbsoluteFilename = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Automation"), RelativeFilename);
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(AbsoluteFilename), true);
		if (!FFileHelper::SaveStringToFile(Script, *AbsoluteFilename))
		{
			OutError = FString::Printf(TEXT("could not write %s"), *AbsoluteFilename);
			return false;
		}
		const FAngelscriptSource Source = FAngelscriptSource::FromGameFile(RelativeFilename, AbsoluteFilename);
		const FAngelscriptRawModuleBuildInput Inputs[] = { {&Source, false} };
		if (!FAngelscriptSinglePassASTLowering::BuildRawModuleShells(Inputs, nullptr, OutModules, OutError))
		{
			if (OutError.IsEmpty())
			{
				OutError = TEXT("raw module shell build failed");
			}
			return false;
		}
		if (OutModules.Num() != 1)
		{
			OutError = FString::Printf(TEXT("expected 1 module, got %d"), OutModules.Num());
			return false;
		}
		return true;
	}
}

struct FBindFixture_DelegateReflectionTests_DelegateReflection_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void DynamicSignaturePublished()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegateReflectionTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		ASSERT_THAT(IsNotNull(Engine->GetPackageInstance(), TEXT("package")));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> InModules;
		InModules.Add(DelegateReflectionTests::MakeModule(TEXT("Dynamic"),
			TEXT("DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHealth, int, NewHealth);\n")));
		FString Error;
		ASSERT_THAT(IsTrue(DelegateReflectionTests::Compile(*Engine, InModules, Error), *Error));

		const FString ObjectName = DelegateReflectionTests::SignatureObjectName(TEXT("FOnHealth"));
		UDelegateFunction* Function = FindObject<UDelegateFunction>(Engine->GetPackageInstance(), *ObjectName);
		ASSERT_THAT(IsNotNull(Function, *FString::Printf(TEXT("missing %s"), *ObjectName)));
		ASSERT_THAT(IsTrue(Function->HasAnyFunctionFlags(FUNC_Delegate | FUNC_MulticastDelegate), TEXT("flags")));

		asITypeInfo* ScriptType = InModules[0]->ScriptModule
			? InModules[0]->ScriptModule->GetTypeInfoByName("FOnHealth")
			: nullptr;
		ASSERT_THAT(IsNotNull(ScriptType, TEXT("FOnHealth type")));
		ASSERT_THAT(IsTrue(ScriptType->GetUserData() == Function, TEXT("UserData")));

		FProperty* Param = Function->FindPropertyByName(TEXT("NewHealth"));
		ASSERT_THAT(IsNotNull(Param, TEXT("NewHealth")));
	}

	void OrdinaryBlueprintAssignableRejected()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegateReflectionTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> InModules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegateReflectionTests::WriteAndPreprocess(
			TEXT("DelegateReflection/OrdinaryAssignable.as"),
			TEXT("DECLARE_MULTICAST_DELEGATE_OneParam(FOnOrdinary, int);\n")
			TEXT("UCLASS()\n")
			TEXT("class UDelegateReflectionOrdinaryOwner : UObject\n")
			TEXT("{\n")
			TEXT("    UPROPERTY(BlueprintAssignable)\n")
			TEXT("    FOnOrdinary Ev;\n")
			TEXT("}\n"),
			InModules, Error), *Error));
		TArray<TSharedRef<FAngelscriptModuleDesc>> OutModules;
		TestRunner->AddExpectedError(
			TEXT("An error was encountered during angelscript hot reload. Keeping old angelscript code active."),
			EAutomationExpectedErrorFlags::Contains,
			1);
		const ECompileResult Result = Engine->CompileModules(ECompileType::Initial, InModules, OutModules);
		const FString Combined = Engine->FormatDiagnostics();
		const bool bFailed = Result == ECompileResult::Error
			|| Result == ECompileResult::ErrorNeedFullReload
			|| InModules[0]->bCompileError
			|| !FindObject<UClass>(Engine->GetPackageInstance(), TEXT("DelegateReflectionOrdinaryOwner"));
		ASSERT_THAT(IsTrue(bFailed, *FString::Printf(
			TEXT("ordinary BlueprintAssignable published compile=%d error=%d diagnostics=%s"),
			int32(Result),
			InModules[0]->bCompileError ? 1 : 0,
			*Combined)));
		ASSERT_THAT(IsTrue(
			Combined.Contains(TEXT("Ordinary multicast"))
				|| Combined.Contains(TEXT("BlueprintAssignable")),
			*Combined));
	}

	void SingleCastDynamicBlueprintAssignableRejected()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegateReflectionTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> InModules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegateReflectionTests::WriteAndPreprocess(
			TEXT("DelegateReflection/SingleCastDynamicAssignable.as"),
			TEXT("DECLARE_DYNAMIC_DELEGATE_OneParam(FOnSingleDynamic, int, Value);\n")
			TEXT("UCLASS()\n")
			TEXT("class UDelegateReflectionSingleDynamicOwner : UObject\n")
			TEXT("{\n")
			TEXT("\tUPROPERTY(BlueprintAssignable)\n")
			TEXT("\tFOnSingleDynamic Cb;\n")
			TEXT("}\n"),
			InModules, Error), *Error));
		TArray<TSharedRef<FAngelscriptModuleDesc>> OutModules;
		TestRunner->AddExpectedError(
			TEXT("An error was encountered during angelscript hot reload. Keeping old angelscript code active."),
			EAutomationExpectedErrorFlags::Contains,
			1);
		const ECompileResult Result = Engine->CompileModules(ECompileType::Initial, InModules, OutModules);
		const FString Combined = Engine->FormatDiagnostics();
		const bool bFailed = Result == ECompileResult::Error
			|| Result == ECompileResult::ErrorNeedFullReload
			|| InModules[0]->bCompileError
			|| !FindObject<UClass>(Engine->GetPackageInstance(), TEXT("DelegateReflectionSingleDynamicOwner"));
		ASSERT_THAT(IsTrue(bFailed, *FString::Printf(
			TEXT("single-cast dynamic BlueprintAssignable published compile=%d error=%d diagnostics=%s"),
			int32(Result),
			InModules[0]->bCompileError ? 1 : 0,
			*Combined)));
		ASSERT_THAT(IsTrue(Combined.Contains(TEXT("BlueprintAssignable")), *Combined));
	}

	void OrdinarySingleCastBlueprintAssignableRejected()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegateReflectionTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> InModules;
		FString Error;
		ASSERT_THAT(IsTrue(DelegateReflectionTests::WriteAndPreprocess(
			TEXT("DelegateReflection/OrdinarySingleAssignable.as"),
			TEXT("DECLARE_DELEGATE_OneParam(FOnOrdinarySingle, int);\n")
			TEXT("UCLASS()\n")
			TEXT("class UDelegateReflectionOrdinarySingleOwner : UObject\n")
			TEXT("{\n")
			TEXT("\tUPROPERTY(BlueprintAssignable)\n")
			TEXT("\tFOnOrdinarySingle Cb;\n")
			TEXT("}\n"),
			InModules, Error), *Error));
		TArray<TSharedRef<FAngelscriptModuleDesc>> OutModules;
		TestRunner->AddExpectedError(
			TEXT("An error was encountered during angelscript hot reload. Keeping old angelscript code active."),
			EAutomationExpectedErrorFlags::Contains,
			1);
		const ECompileResult Result = Engine->CompileModules(ECompileType::Initial, InModules, OutModules);
		const FString Combined = Engine->FormatDiagnostics();
		const bool bFailed = Result == ECompileResult::Error
			|| Result == ECompileResult::ErrorNeedFullReload
			|| InModules[0]->bCompileError
			|| !FindObject<UClass>(Engine->GetPackageInstance(), TEXT("DelegateReflectionOrdinarySingleOwner"));
		ASSERT_THAT(IsTrue(bFailed, *FString::Printf(
			TEXT("ordinary single-cast BlueprintAssignable published compile=%d error=%d diagnostics=%s"),
			int32(Result),
			InModules[0]->bCompileError ? 1 : 0,
			*Combined)));
		ASSERT_THAT(IsTrue(Combined.Contains(TEXT("BlueprintAssignable")), *Combined));
	}

	void ShortNameNoCollision()
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = DelegateReflectionTests::MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		ASSERT_THAT(IsNotNull(Engine->GetPackageInstance(), TEXT("package")));
		FAngelscriptEngineScope Scope(*Engine);

		TArray<TSharedRef<FAngelscriptModuleDesc>> FirstModules;
		FirstModules.Add(DelegateReflectionTests::MakeModule(TEXT("A"), TEXT("DECLARE_DYNAMIC_DELEGATE(FOnDone);\n")));
		FString FirstError;
		ASSERT_THAT(IsTrue(DelegateReflectionTests::Compile(*Engine, FirstModules, FirstError), *FirstError));
		const FString ObjectName = DelegateReflectionTests::SignatureObjectName(TEXT("FOnDone"));
		UDelegateFunction* First = FindObject<UDelegateFunction>(Engine->GetPackageInstance(), *ObjectName);
		ASSERT_THAT(IsNotNull(First, *FString::Printf(TEXT("missing first %s"), *ObjectName)));

		TArray<TSharedRef<FAngelscriptModuleDesc>> SecondModules;
		SecondModules.Add(DelegateReflectionTests::MakeModule(TEXT("B"), TEXT("DECLARE_DYNAMIC_DELEGATE(FOnDone);\n")));
		TArray<TSharedRef<FAngelscriptModuleDesc>> OutModules;
		TestRunner->AddExpectedError(
			TEXT("Hot reload failed due to script compile errors. Keeping all old script code."),
			EAutomationExpectedErrorFlags::Contains,
			1);
		const ECompileResult Result = Engine->CompileModules(ECompileType::Initial, SecondModules, OutModules);
		const FString CollisionDiagnostic = Engine->FormatDiagnostics();
		ASSERT_THAT(IsTrue(CollisionDiagnostic.Contains(TEXT("Register failed")), *CollisionDiagnostic));
		ASSERT_THAT(IsTrue(Result == ECompileResult::Error || Result == ECompileResult::ErrorNeedFullReload
			|| SecondModules[0]->bCompileError, TEXT("The colliding declaration is rejected")));
		UDelegateFunction* After = FindObject<UDelegateFunction>(Engine->GetPackageInstance(), *ObjectName);
		ASSERT_THAT(IsTrue(After == First, TEXT("second FOnDone overwrote the first signature")));
		const bool bSecondPublished = Result == ECompileResult::FullyHandled
			&& SecondModules[0]->bCompileError == false
			&& After != First;
		ASSERT_THAT(IsFalse(bSecondPublished, *FString::Printf(
			TEXT("colliding FOnDone published compile=%d b=%d diagnostics=%s"),
			int32(Result),
			SecondModules[0]->bCompileError ? 1 : 0,
			*Engine->FormatDiagnostics())));
	}
};

TEST_CASE("AngelscriptBind.NativeEngine.DelegateReflection.DynamicSignaturePublished", "[NativeEngine][DelegateReflection]")
{
	FBindFixture_DelegateReflectionTests_DelegateReflection_0 FixtureInstance;
	FixtureInstance.DynamicSignaturePublished();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateReflection.OrdinaryBlueprintAssignableRejected", "[NativeEngine][DelegateReflection]")
{
	FBindFixture_DelegateReflectionTests_DelegateReflection_0 FixtureInstance;
	FixtureInstance.OrdinaryBlueprintAssignableRejected();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateReflection.SingleCastDynamicBlueprintAssignableRejected", "[NativeEngine][DelegateReflection]")
{
	FBindFixture_DelegateReflectionTests_DelegateReflection_0 FixtureInstance;
	FixtureInstance.SingleCastDynamicBlueprintAssignableRejected();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateReflection.OrdinarySingleCastBlueprintAssignableRejected", "[NativeEngine][DelegateReflection]")
{
	FBindFixture_DelegateReflectionTests_DelegateReflection_0 FixtureInstance;
	FixtureInstance.OrdinarySingleCastBlueprintAssignableRejected();
}
TEST_CASE("AngelscriptBind.NativeEngine.DelegateReflection.ShortNameNoCollision", "[NativeEngine][DelegateReflection]")
{
	FBindFixture_DelegateReflectionTests_DelegateReflection_0 FixtureInstance;
	FixtureInstance.ShortNameNoCollision();
}


#endif
