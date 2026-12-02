// Migrated from Legacy/Editor/AngelscriptSourceNavigationTests.cpp onto FAngelscriptRuntime.
#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASStruct.h"
#include "SourceNavigation/AngelscriptSourceCodeNavigation.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace RuntimeSourceNavigationTestsPrivate
{
struct FRecordedNav
{
	int32 CallCount = 0;
	FString Path;
	int32 LineNumber = INDEX_NONE;

	void Install()
	{
		AngelscriptSourceNavigation::SetOpenLocationOverrideForTesting(
			[this](const FAngelscriptSourceNavigationLocation& Loc)
			{
				++CallCount;
				Path = Loc.Path;
				LineNumber = Loc.LineNumber;
			});
	}

	void Reset()
	{
		CallCount = 0;
		Path.Reset();
		LineNumber = INDEX_NONE;
	}
};

TEST_CLASS_WITH_FLAGS(SourceNavigation, "Angelscript.UnitTest.Editor",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(BuildVSCodeParameters)
	{
		const FString TargetParams = TEXT("--goto \"C:/Project/Script/Test.as:12\"");
		const FString ScriptRootDirectory = TEXT("C:/Project/Script");
		const FString WorkspaceRelativePath = TEXT("Tools/Angelscript.code-workspace");

		ASSERT_THAT(AreEqual(
			FString::Printf(TEXT("\"%s\" %s"), *ScriptRootDirectory, *TargetParams),
			AngelscriptSourceNavigation::BuildVSCodeOpenParametersForTesting(TargetParams, FString(), true, ScriptRootDirectory)));
		ASSERT_THAT(AreEqual(
			TargetParams,
			AngelscriptSourceNavigation::BuildVSCodeOpenParametersForTesting(TargetParams, FString(), false, ScriptRootDirectory)));
		ASSERT_THAT(AreEqual(
			FString::Printf(TEXT("\"%s\" %s"), *FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), WorkspaceRelativePath), *TargetParams),
			AngelscriptSourceNavigation::BuildVSCodeOpenParametersForTesting(TargetParams, WorkspaceRelativePath, true, ScriptRootDirectory)));
	}

	TEST_METHOD(FunctionPropertyStructAndGuards)
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
		const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/editor-hot-reload/source-nav") / Id);
		const FString ScriptPath = Root / (TEXT("SourceNavCarrier_") + Id + TEXT(".as"));
		const FString StructName = TEXT("FSourceNavStruct_") + Id;
		const FString ClassName = TEXT("USourceNavCarrier_") + Id;

		FString Script = TEXT(R"AS(
USTRUCT()
struct __STRUCT_NAME__
{
	UPROPERTY()
	int StructValue = 11;
}

UCLASS()
class __CLASS_NAME__ : UObject
{
	UPROPERTY()
	int StoredValue = 13;

	UFUNCTION()
	int ComputeValue()
	{
		return StoredValue + 1;
	}
}
)AS");
		Script.ReplaceInline(TEXT("__STRUCT_NAME__"), *StructName);
		Script.ReplaceInline(TEXT("__CLASS_NAME__"), *ClassName);

		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root, true)));
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Script, *ScriptPath)));
		ON_SCOPE_EXIT
		{
			AngelscriptSourceNavigation::ResetOpenLocationOverrideForTesting();
			IFileManager::Get().DeleteDirectory(*Root, false, true);
		};

		FAngelscriptRuntime Runtime;
		FAngelscriptRuntimeStartupRequest Request{ true, true };
		Request.SourceRoots.Add(Root);
		Request.ScriptPackageName = TEXT("/Script/AngelscriptSourceNav_") + Id;
		Runtime.Start(Request);
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		if (!Runtime.IsReady()) return;

		UClass* RuntimeClass = Runtime.FindScriptClass(*ClassName);
		ASSERT_THAT(IsNotNull(RuntimeClass));
		if (!RuntimeClass) return;

		UFunction* RuntimeFunction = RuntimeClass->FindFunctionByName(TEXT("ComputeValue"));
		ASSERT_THAT(IsNotNull(RuntimeFunction));
		UASFunction* ASFunc = Cast<UASFunction>(RuntimeFunction);
		ASSERT_THAT(IsNotNull(ASFunc));
		FProperty* StoredProp = FindFProperty<FProperty>(RuntimeClass, TEXT("StoredValue"));
		ASSERT_THAT(IsNotNull(StoredProp));

		UPackage* Pkg = FindPackage(nullptr, *Request.ScriptPackageName);
		UScriptStruct* GeneratedStruct = Pkg ? FindObject<UScriptStruct>(Pkg, *(TEXT("SourceNavStruct_") + Id)) : nullptr;
		ASSERT_THAT(IsNotNull(GeneratedStruct));
		if (!RuntimeFunction || !ASFunc || !StoredProp || !GeneratedStruct) return;

		FString ExpectedPath = ScriptPath;
		FPaths::NormalizeFilename(ExpectedPath);
		FString ActualFuncPath = ASFunc->GetSourceFilePath();
		FPaths::NormalizeFilename(ActualFuncPath);
		ASSERT_THAT(AreEqual(ExpectedPath, ActualFuncPath));
		ASSERT_THAT(IsTrue(ASFunc->GetSourceLineNumber() > 0));

		FRecordedNav Nav;
		Nav.Install();

		Nav.Reset();
		ASSERT_THAT(IsTrue(AngelscriptSourceNavigation::NavigateToFunctionForTesting(RuntimeFunction), TEXT("NavigateToFunction should succeed")));
		ASSERT_THAT(AreEqual(1, Nav.CallCount));
		FString NavPath = Nav.Path; FPaths::NormalizeFilename(NavPath);
		ASSERT_THAT(AreEqual(ExpectedPath, NavPath));
		ASSERT_THAT(AreEqual(ASFunc->GetSourceLineNumber(), Nav.LineNumber));

		Nav.Reset();
		ASSERT_THAT(IsTrue(AngelscriptSourceNavigation::NavigateToPropertyForTesting(StoredProp), TEXT("NavigateToProperty should succeed")));
		ASSERT_THAT(AreEqual(1, Nav.CallCount));
		NavPath = Nav.Path; FPaths::NormalizeFilename(NavPath);
		ASSERT_THAT(AreEqual(ExpectedPath, NavPath));
		ASSERT_THAT(IsTrue(Nav.LineNumber > 0, TEXT("Property line number should be > 0")));

		Nav.Reset();
		ASSERT_THAT(IsTrue(AngelscriptSourceNavigation::NavigateToStructForTesting(GeneratedStruct), TEXT("NavigateToStruct should succeed")));
		ASSERT_THAT(AreEqual(1, Nav.CallCount));
		NavPath = Nav.Path; FPaths::NormalizeFilename(NavPath);
		ASSERT_THAT(AreEqual(ExpectedPath, NavPath));
		ASSERT_THAT(IsTrue(Nav.LineNumber > 0, TEXT("Struct line number should be > 0")));

		UASFunction* EmptyPathFunc = NewObject<UASFunction>(GetTransientPackage(), NAME_None, RF_Transient);
		Nav.Reset();
		ASSERT_THAT(IsFalse(AngelscriptSourceNavigation::NavigateToFunctionForTesting(EmptyPathFunc)));
		ASSERT_THAT(AreEqual(0, Nav.CallCount));

		UFunction* NonScriptFunc = NewObject<UFunction>(GetTransientPackage(), NAME_None, RF_Transient);
		Nav.Reset();
		ASSERT_THAT(IsFalse(AngelscriptSourceNavigation::NavigateToFunctionForTesting(NonScriptFunc)));
		ASSERT_THAT(AreEqual(0, Nav.CallCount));
	}
};
}
#endif
