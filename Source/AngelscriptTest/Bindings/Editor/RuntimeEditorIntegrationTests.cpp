// Verifies AngelscriptEditor core integration entry points use FAngelscriptEngine safely.
#include "CQTest.h"
#include "Features/IModularFeatures.h"
#include "Runtime/AngelscriptRuntimeReloadService.h"
#include "SourceNavigation/AngelscriptSourceCodeNavigation.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace RuntimeEditorIntegrationTestsPrivate
{
TEST_CLASS_WITH_FLAGS(Integration, "Angelscript.UnitTest.Editor",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(ReloadServiceFeatureIsRegisteredInEditor)
	{
		TArray<IAngelscriptRuntimeReloadService*> Services =
			IModularFeatures::Get().GetModularFeatureImplementations<IAngelscriptRuntimeReloadService>(
				IAngelscriptRuntimeReloadService::GetFeatureName());
		ASSERT_THAT(IsTrue(Services.Num() >= 1, TEXT("AngelscriptEditor should register IAngelscriptRuntimeReloadService on StartupModule")));
	}
};
}
#endif
