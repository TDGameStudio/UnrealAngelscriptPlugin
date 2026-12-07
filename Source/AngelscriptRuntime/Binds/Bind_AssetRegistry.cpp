#include "Bind_AssetRegistry.h"

#include "AngelscriptBinds.h"
#include "Helper_ToString.h"

/**
 * Asset data, top-level paths, registry queries, and formatter contribution.
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | AngelScript usage signature                                                                          | Purpose / parameter notes                                                                                        |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FSoftObjectPath AssetData.GetSoftObjectPath() const;                                                 | Returns the asset object path.                                                                                   |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FString AssetData.GetObjectPathString() const;                                                       | Returns the object path as text.                                                                                 |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool AssetData.IsInstanceOf(const UClass BaseClass, bool bResolveClass = false) const;               | Reports whether the asset class derives from BaseClass.                                                          |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FTopLevelAssetPath Path(const UObject AssetObject);                                                  | Constructs a top-level path from an object.                                                                      |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FTopLevelAssetPath Path(const FString& AssetPath);                                                   | Parses a top-level asset path.                                                                                   |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FTopLevelAssetPath Path(const FName& PackageName, const FName& AssetName);                           | Constructs from package and asset names.                                                                         |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool Path.IsValid() const;                                                                           | Reports whether both path names are valid.                                                                       |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool Path.IsNull() const;                                                                            | Reports whether the path is null.                                                                                |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | void Path.Reset();                                                                                   | Clears the path.                                                                                                 |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool bEqual = Left == Right;                                                                         | Compares top-level asset paths.                                                                                  |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | Path = AssetPath;                                                                                    | Assigns a parsed string path.                                                                                    |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool IAssetRegistry::IsLoadingAssets();                                                              | Reports whether initial asset discovery is active.                                                               |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool IAssetRegistry::HasAssets(const FName PackagePath, const bool bRecursive = false);              | Reports whether a package path contains assets.                                                                  |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool IAssetRegistry::GetAssetsByPackageName(FName PackageName,                                       | Finds assets in a package.                                                                                       |
 * |     TArray<FAssetData>& OutAssetData,                                                                | @param OutAssetData Receives matching assets.                                                                    |
 * |     bool bIncludeOnlyOnDiskAssets = false);                                                          |                                                                                                                  |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool IAssetRegistry::GetAssetsByPath(FName PackagePath,                                              | Finds assets below a package path.                                                                               |
 * |     TArray<FAssetData>& OutAssetData,                                                                | @param OutAssetData Receives matching assets.                                                                    |
 * |     bool bRecursive = false,                                                                         |                                                                                                                  |
 * |     bool bIncludeOnlyOnDiskAssets = false);                                                          |                                                                                                                  |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool IAssetRegistry::GetAssetsByClass(const FTopLevelAssetPath& ClassPath,                           | Finds assets by class.                                                                                           |
 * |     TArray<FAssetData>& OutAssetData,                                                                | @param OutAssetData Receives matching assets.                                                                    |
 * |     bool bSearchSubClasses = false);                                                                 |                                                                                                                  |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | void IAssetRegistry::GetBlueprintCDOsByParentClass(UClass Class, TArray<UObject>& OutAssets);        | Finds Blueprint CDOs derived from a class.                                                                       |
 * |                                                                                                      | @param OutAssets Receives matching CDOs.                                                                         |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | void IAssetRegistry::GetWidgetBlueprintCDOsByParentClass(UClass Class, TArray<UObject>& OutAssets);  | Editor-only widget Blueprint variant.                                                                            |
 * |                                                                                                      | @param OutAssets Receives matching CDOs.                                                                         |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool IAssetRegistry::GetAssetsByTags(const TArray<FName>& AssetTags,                                 | Finds assets containing requested tags.                                                                          |
 * |     TArray<FAssetData>& OutAssetData);                                                               | @param OutAssetData Receives matching assets.                                                                    |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FAssetData IAssetRegistry::GetAssetByObjectPath(const FSoftObjectPath& ObjectPath,                   | Returns asset data for an object path.                                                                           |
 * |     bool bIncludeOnlyOnDiskAssets = false);                                                          |                                                                                                                  |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool IAssetRegistry::GetAllAssets(TArray<FAssetData>& OutAssetData,                                  | Returns every known asset.                                                                                       |
 * |     bool bIncludeOnlyOnDiskAssets = false);                                                          | @param OutAssetData Receives asset data.                                                                         |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool IAssetRegistry::GetAssets(const FARFilter& Filter,                                              | Runs an asset-registry filter.                                                                                   |
 * |     TArray<FAssetData>& OutAssetData,                                                                | @param OutAssetData Receives matching assets.                                                                    |
 * |     bool bSkipARFilteredAssets = true);                                                              |                                                                                                                  |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool IAssetRegistry::GetDependencies(FName PackageName,                                              | Finds package dependencies.                                                                                      |
 * |     const FAssetRegistryDependencyOptions& DependencyOptions,                                        | @param OutDependencies Receives dependency package names.                                                        |
 * |     TArray<FName>& OutDependencies);                                                                 |                                                                                                                  |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool IAssetRegistry::GetReferencers(FName PackageName,                                               | Finds package referencers.                                                                                       |
 * |     const FAssetRegistryDependencyOptions& ReferenceOptions,                                         | @param OutReferencers Receives referencing package names.                                                        |
 * |     TArray<FName>& OutReferencers);                                                                  |                                                                                                                  |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | void IAssetRegistry::GetDerivedClassNames(const TArray<FTopLevelAssetPath>& ClassNames,              | Expands derived class paths.                                                                                     |
 * |     const TSet<FTopLevelAssetPath>& ExcludedClassNames,                                              | @param OutDerivedClassNames Receives derived classes.                                                            |
 * |     TSet<FTopLevelAssetPath>&OutDerivedClassNames);                                                  |                                                                                                                  |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool IAssetRegistry::GetGeneratedClassName(const FAssetData& AssetData,                              | Reads a Blueprint generated-class path.                                                                          |
 * |     FTopLevelAssetPath& OutGeneratedClassName);                                                      | @param OutGeneratedClassName Receives the generated class path.                                                  |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | void IAssetRegistry::AssetCreated(UObject NewAsset);                                                 | Notifies the registry that an asset was created.                                                                 |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | void IAssetRegistry::LoadAllBlueprintsUnderPath(FName PathToLoadFrom,                                | Loads Blueprint assets below a path, optionally filtered by filename regex.                                      |
 * |     FString OptionalFileIncludeRegex = "");                                                          |                                                                                                                  |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FString Text = f"{Path}";                                                                            | Formats the top-level asset path through the shared formatter contribution.                                      |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 */

