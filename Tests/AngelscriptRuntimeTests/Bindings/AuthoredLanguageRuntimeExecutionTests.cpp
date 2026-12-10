#include "BindTestHarness.h"

#include "AngelscriptInclude.h"
#include "Core/AngelscriptEngine.h"
#include "Framework/Catalog/AngelscriptTestCode.h"
#include "Framework/Runner/AngelscriptTestCaseRunner.h"
#include "UObject/GarbageCollection.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AuthoredLanguageRuntimeExecutionTests_Private
{
	using namespace AngelscriptTest;
	using namespace AngelscriptTest::Runner;

	static bool ExecuteRuntimeFunction(
		asIScriptEngine* Engine,
		asIScriptFunction* Fn,
		const FAngelscriptTestExpectation* Expect,
		bool bExpectThrowOnly,
		FString& OutDiag)
	{
		if (!Engine || !Fn)
		{
			OutDiag = TEXT("Null engine or function");
			return false;
		}
		asIScriptContext* Ctx = Engine->CreateContext();
		if (!Ctx)
		{
			OutDiag = TEXT("Failed to create context");
			return false;
		}
		if (Ctx->Prepare(Fn) < 0)
		{
			Ctx->Release();
			OutDiag = TEXT("Prepare failed");
			return false;
		}
		const int ExecResult = Ctx->Execute();

		if (bExpectThrowOnly || (Expect != nullptr && Expect->bExpectThrow))
		{
			const bool bThrew = (ExecResult == asEXECUTION_EXCEPTION);
			if (!bThrew)
			{
				OutDiag = FString::Printf(TEXT("Expected exception for '%s', got ExecResult=%d"),
					ANSI_TO_TCHAR(Fn->GetName()), ExecResult);
			}
			Ctx->Release();
			return bThrew;
		}

		if (ExecResult != asEXECUTION_FINISHED)
		{
			const char* ExcStr = Ctx->GetExceptionString();
			OutDiag = FString::Printf(TEXT("Execution failed for '%s': status=%d exc=%s"),
				ANSI_TO_TCHAR(Fn->GetName()),
				ExecResult,
				ExcStr ? ANSI_TO_TCHAR(ExcStr) : TEXT(""));
			Ctx->Release();
			return false;
		}

		if (Expect != nullptr && !Expect->bExpectOk)
		{
			const int RetTypeId = Fn->GetReturnTypeId();
			const FString& ExpectedStr = Expect->ExpectedValue;
			bool bMatched = false;
			FString ActualStr;

			if (RetTypeId == asTYPEID_BOOL)
			{
				const bool Actual = Ctx->GetReturnByte() != 0;
				ActualStr = Actual ? TEXT("true") : TEXT("false");
				bMatched = ActualStr.Equals(ExpectedStr, ESearchCase::IgnoreCase);
			}
			else if (RetTypeId == asTYPEID_INT32 || RetTypeId == asTYPEID_INT16 || RetTypeId == asTYPEID_INT8)
			{
				const int32 Actual = static_cast<int32>(Ctx->GetReturnDWord());
				ActualStr = FString::FromInt(Actual);
				bMatched = (Actual == FCString::Atoi(*ExpectedStr));
			}
			else if (RetTypeId == asTYPEID_UINT32 || RetTypeId == asTYPEID_UINT16 || RetTypeId == asTYPEID_UINT8)
			{
				const uint32 Actual = static_cast<uint32>(Ctx->GetReturnDWord());
				ActualStr = FString::Printf(TEXT("%u"), Actual);
				bMatched = (Actual == static_cast<uint32>(FCString::Strtoui64(*ExpectedStr, nullptr, 10)));
			}
			else if (RetTypeId == asTYPEID_INT64)
			{
				const int64 Actual = static_cast<int64>(Ctx->GetReturnQWord());
				ActualStr = FString::Printf(TEXT("%lld"), Actual);
				bMatched = (Actual == FCString::Atoi64(*ExpectedStr));
			}
			else if (RetTypeId == asTYPEID_FLOAT)
			{
				const float Actual = Ctx->GetReturnFloat();
				ActualStr = FString::SanitizeFloat(Actual);
				bMatched = FMath::IsNearlyEqual(Actual, FCString::Atof(*ExpectedStr), 1e-4f);
			}
			else if (RetTypeId == asTYPEID_DOUBLE)
			{
				const double Actual = Ctx->GetReturnDouble();
				ActualStr = FString::SanitizeFloat(Actual);
				bMatched = FMath::IsNearlyEqual(Actual, FCString::Atod(*ExpectedStr), 1e-6);
			}
			else if (void* RetObj = Ctx->GetReturnObject())
			{
				const FString& Actual = *static_cast<const FString*>(RetObj);
				ActualStr = Actual;
				FString Unquoted = ExpectedStr;
				if (Unquoted.Len() >= 2 && Unquoted.StartsWith(TEXT("\"")) && Unquoted.EndsWith(TEXT("\"")))
				{
					Unquoted = Unquoted.Mid(1, Unquoted.Len() - 2);
				}
				bMatched = Actual.Equals(Unquoted, ESearchCase::CaseSensitive);
			}

			if (!bMatched)
			{
				OutDiag = FString::Printf(TEXT("@expect %s mismatch: expected '%s', actual '%s'"),
					*Expect->Target, *ExpectedStr, *ActualStr);
			}
			Ctx->Release();
			return bMatched;
		}
		else if (Expect == nullptr && Fn->GetReturnTypeId() == asTYPEID_BOOL)
		{
			const bool Actual = Ctx->GetReturnByte() != 0;
			if (!Actual)
			{
				OutDiag = FString::Printf(TEXT("0-arg bool function '%s' returned false"), ANSI_TO_TCHAR(Fn->GetName()));
			}
			Ctx->Release();
			return Actual;
		}

		Ctx->Release();
		return true;
	}

	static void RunLanguageRuntimeCases(bool bExpectRuntimeFail)
	{
		FString ActivationError;
		INFO(TCHAR_TO_UTF8(*ActivationError));
		REQUIRE(EnsureCatalogActivated(ActivationError));

		FAngelscriptTestCaseQuery Query;
		Query.RequiredTopics = { TEXT("Language"), TEXT("RuntimeTest") };
		if (bExpectRuntimeFail)
		{
			Query.RequiredTopics.Add(TEXT("RuntimeFail"));
			Query.ExcludedTopics = { TEXT("CompileFail"), TEXT("Deferred"), TEXT("ManualOnly") };
		}
		else
		{
			Query.ExcludedTopics = { TEXT("CompileFail"), TEXT("RuntimeFail"), TEXT("Deferred"), TEXT("ManualOnly") };
		}

		TArray<FAngelscriptTestSourceCase> Cases;
		REQUIRE(FAngelscriptTestCode::GetInstance().QueryCases(Query, Cases).IsSuccess());
		REQUIRE(!Cases.IsEmpty());

		for (const FAngelscriptTestSourceCase& Case : Cases)
		{
			const FString Key = FString::Printf(TEXT("%s::%s"), *Case.GetFileMeta().Tag, *Case.GetVersionMeta().Tag);
			const FAngelscriptTestSource Source = Case.GetSource();
			const FString VirtualPath = FString::Printf(TEXT("%s__%s.as"), *Case.GetFileMeta().Tag, *Case.GetVersionMeta().Tag);

			FAngelscriptEngineStartupRequest Req;
			Req.bHostModulesReady = true;
			Req.bEngineInitialized = true;
			Req.ScriptPackageName = MakeUniquePackageName(TEXT("LangRT"));
			Req.bEnableModuleCache = false;
			FAngelscriptInMemorySource InMem;
			InMem.VirtualPath = VirtualPath;
			InMem.SourceBytes.Append(Source.GetBytes().GetData(), Source.GetBytes().Num());
			Req.InMemorySources.Add(MoveTemp(InMem));

			FAngelscriptEngine Runtime;
			Runtime.Start(Req);

			FString Diag = Runtime.GetDiagnostic();
			bool bPassed = Runtime.IsReady();
			if (bPassed)
			{
				asIScriptEngine* Engine = Runtime.GetScriptEngine();
				TArray<asIScriptFunction*> ZeroArgFns;
				if (Engine)
				{
					const asUINT ModCount = Engine->GetModuleCount();
					for (asUINT M = 0; M < ModCount; ++M)
					{
						asIScriptModule* Mod = Engine->GetModuleByIndex(M);
						if (!Mod)
						{
							continue;
						}
						const asUINT FnCount = Mod->GetFunctionCount();
						for (asUINT F = 0; F < FnCount; ++F)
						{
							asIScriptFunction* Fn = Mod->GetFunctionByIndex(F);
							if (Fn && Fn->GetParamCount() == 0 && Fn->GetName() != nullptr && Fn->GetName()[0] != '$')
							{
								const char* Ns = Fn->GetNamespace();
								if ((Ns == nullptr || *Ns == '\0') && FCStringAnsi::Strcmp(Fn->GetName(), "StaticClass") != 0)
								{
									ZeroArgFns.Add(Fn);
								}
							}
						}
					}
				}

				const auto& Expectations = Case.GetVersionMeta().Expectations;
				if (!Expectations.IsEmpty())
				{
					for (const FAngelscriptTestExpectation& Exp : Expectations)
					{
						if (Exp.bIsProperty)
						{
							continue;
						}
						const auto Utf8Target = StringCast<ANSICHAR>(*Exp.Target);
						asIScriptFunction* Match = nullptr;
						for (asIScriptFunction* Fn : ZeroArgFns)
						{
							if (FCStringAnsi::Strcmp(Fn->GetName(), Utf8Target.Get()) == 0)
							{
								Match = Fn;
								break;
							}
						}
						if (!Match)
						{
							Diag = FString::Printf(TEXT("@expect target '%s' not found"), *Exp.Target);
							bPassed = false;
							break;
						}
						if (!ExecuteRuntimeFunction(Engine, Match, &Exp, bExpectRuntimeFail, Diag))
						{
							bPassed = false;
							break;
						}
					}
				}
				else if (bExpectRuntimeFail)
				{
					if (ZeroArgFns.IsEmpty())
					{
						Diag = TEXT("No 0-arg entry function found for RuntimeFail case");
						bPassed = false;
					}
					else
					{
						asIScriptFunction* Entry = ZeroArgFns.Last();
						for (asIScriptFunction* Fn : ZeroArgFns)
						{
							if (FCStringAnsi::Strcmp(Fn->GetName(), "ExerciseExpectedFailure") == 0
								|| FCStringAnsi::Strcmp(Fn->GetName(), "Run") == 0)
							{
								Entry = Fn;
								break;
							}
						}
						bPassed = ExecuteRuntimeFunction(Engine, Entry, nullptr, true, Diag);
					}
				}
				else
				{
					for (asIScriptFunction* Fn : ZeroArgFns)
					{
						if (!ExecuteRuntimeFunction(Engine, Fn, nullptr, false, Diag))
						{
							bPassed = false;
							break;
						}
					}
				}
			}

			Runtime.Stop();
			INFO("Key=" << TCHAR_TO_UTF8(*Key) << " Diag=" << TCHAR_TO_UTF8(*Diag.Left(240)));
			CHECK(bPassed);
		}

		CollectGarbage(RF_NoFlags, true);
	}
}

TEST_CASE("Authored.Language.RuntimeExecution.Positive", "[Authored][Language][RuntimeTest]")
{
	AuthoredLanguageRuntimeExecutionTests_Private::RunLanguageRuntimeCases(false);
}

TEST_CASE("Authored.Language.RuntimeExecution.RuntimeFail", "[Authored][Language][RuntimeTest][RuntimeFail]")
{
	AuthoredLanguageRuntimeExecutionTests_Private::RunLanguageRuntimeCases(true);
}
#endif // WITH_ANGELSCRIPT_TESTS
