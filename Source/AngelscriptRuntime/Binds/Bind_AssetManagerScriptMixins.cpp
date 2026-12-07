#include "AngelscriptBinds.h"
#include "Core/FunctionCallers.h"

#include "FunctionLibraries/UAssetManagerMixinLibrary.h"

/**
 * UAssetManager generated-binding overrides.
 * +------------------------------------------------------------------------------------------+--------------------------------------------------------------------------------------------------------------------+
 * | AngelScript usage signature                                                              | Purpose / parameter notes                                                                                          |
 * +------------------------------------------------------------------------------------------+--------------------------------------------------------------------------------------------------------------------+
 * | void AssetManager.CallOrRegister_OnCompletedInitialScan(UObject Object, FName Function); | Invokes Object.Function after the initial scan, or immediately if scanning has already completed.                  |
 * |                                                                                          | @param Object Callback receiver. @param Function Reflected no-argument callback name.                              |
 * +------------------------------------------------------------------------------------------+--------------------------------------------------------------------------------------------------------------------+
 * | bool AssetManager.GetPrimaryAssetData(const FPrimaryAssetId& Id, FAssetData&out Data);   | Looks up already-scanned metadata. @param Id Primary asset identifier. @param Data Receives metadata.              |
 * +------------------------------------------------------------------------------------------+--------------------------------------------------------------------------------------------------------------------+
 * | UObject AssetManager.GetPrimaryAssetObject(const FPrimaryAssetId& Id);                   | Returns the loaded primary asset object, or null when it is not resident.                                          |
 * |                                                                                          | @param Id Primary asset identifier.                                                                                |
 * +------------------------------------------------------------------------------------------+--------------------------------------------------------------------------------------------------------------------+
 */

AS_FORCE_LINK const FAngelscriptBind Bind_AssetManagerScriptMixins(
	TEXT("AssetManagerScriptMixins.GeneratedOverrides"),
	EAngelscriptBindPhase::ExplicitBindings,
	[](FAngelscriptBinds& Binds)
	{
		if (Binds.IsSharedDefinitions()) return;
		// Detached reflection records these UFUNCTION wrappers and their dispatch.
		// The legacy function-map overrides apply only to direct Engine registration.
		if (Binds.IsRecording())
		{
			return;
		}

		// UHT cannot direct-bind these signatures. Install their exact entries in the
		// selected engine before GeneratedBindings installs reflective stubs.
		Binds.RegisterFunctionBindingForTarget(
			UAssetManagerMixinLibrary::StaticClass(),
			"CallOrRegister_OnCompletedInitialScan",
			{ERASE_FUNCTION_PTR(UAssetManagerMixinLibrary::CallOrRegister_OnCompletedInitialScan, (UAssetManager*, UObject*, const FName&), ERASE_ARGUMENT_PACK(void))});
		Binds.RegisterFunctionBindingForTarget(
			UAssetManagerMixinLibrary::StaticClass(),
			"GetPrimaryAssetData",
			{ERASE_FUNCTION_PTR(UAssetManagerMixinLibrary::GetPrimaryAssetData, (UAssetManager*, const FPrimaryAssetId&, FAssetData&), ERASE_ARGUMENT_PACK(bool))});
		Binds.RegisterFunctionBindingForTarget(
			UAssetManagerMixinLibrary::StaticClass(),
			"GetPrimaryAssetObject",
			{ERASE_FUNCTION_PTR(UAssetManagerMixinLibrary::GetPrimaryAssetObject, (UAssetManager*, const FPrimaryAssetId&), ERASE_ARGUMENT_PACK(UObject*))});
	});

AS_FORCE_LINK const FAngelscriptBind Bind_AssetManagerScriptMixins_Host(
	TEXT("AssetManagerScriptMixins.HostQueries"),
	EAngelscriptBindPhase::PostReflectionBindings,
	[](FAngelscriptBinds& Binds)
	{
		if (!Binds.IsSharedDefinitions()) return;

		auto AssetManager = Binds.ExistingClassForTarget("UAssetManager");
		AssetManager.Method("bool GetPrimaryAssetData(const FPrimaryAssetId& PrimaryAssetId, FAssetData&out AssetData)",
			&UAssetManagerMixinLibrary::GetPrimaryAssetData);
		AssetManager.Method("bool GetPrimaryAssetDataList(FPrimaryAssetType PrimaryAssetType, TArray<FAssetData>&out AssetDataList)",
			&UAssetManagerMixinLibrary::GetPrimaryAssetDataList);
		AssetManager.Method("UObject GetPrimaryAssetObject(const FPrimaryAssetId& PrimaryAssetId)",
			&UAssetManagerMixinLibrary::GetPrimaryAssetObject);
		AssetManager.Method("FPrimaryAssetId GetPrimaryAssetIdForObject(UObject Object)",
			&UAssetManagerMixinLibrary::GetPrimaryAssetIdForObject);
		AssetManager.Method("bool GetPrimaryAssetIdList(FPrimaryAssetType PrimaryAssetType, TArray<FPrimaryAssetId>&out PrimaryAssetIdList)",
			&UAssetManagerMixinLibrary::GetPrimaryAssetIdList);
		AssetManager.Method("void CallOrRegister_OnCompletedInitialScan(UObject Object, const FName& FunctionName)",
			&UAssetManagerMixinLibrary::CallOrRegister_OnCompletedInitialScan);
	});

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_AssetManagerScriptMixins() { return 1; } }