AS_FORCE_LINK const FAngelscriptBind Bind_AssetRegistry_ToStringContribution(
	TEXT("AssetRegistry.TopLevelAssetPathToStringContribution"),
	EAngelscriptBindPhase::TypeInfrastructure,
	[](FAngelscriptBinds& Binds)
	{
		FToStringHelper::Register(
			Binds,
			TEXT("FTopLevelAssetPath"),
			&FAngelscriptAssetRegistryBinds::AppendTopLevelAssetPathToString);
	});

namespace
{
	void BindAssetRegistryNamespaceFunctions(FAngelscriptBinds& Binds)
	{
		FAngelscriptBinds::FNamespace Namespace(Binds, "IAssetRegistry");
		Binds.BindGlobalFunctionForTarget("bool IsLoadingAssets()", &FAngelscriptAssetRegistryBinds::IsLoadingAssets);
		Binds.BindGlobalFunctionForTarget(
			"bool HasAssets(const FName PackagePath, const bool bRecursive = false)",
			&FAngelscriptAssetRegistryBinds::HasAssets);
		Binds.BindGlobalFunctionForTarget(
			"bool GetAssetsByPackageName(FName PackageName, TArray<FAssetData>& OutAssetData, bool bIncludeOnlyOnDiskAssets = false)",
			&FAngelscriptAssetRegistryBinds::GetAssetsByPackageName);
		Binds.BindGlobalFunctionForTarget(
			"bool GetAssetsByPath(FName PackagePath, TArray<FAssetData>& OutAssetData, bool bRecursive = false, bool bIncludeOnlyOnDiskAssets = false)",
			&FAngelscriptAssetRegistryBinds::GetAssetsByPath);
		Binds.BindGlobalFunctionForTarget(
			"bool GetAssetsByClass(const FTopLevelAssetPath& ClassPath, TArray<FAssetData>& OutAssetData, bool bSearchSubClasses = false)",
			&FAngelscriptAssetRegistryBinds::GetAssetsByClass);
		Binds.BindGlobalFunctionForTarget(
			"void GetBlueprintCDOsByParentClass(UClass Class, TArray<UObject>& OutAssets)",
			&FAngelscriptAssetRegistryBinds::GetBlueprintCDOsByParentClass);
#if WITH_EDITOR
		Binds.BindGlobalFunctionForTarget(
			"void GetWidgetBlueprintCDOsByParentClass(UClass Class, TArray<UObject>& OutAssets)",
			&FAngelscriptAssetRegistryBinds::GetWidgetBlueprintCDOsByParentClass);
#endif
		Binds.BindGlobalFunctionForTarget(
			"bool GetAssetsByTags(const TArray<FName>& AssetTags, TArray<FAssetData>& OutAssetData)",
			&FAngelscriptAssetRegistryBinds::GetAssetsByTags);
		Binds.BindGlobalFunctionForTarget(
			"FAssetData GetAssetByObjectPath(const FSoftObjectPath& ObjectPath, bool bIncludeOnlyOnDiskAssets = false)",
			&FAngelscriptAssetRegistryBinds::GetAssetByObjectPath);
		Binds.BindGlobalFunctionForTarget(
			"bool GetAllAssets(TArray<FAssetData>& OutAssetData, bool bIncludeOnlyOnDiskAssets = false)",
			&FAngelscriptAssetRegistryBinds::GetAllAssets);
		Binds.BindGlobalFunctionForTarget(
			"bool GetAssets(const FARFilter& Filter, TArray<FAssetData>& OutAssetData, bool bSkipARFilteredAssets = true)",
			&FAngelscriptAssetRegistryBinds::GetAssets);
		Binds.BindGlobalFunctionForTarget(
			"bool GetDependencies(FName PackageName, const FAssetRegistryDependencyOptions& DependencyOptions, TArray<FName>& OutDependencies)",
			&FAngelscriptAssetRegistryBinds::GetDependencies);
		Binds.BindGlobalFunctionForTarget(
			"bool GetReferencers(FName PackageName, const FAssetRegistryDependencyOptions& ReferenceOptions, TArray<FName>& OutReferencers)",
			&FAngelscriptAssetRegistryBinds::GetReferencers);
		Binds.BindGlobalFunctionForTarget(
			"void GetDerivedClassNames(const TArray<FTopLevelAssetPath>& ClassNames, const TSet<FTopLevelAssetPath>& ExcludedClassNames, TSet<FTopLevelAssetPath>&OutDerivedClassNames)",
			&FAngelscriptAssetRegistryBinds::GetDerivedClassNames);
		Binds.BindGlobalFunctionForTarget(
			"bool GetGeneratedClassName(const FAssetData& AssetData, FTopLevelAssetPath& OutGeneratedClassName)",
			&FAngelscriptAssetRegistryBinds::GetGeneratedClassName);
		Binds.BindGlobalFunctionForTarget("void AssetCreated(UObject NewAsset)", &FAngelscriptAssetRegistryBinds::AssetCreated);
		Binds.BindGlobalFunctionForTarget(
			"void LoadAllBlueprintsUnderPath(FName PathToLoadFrom, FString OptionalFileIncludeRegex = \"\")",
			&FAngelscriptAssetRegistryBinds::LoadAllBlueprintsUnderPath);
	}

