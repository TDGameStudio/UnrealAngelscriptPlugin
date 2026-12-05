#include "TestHarness.h"

#include "Framework/Catalog/AngelscriptTestCode.h"
#include "SourceExecution/NativeSourceExecutionTestSupport.h"

namespace GeneratedLanguageTests_Private
{
	static FString BytesToFString(TConstArrayView<uint8> Bytes)
	{
		FUTF8ToTCHAR Utf8(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
		return FString(Utf8.Length(), Utf8.Get());
	}

	static bool CompileAndRunIntFunction(
		const FString& SourceText,
		const char* EntryName,
		int& OutExecStatus,
		int32& OutReturnValue,
		FString& OutDiag,
		bool bOptimizeByteCode = false)
	{
		OutExecStatus = -1;
		OutReturnValue = -1;
		OutDiag.Reset();

		FSourceExecutionInput Input(SourceText);
		Input.Options.bOptimizeByteCode = bOptimizeByteCode;
		asCBuilder Builder(Input.Sources, Input.Options);
		if (!Builder.RunThrough())
		{
			FString Summary = FString::Printf(TEXT("stage=%d"), int32(Builder.GetStage()));
			for (uint8 Stage = 0; Stage < uint8(AS_NAMESPACE_QUALIFIER asEBuilderStage::Failed); ++Stage)
			{
				if (const auto* Result = Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage(Stage)))
				{
					if (!Result->Succeeded)
					{
						Summary += FString::Printf(TEXT(" | failStage=%d err=%s"), int32(Stage), *Result->Error);
					}
				}
			}
			OutDiag = MoveTemp(Summary);
			return false;
		}

		asCScriptFunction* EntryFn = FindSourceFunction(Builder, EntryName);
		if (EntryFn == nullptr)
		{
			OutDiag = FString::Printf(TEXT("Missing entry function '%s'"), ANSI_TO_TCHAR(EntryName));
			return false;
		}

		asCScriptEngine* Engine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
		if (Engine == nullptr)
		{
			OutDiag = TEXT("asCreateScriptEngine returned null");
			return false;
		}
		ON_SCOPE_EXIT { Engine->ShutDownAndRelease(); };

		const asERegistrationResult Reg = RegisterCompiledDefinitions(*Engine, Builder, true);
		if (Reg != asERegistrationResult::Succeeded && Reg != asERegistrationResult::AlreadyRegistered)
		{
			OutDiag = FString::Printf(TEXT("RegisterCompiledDefinitions failed: %d"), int32(Reg));
			return false;
		}

		asIScriptContext* Ctx = Engine->CreateContext();
		if (Ctx == nullptr)
		{
			OutDiag = TEXT("CreateContext returned null");
			return false;
		}
		ON_SCOPE_EXIT { Ctx->Release(); };

		const int Prep = Ctx->Prepare(EntryFn);
		if (Prep < 0)
		{
			OutDiag = FString::Printf(TEXT("Prepare failed: %d"), Prep);
			return false;
		}

		OutExecStatus = Ctx->Execute();
		if (OutExecStatus == asEXECUTION_FINISHED)
		{
			OutReturnValue = static_cast<int32>(Ctx->GetReturnDWord());
		}
		return true;
	}
}

TEST_CASE("AngelscriptCore.FrameworkTests.GeneratedLanguage.ThemeCoverageInventory", "[FrameworkTests][GeneratedLanguage]")
{
	AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
	if (!Catalog.IsActivated())
	{
		Catalog.ActivateRegistrations();
	}

	static const TCHAR* ExpectedThemes[] = {
		TEXT("ControlFlow"),
		TEXT("Foreach"),
		TEXT("Operators"),
		TEXT("Expressions"),
		TEXT("Conversions"),
		TEXT("Functions"),
		TEXT("Variables"),
		TEXT("References"),
		TEXT("Properties"),
		TEXT("Inheritance"),
		TEXT("Declarations"),
		TEXT("Constructors"),
		TEXT("Destructors"),
	};

	for (const TCHAR* Theme : ExpectedThemes)
	{
		TArray<AngelscriptTest::FAngelscriptTestFileMeta> Files;
		const AngelscriptTest::FAngelscriptTestStatus Status = Catalog.FindFiles({ TEXT("Generated"), Theme }, Files);
		INFO("Theme=" << TCHAR_TO_UTF8(Theme));
		CHECK(Status.IsSuccess());
		CHECK(Files.Num() >= 1);
	}
}

