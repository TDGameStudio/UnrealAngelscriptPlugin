#include "BindTestHarness.h"

#include "Framework/Runner/AngelscriptTestCaseRunner.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AuthoredContainerTests_Private
{
	using namespace AngelscriptTest;
	using namespace AngelscriptTest::Runner;

	static void AssertSuiteReport(const FSuiteRunReport& Report)
	{
		INFO(TCHAR_TO_UTF8(*Report.BatchDiagnostic));
		REQUIRE(Report.bQuerySucceeded);
		REQUIRE(Report.bBatchCompiled);

		for (const FCaseRunResult& Res : Report.Results)
		{
			INFO(TCHAR_TO_UTF8(*FString::Printf(TEXT("[%s] %s"), *Res.CaseId, *Res.Diagnostic)));
			CHECK(Res.bPassed);
		}
	}

	static void RunContainerPositive(const TCHAR* ContainerName, const TCHAR* ExtraTopic = nullptr)
	{
		FAngelscriptTestCaseQuery Query;
		Query.RequiredTopics = { TEXT("Containers"), FString(ContainerName), TEXT("GameHost") };
		if (ExtraTopic != nullptr)
		{
			Query.RequiredTopics.Add(FString(ExtraTopic));
		}
		else
		{
			Query.RequiredTopics.Add(TEXT("Positive"));
		}
		Query.ExcludedTopics = { TEXT("CompileFail"), TEXT("RuntimeFail") };

		FHostConfig Host;
		Host.PackagePrefix = FString::Printf(TEXT("Cont_%s"), ContainerName);
		AssertSuiteReport(RunPositiveBatch(Query, Host));
	}

	static void RunContainerRuntimeFail(const TCHAR* ContainerName)
	{
		FAngelscriptTestCaseQuery Query;
		Query.RequiredTopics = { TEXT("Containers"), FString(ContainerName), TEXT("GameHost"), TEXT("RuntimeFail") };

		FHostConfig Host;
		Host.PackagePrefix = FString::Printf(TEXT("Cont_%s"), ContainerName);
		AssertSuiteReport(RunRuntimeFailBatch(Query, Host));
	}

	static void RunContainerCompileFail(const TCHAR* ContainerName)
	{
		FAngelscriptTestCaseQuery Query;
		Query.RequiredTopics = { TEXT("Containers"), FString(ContainerName), TEXT("GameHost"), TEXT("CompileFail") };

		FHostConfig Host;
		Host.PackagePrefix = FString::Printf(TEXT("Cont_%s"), ContainerName);
		AssertSuiteReport(RunCompileFailEach(Query, Host));
	}
}

#define REGISTER_AUTHORED_CONTAINER_SUITES(ContainerName) \
	TEST_CASE("Authored.Containers." #ContainerName ".Positive", "[Authored][Containers][" #ContainerName "][Positive]") \
	{ \
		AuthoredContainerTests_Private::RunContainerPositive(TEXT(#ContainerName)); \
	} \
	TEST_CASE("Authored.Containers." #ContainerName ".JIT", "[Authored][Containers][" #ContainerName "][JIT]") \
	{ \
		AuthoredContainerTests_Private::RunContainerPositive(TEXT(#ContainerName), TEXT("JIT")); \
	} \
	TEST_CASE("Authored.Containers." #ContainerName ".Advance", "[Authored][Containers][" #ContainerName "][Advance]") \
	{ \
		AuthoredContainerTests_Private::RunContainerPositive(TEXT(#ContainerName), TEXT("Advance")); \
	} \
	TEST_CASE("Authored.Containers." #ContainerName ".RoundTrip", "[Authored][Containers][" #ContainerName "][RoundTrip]") \
	{ \
		AuthoredContainerTests_Private::RunContainerPositive(TEXT(#ContainerName), TEXT("RoundTrip")); \
	} \
	TEST_CASE("Authored.Containers." #ContainerName ".RuntimeFail", "[Authored][Containers][" #ContainerName "][RuntimeFail]") \
	{ \
		AuthoredContainerTests_Private::RunContainerRuntimeFail(TEXT(#ContainerName)); \
	} \
	TEST_CASE("Authored.Containers." #ContainerName ".CompileFail", "[Authored][Containers][" #ContainerName "][CompileFail]") \
	{ \
		AuthoredContainerTests_Private::RunContainerCompileFail(TEXT(#ContainerName)); \
	}

REGISTER_AUTHORED_CONTAINER_SUITES(TArray)
REGISTER_AUTHORED_CONTAINER_SUITES(TMap)
REGISTER_AUTHORED_CONTAINER_SUITES(TSet)
REGISTER_AUTHORED_CONTAINER_SUITES(TOptional)
REGISTER_AUTHORED_CONTAINER_SUITES(TObjectPtr)
REGISTER_AUTHORED_CONTAINER_SUITES(TSoftObjectPtr)
REGISTER_AUTHORED_CONTAINER_SUITES(TWeakObjectPtr)
REGISTER_AUTHORED_CONTAINER_SUITES(TSubclassOf)
REGISTER_AUTHORED_CONTAINER_SUITES(SoftObjectPath)

#undef REGISTER_AUTHORED_CONTAINER_SUITES
#endif