	UObject* GetAssetDataAsset(const FAssetData* AssetData)
	{
		return AssetData->GetAsset();
	}

	void BindAssetDataPaths(FAngelscriptBinds& AssetData)
	{
		AssetData.Method("FSoftObjectPath GetSoftObjectPath() const", METHOD_TRIVIAL(FAssetData, GetSoftObjectPath));
		AssetData.Method("FString GetObjectPathString() const", METHOD_TRIVIAL(FAssetData, GetObjectPathString));
		AssetData.Method(
			"bool IsInstanceOf(const UClass BaseClass, bool bResolveClass = false) const",
			&FAngelscriptAssetRegistryBinds::IsAssetDataInstanceOf);
	}

	FString TopLevelAssetPathToString(const FTopLevelAssetPath* Path)
	{
		return Path->ToString();
	}

	void BindTopLevelAssetPath(FAngelscriptBinds& Binds)
	{
		auto Path = Binds.ExistingClassForTarget<FTopLevelAssetPath>("FTopLevelAssetPath");
		Path.Constructor("void f(const UObject AssetObject)",
			&FAngelscriptAssetRegistryBinds::ConstructTopLevelAssetPathFromObject);
		Path.Constructor("void f(const FString& AssetPath)",
			&FAngelscriptAssetRegistryBinds::ConstructTopLevelAssetPathFromString);
		Path.Constructor("void f(const FName& PackageName, const FName& AssetName)",
			&FAngelscriptAssetRegistryBinds::ConstructTopLevelAssetPathFromNames);
		Path.Method("bool IsValid() const", &FTopLevelAssetPath::IsValid);
		Path.Method("bool IsNull() const", &FTopLevelAssetPath::IsNull);
		Path.Method("void Reset()", &FTopLevelAssetPath::Reset);
		Path.Method("bool opEquals(const FTopLevelAssetPath& Other) const", &FTopLevelAssetPath::operator==);
		Path.Method("uint GetHash() const", &FAngelscriptAssetRegistryBinds::GetTopLevelAssetPathHash);
		Path.Method("FTopLevelAssetPath& opAssign(const FString& AssetPath)",
			&FAngelscriptAssetRegistryBinds::AssignTopLevelAssetPath);
		if (Binds.IsSharedDefinitions())
		{
			Path.Method("FString ToString() const", &TopLevelAssetPathToString);
		}
	}
}