TEST_CASE("AngelscriptCore.FrameworkTests.GeneratedLanguage.PositiveGroups", "[FrameworkTests][GeneratedLanguage]")
{
	AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
	if (!Catalog.IsActivated())
	{
		Catalog.ActivateRegistrations();
	}

	TArray<AngelscriptTest::FAngelscriptTestFileMeta> Files;
	REQUIRE(Catalog.FindFiles({ TEXT("Generated"), TEXT("GeneratedPositive") }, Files).IsSuccess());
	REQUIRE(Files.Num() >= 13);

	int32 TotalGroupsExecuted = 0;
	for (const AngelscriptTest::FAngelscriptTestFileMeta& FileMeta : Files)
	{
		if (FileMeta.Topics.Contains(TEXT("GeneratedUE")))
		{
			continue;
		}
		TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
		REQUIRE(Catalog.FindCases(FileMeta.Tag, { TEXT("GeneratedPositive") }, Cases).IsSuccess());
		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			const AngelscriptTest::FAngelscriptTestSource Source = Case.GetSource();
			const FString SourceText = GeneratedLanguageTests_Private::BytesToFString(Source.GetBytes());
			int ExecStatus = -1;
			int32 RetVal = -1;
			FString Diag;
			const bool bCompiled = GeneratedLanguageTests_Private::CompileAndRunIntFunction(
				SourceText, "VerifyGroup", ExecStatus, RetVal, Diag);
			INFO("File=" << TCHAR_TO_UTF8(*FileMeta.Tag)
				<< " Group=" << TCHAR_TO_UTF8(*Case.GetVersionMeta().Tag)
				<< " Diag=" << TCHAR_TO_UTF8(*Diag));
			CHECK(bCompiled);
			if (bCompiled)
			{
				CHECK(ExecStatus == asEXECUTION_FINISHED);
				CHECK(RetVal == 0);
			}
			++TotalGroupsExecuted;
		}
	}
	CHECK(TotalGroupsExecuted >= 26);
}

TEST_CASE("AngelscriptCore.FrameworkTests.GeneratedLanguage.CompileFailCases", "[FrameworkTests][GeneratedLanguage]")
{
	AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
	if (!Catalog.IsActivated())
	{
		Catalog.ActivateRegistrations();
	}

	TArray<AngelscriptTest::FAngelscriptTestFileMeta> Files;
	REQUIRE(Catalog.FindFiles({ TEXT("Generated"), TEXT("GeneratedCompileFail") }, Files).IsSuccess());
	REQUIRE(Files.Num() >= 13);

	int32 TotalCompileFailChecked = 0;
	for (const AngelscriptTest::FAngelscriptTestFileMeta& FileMeta : Files)
	{
		if (FileMeta.Topics.Contains(TEXT("GeneratedUE")))
		{
			continue;
		}
		TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
		REQUIRE(Catalog.FindCases(FileMeta.Tag, { TEXT("GeneratedCompileFail") }, Cases).IsSuccess());
		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			const AngelscriptTest::FAngelscriptTestSource Source = Case.GetSource();
			const FString SourceText = GeneratedLanguageTests_Private::BytesToFString(Source.GetBytes());
			FSourceExecutionInput Input(SourceText);
			asCBuilder Builder(Input.Sources, Input.Options);
			const bool bCompiled = Builder.RunThrough();
			INFO("Expected compile failure for File=" << TCHAR_TO_UTF8(*FileMeta.Tag)
				<< " Case=" << TCHAR_TO_UTF8(*Case.GetVersionMeta().Tag));
			CHECK_FALSE(bCompiled);
			++TotalCompileFailChecked;
		}
	}
	CHECK(TotalCompileFailChecked >= 50);
}

