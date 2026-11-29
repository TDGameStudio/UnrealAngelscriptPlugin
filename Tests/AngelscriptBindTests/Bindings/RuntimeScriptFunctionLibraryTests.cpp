// Migrated from Legacy/FunctionLibraries/AngelscriptScriptFunctionLibraryTests.cpp (1 header check; 2 ScriptName script methods in Editor RuntimeFunctionLibraryMetadataTests.cpp).
#include "BindTestHarness.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if WITH_ANGELSCRIPT_TESTS
namespace RuntimeScriptFunctionLibraryTestsPrivate
{
struct FScriptFunctionLibraryFixture : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void FunctionLibrariesDoNotIncludeVmImplementationHeaders()
	{
		FString Dir = FPaths::ConvertRelativePathToFull(
			FPaths::Combine(FPaths::GetPath(__FILE__), TEXT("../../../Source/AngelscriptRuntime/FunctionLibraries")));
		TArray<FString> SourceFiles;
		IFileManager::Get().FindFilesRecursive(SourceFiles, *Dir, TEXT("*.cpp"), true, false);
		IFileManager::Get().FindFilesRecursive(SourceFiles, *Dir, TEXT("*.h"), true, false);
		ASSERT_THAT(IsTrue(SourceFiles.Num() > 0));
		bool bFound = false;
		for (const FString& File : SourceFiles)
		{
			FString Contents;
			ASSERT_THAT(IsTrue(FFileHelper::LoadFileToString(Contents, *File)));
			if (Contents.Contains(TEXT("source/as_module.h")))
			{
				bFound = true;
			}
		}
		ASSERT_THAT(IsFalse(bFound));
	}
};
}

TEST_CASE("AngelscriptBind.FunctionLibraries.Script.FunctionLibrariesDoNotIncludeVmImplementationHeaders", "[Bindings][FunctionLibraries]")
{
	RuntimeScriptFunctionLibraryTestsPrivate::FScriptFunctionLibraryFixture F; F.FunctionLibrariesDoNotIncludeVmImplementationHeaders();
}
#endif
