// Verifies AngelscriptEditor core integration entry points use FAngelscriptRuntime safely.
#include "CQTest.h"
#include "ContentBrowser/AngelscriptContentBrowserDataSource.h"
#include "ContentBrowserDataFilter.h"
#include "Features/IModularFeatures.h"
#include "Runtime/AngelscriptRuntimeReloadService.h"
#include "SourceNavigation/AngelscriptSourceCodeNavigation.h"
#include "UObject/Package.h"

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

	TEST_METHOD(ContentBrowserDataSourceSafeWithoutLegacyEngine)
	{
		UAngelscriptContentBrowserDataSource* DataSource = NewObject<UAngelscriptContentBrowserDataSource>(GetTransientPackage());
		ASSERT_THAT(IsNotNull(DataSource));
		if (!DataSource) return;

		FContentBrowserDataFilter Filter;
		Filter.ItemTypeFilter = EContentBrowserItemTypeFilter::IncludeFiles;
		Filter.ItemCategoryFilter = EContentBrowserItemCategoryFilter::IncludeAssets;

		FContentBrowserDataClassFilter& ClassFilter = Filter.ExtraFilters.FindOrAddFilter<FContentBrowserDataClassFilter>();
		ClassFilter.ClassNamesToInclude.Add(UObject::StaticClass()->GetPathName());

		FContentBrowserDataCompiledFilter CompiledFilter;
		DataSource->CompileFilter(FName(TEXT("/")), Filter, CompiledFilter);

		int32 EnumeratedCount = 0;
		DataSource->EnumerateItemsMatchingFilter(CompiledFilter, [&EnumeratedCount](FContentBrowserItemData&&)
		{
			++EnumeratedCount;
			return true;
		});
		ASSERT_THAT(IsTrue(EnumeratedCount >= 0));
	}
};
}
#endif