TEST_CASE("AngelscriptCore.FrameworkTests.GeneratedLanguage.RuntimeFailCases", "[FrameworkTests][GeneratedLanguage]")
{
	AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
	if (!Catalog.IsActivated())
	{
		Catalog.ActivateRegistrations();
	}

	TArray<AngelscriptTest::FAngelscriptTestFileMeta> Files;
	REQUIRE(Catalog.FindFiles({ TEXT("Generated"), TEXT("GeneratedRuntimeFail") }, Files).IsSuccess());
	REQUIRE(Files.Num() >= 8);

	int32 TotalRuntimeFailChecked = 0;
	for (const AngelscriptTest::FAngelscriptTestFileMeta& FileMeta : Files)
	{
		if (FileMeta.Topics.Contains(TEXT("GeneratedUE")))
		{
			continue;
		}
		TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
		REQUIRE(Catalog.FindCases(FileMeta.Tag, { TEXT("GeneratedRuntimeFail") }, Cases).IsSuccess());
		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			const AngelscriptTest::FAngelscriptTestSource Source = Case.GetSource();
			const FString SourceText = GeneratedLanguageTests_Private::BytesToFString(Source.GetBytes());
			int ExecStatus = -1;
			int32 RetVal = -1;
			FString Diag;
			const bool bCompiled = GeneratedLanguageTests_Private::CompileAndRunIntFunction(
				SourceText, "RunFault", ExecStatus, RetVal, Diag);
			INFO("Expected runtime exception for File=" << TCHAR_TO_UTF8(*FileMeta.Tag)
				<< " Case=" << TCHAR_TO_UTF8(*Case.GetVersionMeta().Tag)
				<< " Diag=" << TCHAR_TO_UTF8(*Diag));
			CHECK(bCompiled);
			if (bCompiled)
			{
				CHECK(ExecStatus == asEXECUTION_EXCEPTION);
			}
			++TotalRuntimeFailChecked;
		}
	}
	CHECK(TotalRuntimeFailChecked >= 15);
}

TEST_CASE("AngelscriptCore.FrameworkTests.GeneratedLanguage.OptParityDualPass", "[FrameworkTests][GeneratedLanguage][OptParity]")
{
	AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
	if (!Catalog.IsActivated())
	{
		Catalog.ActivateRegistrations();
	}

	TArray<AngelscriptTest::FAngelscriptTestFileMeta> Files;
	REQUIRE(Catalog.FindFiles({ TEXT("Generated"), TEXT("GeneratedPositive"), TEXT("OptParity") }, Files).IsSuccess());
	REQUIRE(Files.Num() >= 1);

	int32 TotalOptParityGroups = 0;
	for (const AngelscriptTest::FAngelscriptTestFileMeta& FileMeta : Files)
	{
		if (FileMeta.Topics.Contains(TEXT("GeneratedUE")))
		{
			continue;
		}
		TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
		REQUIRE(Catalog.FindCases(FileMeta.Tag, { TEXT("GeneratedPositive"), TEXT("OptParity") }, Cases).IsSuccess());
		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			const AngelscriptTest::FAngelscriptTestSource Source = Case.GetSource();
			const FString SourceText = GeneratedLanguageTests_Private::BytesToFString(Source.GetBytes());

			int ExecStatusUnopt = -1;
			int32 RetUnopt = -1;
			FString DiagUnopt;
			const bool bCompiledUnopt = GeneratedLanguageTests_Private::CompileAndRunIntFunction(
				SourceText, "VerifyGroup", ExecStatusUnopt, RetUnopt, DiagUnopt, false);

			int ExecStatusOpt = -1;
			int32 RetOpt = -1;
			FString DiagOpt;
			const bool bCompiledOpt = GeneratedLanguageTests_Private::CompileAndRunIntFunction(
				SourceText, "VerifyGroup", ExecStatusOpt, RetOpt, DiagOpt, true);

			INFO("File=" << TCHAR_TO_UTF8(*FileMeta.Tag)
				<< " Group=" << TCHAR_TO_UTF8(*Case.GetVersionMeta().Tag)
				<< " DiagUnopt=" << TCHAR_TO_UTF8(*DiagUnopt)
				<< " DiagOpt=" << TCHAR_TO_UTF8(*DiagOpt));
			CHECK(bCompiledUnopt);
			CHECK(bCompiledOpt);
			if (bCompiledUnopt && bCompiledOpt)
			{
				CHECK(ExecStatusUnopt == asEXECUTION_FINISHED);
				CHECK(ExecStatusOpt == asEXECUTION_FINISHED);
				CHECK(RetUnopt == 0);
				CHECK(RetOpt == 0);
				CHECK(RetUnopt == RetOpt);
			}
			++TotalOptParityGroups;
		}
	}
	CHECK(TotalOptParityGroups >= 5);
}