AS_FORCE_LINK const FAngelscriptBind Bind_AssetRegistry_HostQueries(
	TEXT("AssetRegistry.HostQueries"),
	// TArray<FAssetData> needs the reflected struct's copy and destruction behaviors.
	EAngelscriptBindPhase::PostReflectionBindings,
	[](FAngelscriptBinds& Binds)
	{
		if (!Binds.IsSharedDefinitions()) return;
		auto AssetData = Binds.ExistingClassForTarget("FAssetData");
		BindAssetDataPaths(AssetData);
		AssetData.Method("UObject GetAsset() const", &GetAssetDataAsset);
		AssetData.Property("FName AssetName", &FAssetData::AssetName);
		AssetData.Property("FName PackageName", &FAssetData::PackageName);
		AssetData.Property("FName PackagePath", &FAssetData::PackagePath);
		AssetData.Property("FTopLevelAssetPath AssetClassPath", &FAssetData::AssetClassPath);

		auto ARFilter = Binds.ExistingClassForTarget("FARFilter");
		ARFilter.Property("TArray<FName> PackageNames", &FARFilter::PackageNames);
		ARFilter.Property("TArray<FName> PackagePaths", &FARFilter::PackagePaths);
		ARFilter.Property("TArray<FTopLevelAssetPath> ClassPaths", &FARFilter::ClassPaths);
		ARFilter.Property("bool bRecursivePaths", &FARFilter::bRecursivePaths);
		ARFilter.Property("bool bRecursiveClasses", &FARFilter::bRecursiveClasses);

		auto DependencyOptions = Binds.ExistingClassForTarget("FAssetRegistryDependencyOptions");
		DependencyOptions.Property("bool bIncludeSoftPackageReferences", &FAssetRegistryDependencyOptions::bIncludeSoftPackageReferences);
		DependencyOptions.Property("bool bIncludeHardPackageReferences", &FAssetRegistryDependencyOptions::bIncludeHardPackageReferences);
		DependencyOptions.Property("bool bIncludeSearchableNames", &FAssetRegistryDependencyOptions::bIncludeSearchableNames);
		DependencyOptions.Property("bool bIncludeSoftManagementReferences", &FAssetRegistryDependencyOptions::bIncludeSoftManagementReferences);
		DependencyOptions.Property("bool bIncludeHardManagementReferences", &FAssetRegistryDependencyOptions::bIncludeHardManagementReferences);

		BindTopLevelAssetPath(Binds);
		BindAssetRegistryNamespaceFunctions(Binds);
	});

AS_FORCE_LINK const FAngelscriptBind Bind_AssetRegistry(
	TEXT("AssetRegistry.Manual"),
	EAngelscriptBindPhase::ExplicitBindings,
	[](FAngelscriptBinds& Binds)
	{
		if (Binds.IsSharedDefinitions()) return;
		auto AssetDataType = Binds.ExistingClassForTarget("FAssetData");
		BindAssetDataPaths(AssetDataType);
		BindTopLevelAssetPath(Binds);
		BindAssetRegistryNamespaceFunctions(Binds);
	});

uint32 FAngelscriptAssetRegistryBinds::GetTopLevelAssetPathHash(const FTopLevelAssetPath* Self)
{
	return GetTypeHash(*Self);
}

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_AssetRegistry() { return 1; } }
