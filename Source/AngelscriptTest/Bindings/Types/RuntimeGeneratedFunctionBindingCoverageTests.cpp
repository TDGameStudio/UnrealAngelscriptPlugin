#include "CQTest.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace GeneratedModuleBindingCoveragePrivate
{
	static FString GetGeneratedDirectory()
	{
		return FPaths::Combine(FPaths::ProjectPluginsDir(), TEXT("Angelscript/Intermediate/Build/Win64/UnrealEditor/Inc/AngelscriptRuntime/UHT"));
	}

	static bool LoadGeneratedFile(const TCHAR* FileName, FString& Contents, FAutomationTestBase& Test)
	{
		const FString Path = FPaths::Combine(GetGeneratedDirectory(), FileName);
		return Test.TestTrue(*FString::Printf(TEXT("Generated binding file should exist: %s"), *Path), FFileHelper::LoadFileToString(Contents, *Path));
	}

TEST_CLASS_WITH_FLAGS(GeneratedModuleBindingCoverage, "Angelscript.UnitTest.Bindings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
public:
	TEST_METHOD(NoLegacyFunctionBindingShardsRemain)
	{
		TArray<FString> LegacyFiles;
		IFileManager::Get().FindFilesRecursive(LegacyFiles, *GetGeneratedDirectory(), TEXT("AS_FunctionBinding_*.gen.cpp"), true, false);
		ASSERT_THAT(AreEqual(0, LegacyFiles.Num(), TEXT("Retired AS_FunctionBinding_*.gen.cpp files must not exist")));

		TArray<FString> LegacyNativeFiles;
		IFileManager::Get().FindFilesRecursive(LegacyNativeFiles, *GetGeneratedDirectory(), TEXT("AS_NativeBinding_*.gen.cpp"), true, false);
		ASSERT_THAT(AreEqual(0, LegacyNativeFiles.Num(), TEXT("Retired AS_NativeBinding_*.gen.cpp files must not exist")));
	}

	TEST_METHOD(MonolithicRegistryIsGeneratedCleanly)
	{
		FString RegistryContents;
		ASSERT_THAT(IsTrue(
			LoadGeneratedFile(TEXT("AS_Binding_MonolithicRegistry.gen.cpp"), RegistryContents, *TestRunner),
			TEXT("AS_Binding_MonolithicRegistry.gen.cpp should be committed by AngelscriptUHTTool")));
		ASSERT_THAT(IsTrue(
			RegistryContents.Contains(TEXT("#include \"Binds/AngelscriptModuleBindingABI.h\"")),
			TEXT("Monolithic registry should include AngelscriptModuleBindingABI.h")));
		ASSERT_THAT(IsTrue(
			RegistryContents.Contains(TEXT("#if IS_MONOLITHIC")),
			TEXT("Monolithic registry should guard static registration with IS_MONOLITHIC")));
	}

	TEST_METHOD(StatisticsExposeUnifiedBindingSchema)
	{
		FString StatisticsContents;
		ASSERT_THAT(IsTrue(
			LoadGeneratedFile(TEXT("AS_BindingStatistics.json"), StatisticsContents, *TestRunner),
			TEXT("AS_BindingStatistics.json should be committed by AngelscriptUHTTool")));
		ASSERT_THAT(IsTrue(StatisticsContents.Contains(TEXT("\"bindingMode\"")), TEXT("Statistics should expose bindingMode")));
		ASSERT_THAT(IsTrue(StatisticsContents.Contains(TEXT("\"configuredModuleCount\"")), TEXT("Statistics should expose configuredModuleCount")));
		ASSERT_THAT(IsTrue(StatisticsContents.Contains(TEXT("\"generatedModuleCount\"")), TEXT("Statistics should expose generatedModuleCount")));
		ASSERT_THAT(IsTrue(StatisticsContents.Contains(TEXT("\"modules\"")), TEXT("Statistics should expose modules array")));
		ASSERT_THAT(IsFalse(
			StatisticsContents.Contains(TEXT("totalNativeRuntimeLinkedCount"))
				|| StatisticsContents.Contains(TEXT("NativeModuleFunctionAddress")),
			TEXT("Statistics must not contain retired backend metrics")));
	}
};
}
#endif
