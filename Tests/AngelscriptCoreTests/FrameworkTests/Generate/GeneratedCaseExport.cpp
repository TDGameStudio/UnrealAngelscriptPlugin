#include "FrameworkTests/Generate/GeneratedCaseExport.h"

#include "GenericPlatform/GenericPlatformOutputDevices.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace AngelscriptTest
{
namespace
{
bool IsValidGeneratorClass(const FStringView GeneratorClass)
{
	if (GeneratorClass.IsEmpty())
	{
		return false;
	}
	for (const TCHAR Character : GeneratorClass)
	{
		if (!FChar::IsAlnum(Character) && Character != TEXT('_'))
		{
			return false;
		}
	}
	return true;
}

FString ResolvedGeneratedCasesDirectory()
{
	const FString TempEnv = FPlatformMisc::GetEnvironmentVariable(TEXT("TEMP"));
	if (!TempEnv.IsEmpty())
	{
		return FPaths::ConvertRelativePathToFull(FPaths::Combine(TempEnv, TEXT("GeneratedCases")));
	}
	const FString LogFile(FGenericPlatformOutputDevices::GetAbsoluteLogFilename());
	if (!LogFile.IsEmpty())
	{
		const FString LogParent = FPaths::GetPath(LogFile);
		if (!LogParent.IsEmpty())
		{
			return FPaths::ConvertRelativePathToFull(FPaths::Combine(LogParent, TEXT("GeneratedCases")));
		}
	}
	return FPaths::ConvertRelativePathToFull(FPaths::Combine(FPlatformProcess::BaseDir(), TEXT("GeneratedCases")));
}
}

FString FGeneratedCaseExport::ResolveOutputFile(const FStringView GeneratorClass)
{
	if (!IsValidGeneratorClass(GeneratorClass))
	{
		return FString();
	}
	const FString Directory = ResolvedGeneratedCasesDirectory();
	if (Directory.IsEmpty())
	{
		return FString();
	}
	return FPaths::Combine(Directory, FString(GeneratorClass) + TEXT(".as"));
}

bool FGeneratedCaseExport::WriteDump(const FStringView OutputFile, const FStringView Source, FString& OutError)
{
	OutError.Reset();
	const FString Target(OutputFile);
	if (Target.IsEmpty() || Target.Contains(TEXT("..")))
	{
		OutError = TEXT("invalid dump path");
		return false;
	}

	const FString ExpectedDirectory = ResolvedGeneratedCasesDirectory();
	if (ExpectedDirectory.IsEmpty())
	{
		OutError = TEXT("generated-cases directory is unavailable");
		return false;
	}

	const FString FullTarget = FPaths::ConvertRelativePathToFull(Target);
	const FString NormalizedTarget = FPaths::ConvertRelativePathToFull(FullTarget);
	const FString NormalizedDirectory = FPaths::ConvertRelativePathToFull(ExpectedDirectory);
	if (!NormalizedTarget.StartsWith(NormalizedDirectory, ESearchCase::IgnoreCase)
		|| NormalizedTarget.Equals(NormalizedDirectory, ESearchCase::IgnoreCase))
	{
		OutError = TEXT("dump target escapes generated-cases directory");
		return false;
	}

	const FString ParentDirectory = FPaths::GetPath(NormalizedTarget);
	if (!IFileManager::Get().MakeDirectory(*ParentDirectory, true))
	{
		OutError = TEXT("failed to create generated-cases directory");
		return false;
	}

	if (!FFileHelper::SaveStringToFile(
		Source,
		*NormalizedTarget,
		FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		OutError = TEXT("failed to write generated-cases dump");
		return false;
	}
	return true;
}
}
