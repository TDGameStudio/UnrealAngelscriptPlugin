#include "Core/AngelscriptEditorCodeModeHook.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SceneComponent.h"
#include "ContentBrowserModule.h"
#include "Core/AngelscriptApiSearch.h"
#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptEngine.h"
#include "Editor.h"
#include "Editor/Transactor.h"
#include "Engine/Blueprint.h"
#include "Engine/DataTable.h"
#include "Engine/Selection.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "FileHelpers.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Actor.h"
#include "HAL/CriticalSection.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "IContentBrowserSingleton.h"
#include "ImageUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "NavigationSystem.h"
#include "ScopedTransaction.h"
#include "UObject/ObjectRedirector.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

namespace AngelscriptEditorCodeModeHook_Private
{
	static FCriticalSection GFixturePackageLock;
	static TArray<TWeakObjectPtr<UPackage>> GTrackedFixturePackages;

	class FEditorTransactionScopeGuard final : public IAngelscriptCodeModeScopeGuard
	{
	public:
		explicit FEditorTransactionScopeGuard(const FText& Description)
			: Transaction(Description)
		{
		}

		virtual void OnExecutionFailed() override
		{
			Transaction.Cancel();
		}

	private:
		FScopedTransaction Transaction;
	};

	static UWorld* GetActiveEditorWorld()
	{
		if (GEditor == nullptr)
		{
			return nullptr;
		}
		return GEditor->GetEditorWorldContext().World();
	}

	static bool EditorModifyImpl(UObject* Object)
	{
		if (Object == nullptr)
		{
			return false;
		}
		const bool bModified = Object->Modify();
		if (AActor* Actor = Cast<AActor>(Object))
		{
			if (USceneComponent* Root = Actor->GetRootComponent())
			{
				Root->Modify();
			}
		}
		return bModified;
	}

	static bool EditorUndoImpl()
	{
		if (GEditor == nullptr || GEditor->Trans == nullptr)
		{
			return false;
		}
		return GEditor->UndoTransaction(false);
	}

	static int32 EditorGetUndoQueueLengthImpl()
	{
		if (GEditor == nullptr || GEditor->Trans == nullptr)
		{
			return 0;
		}
		return GEditor->Trans->GetQueueLength();
	}

	static void EditorResetTransactionsImpl()
	{
		if (GEditor != nullptr && GEditor->Trans != nullptr)
		{
			GEditor->Trans->Reset(FText::GetEmpty());
		}
	}

	static UWorld* EditorNewTransientLevelImpl()
	{
		if (GEditor == nullptr)
		{
			return nullptr;
		}
		UWorld* NewWorld = GEditor->NewMap(/*bIsPartitionedWorld=*/false);
		FAngelscriptCodeModeRunner::SetActiveWorld(NewWorld);
		return NewWorld;
	}

	static FString EditorGetCurrentLevelNameImpl()
	{
		UWorld* World = GetActiveEditorWorld();
		return World != nullptr ? World->GetMapName() : FString();
	}

	static UWorld* EditorGetPieWorldImpl()
	{
		if (GEditor == nullptr)
		{
			return nullptr;
		}
		return GEditor->PlayWorld;
	}

	static TArray<AActor*> EditorGetSelectedActorsImpl()
	{
		TArray<AActor*> OutActors;
		if (GEditor == nullptr || GEditor->GetSelectedActors() == nullptr)
		{
			return OutActors;
		}
		for (FSelectionIterator It(*GEditor->GetSelectedActors()); It; ++It)
		{
			if (AActor* Actor = Cast<AActor>(*It))
			{
				OutActors.Add(Actor);
			}
		}
		return OutActors;
	}

	static int32 EditorSetSelectedActorsImpl(const TArray<AActor*>& Actors)
	{
		if (GEditor == nullptr)
		{
			return 0;
		}
		GEditor->SelectNone(false, true, false);
		int32 Count = 0;
		for (AActor* Actor : Actors)
		{
			if (IsValid(Actor))
			{
				GEditor->SelectActor(Actor, true, false, true);
				++Count;
			}
		}
		return Count;
	}

	static void EditorClearSelectionImpl()
	{
		if (GEditor != nullptr)
		{
			GEditor->SelectNone(false, true, false);
		}
	}

	static TArray<FString> EditorGetSelectedAssetsImpl()
	{
		TArray<FString> OutPaths;
		if (!FSlateApplication::IsInitialized() || !FModuleManager::Get().IsModuleLoaded("ContentBrowser"))
		{
			return OutPaths;
		}
		FContentBrowserModule& ContentBrowserModule = FModuleManager::GetModuleChecked<FContentBrowserModule>("ContentBrowser");
		TArray<FAssetData> SelectedAssets;
		ContentBrowserModule.Get().GetSelectedAssets(SelectedAssets);
		for (const FAssetData& Data : SelectedAssets)
		{
			OutPaths.Add(Data.GetObjectPathString());
		}
		return OutPaths;
	}

	static TArray<FString> EditorGetDirtyPackageNamesImpl()
	{
		TArray<FString> OutNames;
		TArray<UPackage*> DirtyPackages;
		FEditorFileUtils::GetDirtyWorldPackages(DirtyPackages);
		FEditorFileUtils::GetDirtyContentPackages(DirtyPackages);
		for (UPackage* Pkg : DirtyPackages)
		{
			if (Pkg != nullptr)
			{
				OutNames.AddUnique(Pkg->GetName());
			}
		}
		OutNames.Sort();
		return OutNames;
	}

	static UPackage* CreateTrackedFixturePackage(const FString& AssetName)
	{
		FString CleanName = AssetName;
		CleanName.TrimStartAndEndInline();
		CleanName.ReplaceInline(TEXT("\\"), TEXT("/"));
		while (CleanName.StartsWith(TEXT("/")))
		{
			CleanName.RightChopInline(1);
		}
		if (CleanName.IsEmpty())
		{
			CleanName = TEXT("FixtureAsset");
		}
		if (CleanName.Contains(TEXT("..")) || CleanName.Contains(TEXT(":")) || CleanName.Contains(TEXT(".")))
		{
			return nullptr;
		}
		const FString PackageName = FString::Printf(TEXT("/Game/__CodeModeFixtures/%s"), *CleanName);
		if (!FPackageName::IsValidLongPackageName(PackageName))
		{
			return nullptr;
		}
		UPackage* Package = CreatePackage(*PackageName);
		if (Package != nullptr)
		{
			Package->FullyLoad();
			FScopeLock Lock(&GFixturePackageLock);
			GTrackedFixturePackages.AddUnique(Package);
		}
		return Package;
	}

	static UDataTable* EditorCreateFixtureDataTableImpl(const FString& AssetName)
	{
		UPackage* Package = CreateTrackedFixturePackage(AssetName);
		if (Package == nullptr)
		{
			return nullptr;
		}
		const FName ObjName(*FPaths::GetCleanFilename(Package->GetName()));
		UDataTable* Table = NewObject<UDataTable>(Package, ObjName, RF_Public | RF_Standalone);
		if (Table != nullptr)
		{
			Table->RowStruct = FTableRowBase::StaticStruct();
			FAssetRegistryModule::AssetCreated(Table);
			Package->ClearDirtyFlag();
		}
		return Table;
	}

	static UMaterialInstanceConstant* EditorCreateFixtureMaterialInstanceImpl(
		const FString& AssetName,
		UMaterialInterface* ParentMaterial)
	{
		UPackage* Package = CreateTrackedFixturePackage(AssetName);
		if (Package == nullptr)
		{
			return nullptr;
		}
		if (ParentMaterial == nullptr)
		{
			ParentMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/DefaultMaterial.DefaultMaterial"));
		}
		const FName ObjName(*FPaths::GetCleanFilename(Package->GetName()));
		UMaterialInstanceConstant* MIC = NewObject<UMaterialInstanceConstant>(Package, ObjName, RF_Public | RF_Standalone);
		if (MIC != nullptr)
		{
			MIC->SetParentEditorOnly(ParentMaterial);
			MIC->PostEditChange();
			FAssetRegistryModule::AssetCreated(MIC);
			Package->ClearDirtyFlag();
		}
		return MIC;
	}

	static UBlueprint* EditorCreateFixtureBlueprintImpl(const FString& AssetName, UClass* ParentClass)
	{
		UPackage* Package = CreateTrackedFixturePackage(AssetName);
		if (Package == nullptr)
		{
			return nullptr;
		}
		UClass* EffectiveParent = ParentClass != nullptr ? ParentClass : AActor::StaticClass();
		const FName ObjName(*FPaths::GetCleanFilename(Package->GetName()));
		UBlueprint* BP = FKismetEditorUtilities::CreateBlueprint(
			EffectiveParent,
			Package,
			ObjName,
			BPTYPE_Normal,
			UBlueprint::StaticClass(),
			UBlueprintGeneratedClass::StaticClass());
		if (BP != nullptr)
		{
			FAssetRegistryModule::AssetCreated(BP);
			Package->ClearDirtyFlag();
		}
		return BP;
	}

	static UObjectRedirector* EditorCreateFixtureRedirectorImpl(const FString& AssetName, UObject* DestinationObject)
	{
		UPackage* Package = CreateTrackedFixturePackage(AssetName);
		if (Package == nullptr)
		{
			return nullptr;
		}
		const FName ObjName(*FPaths::GetCleanFilename(Package->GetName()));
		UObjectRedirector* Redirector = NewObject<UObjectRedirector>(Package, ObjName, RF_Public | RF_Standalone);
		if (Redirector != nullptr)
		{
			Redirector->DestinationObject = DestinationObject;
			FAssetRegistryModule::AssetCreated(Redirector);
			Package->ClearDirtyFlag();
		}
		return Redirector;
	}

	static int32 EditorCleanupFixturePackagesImpl()
	{
		return FAngelscriptEditorCodeModeHook::CleanupTrackedFixturePackages();
	}

	static bool EditorBuildNavigationSyncImpl(UWorld* World)
	{
		UWorld* TargetWorld = World != nullptr ? World : GetActiveEditorWorld();
		if (TargetWorld == nullptr)
		{
			return false;
		}
		UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(TargetWorld);
		if (NavSys == nullptr)
		{
			return false;
		}
		NavSys->Build();
		return true;
	}

	static FString EditorCaptureViewportScreenshotImpl(
		const FString& RelativePngPath,
		int32 Width,
		int32 Height,
		const FVector& CamLoc,
		const FRotator& CamRot,
		float Fov)
	{
		FString FullPath;
		FString PathErr;
		const FString ArtifactRoot = FAngelscriptCodeModeRunner::GetActiveArtifactRootDir();
		if (!FAngelscriptCodeModeRunner::TryResolveSafeArtifactPath(ArtifactRoot, RelativePngPath, FullPath, &PathErr))
		{
			return FString::Printf(TEXT("{\"captured\":false,\"reason\":\"InvalidPath\",\"detail\":\"%s\"}"), *PathErr.ReplaceCharWithEscapedChar());
		}

		if (!FApp::CanEverRender())
		{
			return TEXT("{\"captured\":false,\"reason\":\"NullRHI\"}");
		}

		UWorld* World = GetActiveEditorWorld();
		if (World == nullptr)
		{
			return TEXT("{\"captured\":false,\"reason\":\"NoEditorWorld\"}");
		}

		const int32 ClampedW = FMath::Clamp(Width, 64, 2048);
		const int32 ClampedH = FMath::Clamp(Height, 64, 2048);

		UTextureRenderTarget2D* RenderTarget = NewObject<UTextureRenderTarget2D>(GetTransientPackage());
		RenderTarget->RenderTargetFormat = RTF_RGBA8;
		RenderTarget->InitAutoFormat(ClampedW, ClampedH);
		RenderTarget->UpdateResourceImmediate(true);

		FActorSpawnParameters SpawnParams;
		SpawnParams.ObjectFlags |= RF_Transient;
		AActor* TempCamActor = World->SpawnActor<AActor>(AActor::StaticClass(), CamLoc, CamRot, SpawnParams);
		if (TempCamActor == nullptr)
		{
			return TEXT("{\"captured\":false,\"reason\":\"SpawnCaptureActorFailed\"}");
		}

		USceneCaptureComponent2D* CaptureComp = NewObject<USceneCaptureComponent2D>(TempCamActor);
		CaptureComp->TextureTarget = RenderTarget;
		CaptureComp->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
		CaptureComp->bCaptureEveryFrame = false;
		CaptureComp->bCaptureOnMovement = false;
		CaptureComp->FOVAngle = FMath::Clamp(Fov, 20.0f, 140.0f);
		CaptureComp->SetWorldLocationAndRotation(CamLoc, CamRot);
		TempCamActor->SetRootComponent(CaptureComp);
		CaptureComp->RegisterComponent();
		CaptureComp->CaptureScene();

		TArray<FColor> Pixels;
		FTextureRenderTargetResource* RTResource = RenderTarget->GameThread_GetRenderTargetResource();
		bool bReadOk = false;
		if (RTResource != nullptr)
		{
			bReadOk = RTResource->ReadPixels(Pixels);
		}
		TempCamActor->Destroy();

		if (!bReadOk || Pixels.Num() != ClampedW * ClampedH)
		{
			return TEXT("{\"captured\":false,\"reason\":\"ReadPixelsFailed\"}");
		}

		// Compute luminance variance to detect blank/all-black captures
		double Sum = 0.0;
		double SumSq = 0.0;
		for (const FColor& Px : Pixels)
		{
			const double Lum = 0.2126 * Px.R + 0.7152 * Px.G + 0.0722 * Px.B;
			Sum += Lum;
			SumSq += Lum * Lum;
		}
		const double Count = static_cast<double>(Pixels.Num());
		const double Mean = Sum / Count;
		const double Variance = FMath::Max(0.0, (SumSq / Count) - (Mean * Mean));
		const bool bNonBlank = Variance > 1.0;

		TArray64<uint8> CompressedPng;
		FImageUtils::PNGCompressImageArray(ClampedW, ClampedH, Pixels, CompressedPng);
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(FullPath), true);
		const bool bSaved = FFileHelper::SaveArrayToFile(CompressedPng, *FullPath);
		if (!bSaved)
		{
			return TEXT("{\"captured\":false,\"reason\":\"SavePngFailed\"}");
		}

		FAngelscriptCodeModeRunner::RecordWrittenArtifact(FullPath);
		return FString::Printf(
			TEXT("{\"captured\":true,\"path\":\"%s\",\"width\":%d,\"height\":%d,\"nonBlank\":%s,\"variance\":%.2f}"),
			*FullPath.Replace(TEXT("\\"), TEXT("/")),
			ClampedW,
			ClampedH,
			bNonBlank ? TEXT("true") : TEXT("false"),
			Variance);
	}

	static FString EditorCaptureViewportScreenshotDefaultImpl(
		const FString& RelativePngPath,
		int32 Width,
		int32 Height)
	{
		return EditorCaptureViewportScreenshotImpl(
			RelativePngPath,
			Width,
			Height,
			FVector(-500.0, 0.0, 250.0),
			FRotator(-20.0, 0.0, 0.0),
			90.0f);
	}

	static const FAngelscriptBind GCodeModeEditorNamespaceBind(
		TEXT("CodeMode.Editor.Namespace"),
		EAngelscriptBindPhase::PostReflectionBindings,
		[](FAngelscriptBinds& Binds)
		{
			FAngelscriptBinds::FNamespace Ns(Binds, "CodeMode::Editor");
			Binds.BindGlobalFunctionForTarget("bool Modify(UObject Object)", FUNC(EditorModifyImpl));
			Binds.BindGlobalFunctionForTarget("bool Undo()", FUNC(EditorUndoImpl));
			Binds.BindGlobalFunctionForTarget("int32 GetUndoQueueLength()", FUNC(EditorGetUndoQueueLengthImpl));
			Binds.BindGlobalFunctionForTarget("void ResetTransactions()", FUNC(EditorResetTransactionsImpl));
			Binds.BindGlobalFunctionForTarget("UWorld NewTransientLevel()", FUNC(EditorNewTransientLevelImpl));
			Binds.BindGlobalFunctionForTarget("FString GetCurrentLevelName()", FUNC(EditorGetCurrentLevelNameImpl));
			Binds.BindGlobalFunctionForTarget("UWorld GetPieWorld()", FUNC(EditorGetPieWorldImpl));
			Binds.BindGlobalFunctionForTarget("TArray<AActor> GetSelectedActors()", FUNC(EditorGetSelectedActorsImpl));
			Binds.BindGlobalFunctionForTarget("int32 SetSelectedActors(const TArray<AActor>& Actors)", FUNC(EditorSetSelectedActorsImpl));
			Binds.BindGlobalFunctionForTarget("void ClearSelection()", FUNC(EditorClearSelectionImpl));
			Binds.BindGlobalFunctionForTarget("TArray<FString> GetSelectedAssets()", FUNC(EditorGetSelectedAssetsImpl));
			Binds.BindGlobalFunctionForTarget("TArray<FString> GetDirtyPackageNames()", FUNC(EditorGetDirtyPackageNamesImpl));
			Binds.BindGlobalFunctionForTarget("UDataTable CreateFixtureDataTable(const FString& AssetName)", FUNC(EditorCreateFixtureDataTableImpl));
			Binds.BindGlobalFunctionForTarget("UMaterialInstanceConstant CreateFixtureMaterialInstance(const FString& AssetName, UMaterialInterface ParentMaterial = nullptr)", FUNC(EditorCreateFixtureMaterialInstanceImpl));
			Binds.BindGlobalFunctionForTarget("UBlueprint CreateFixtureBlueprint(const FString& AssetName, UClass ParentClass = nullptr)", FUNC(EditorCreateFixtureBlueprintImpl));
			Binds.BindGlobalFunctionForTarget("UObjectRedirector CreateFixtureRedirector(const FString& AssetName, UObject DestinationObject = nullptr)", FUNC(EditorCreateFixtureRedirectorImpl));
			Binds.BindGlobalFunctionForTarget("int32 CleanupFixturePackages()", FUNC(EditorCleanupFixturePackagesImpl));
			Binds.BindGlobalFunctionForTarget("bool BuildNavigationSync(UWorld World = nullptr)", FUNC(EditorBuildNavigationSyncImpl));
			Binds.BindGlobalFunctionForTarget(
				"FString CaptureViewportScreenshot(const FString& RelativePngPath, int32 Width = 1280, int32 Height = 720)",
				FUNC(EditorCaptureViewportScreenshotDefaultImpl));
			Binds.BindGlobalFunctionForTarget(
				"FString CaptureViewportScreenshotFromPose(const FString& RelativePngPath, int32 Width, int32 Height, const FVector& CamLoc, const FRotator& CamRot, float32 Fov = 90.0f)",
				FUNC(EditorCaptureViewportScreenshotImpl));
		});

	static FAngelscriptEngine* ResolveActiveEngine()
	{
		FAngelscriptEngine* Engine = FAngelscriptEngine::TryGetCurrentEngine();
		if (Engine == nullptr && FAngelscriptEngine::IsInitialized())
		{
			Engine = &FAngelscriptEngine::Get();
		}
		return Engine;
	}

	static void ExecuteCodeModeEvalCommand(const TArray<FString>& Args, FOutputDevice& OutputDevice)
	{
		if (Args.IsEmpty())
		{
			OutputDevice.Logf(TEXT("Usage: as.CodeMode.Exec <statements>"));
			return;
		}
		FAngelscriptEngine* Engine = ResolveActiveEngine();
		if (Engine == nullptr)
		{
			OutputDevice.Logf(TEXT("as.CodeMode.Exec failed: Angelscript engine is not initialized."));
			return;
		}
		const FString Joined = FString::Join(Args, TEXT(" "));
		FAngelscriptCodeModeRequest Req = FAngelscriptCodeModeRequest::ForCodeMode(Joined);
		Req.WorldContextObject = GetActiveEditorWorld();
		const FAngelscriptCodeModeResult Res = FAngelscriptCodeModeRunner::Execute(*Engine, Req);
		OutputDevice.Logf(TEXT("CodeMode Exec %s [%.2fms]: %s"),
			Res.bSucceeded ? TEXT("OK") : TEXT("FAILED"),
			Res.TotalMs,
			Res.bSucceeded ? *Res.ResultPayload : *Res.ErrorMessage);
	}

	static void ExecuteCodeModeRunFileCommand(const TArray<FString>& Args, FOutputDevice& OutputDevice)
	{
		if (Args.IsEmpty())
		{
			OutputDevice.Logf(TEXT("Usage: as.CodeMode.RunFile <path> [mutate]"));
			return;
		}
		FAngelscriptEngine* Engine = ResolveActiveEngine();
		if (Engine == nullptr)
		{
			OutputDevice.Logf(TEXT("as.CodeMode.RunFile failed: Angelscript engine is not initialized."));
			return;
		}
		FString FilePath = Args[0].TrimQuotes();
		if (FPaths::IsRelative(FilePath))
		{
			FilePath = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), FilePath);
		}
		FString SourceText;
		if (!FFileHelper::LoadFileToString(SourceText, *FilePath))
		{
			OutputDevice.Logf(TEXT("as.CodeMode.RunFile failed to read: %s"), *FilePath);
			return;
		}
		const bool bMutate = Args.Num() >= 2 && Args[1].Equals(TEXT("mutate"), ESearchCase::IgnoreCase);
		FAngelscriptCodeModeRequest Req = FAngelscriptCodeModeRequest::ForCodeMode(
			SourceText,
			EAngelscriptCodeModeSourceMode::FullSource,
			bMutate ? EAngelscriptCodeModeAccess::Mutate : EAngelscriptCodeModeAccess::ReadOnly);
		Req.Label = FPaths::GetBaseFilename(FilePath);
		Req.WorldContextObject = GetActiveEditorWorld();
		const FAngelscriptCodeModeResult Res = FAngelscriptCodeModeRunner::Execute(*Engine, Req);
		OutputDevice.Logf(TEXT("CodeMode RunFile %s [%.2fms]: %s"),
			Res.bSucceeded ? TEXT("OK") : TEXT("FAILED"),
			Res.TotalMs,
			Res.bSucceeded ? *Res.ResultPayload : *Res.ErrorMessage);
	}

	static void ExecuteCodeModeSearchCommand(const TArray<FString>& Args, FOutputDevice& OutputDevice)
	{
		FAngelscriptEngine* Engine = ResolveActiveEngine();
		if (Engine == nullptr)
		{
			OutputDevice.Logf(TEXT("as.CodeMode.Search failed: Angelscript engine is not initialized."));
			return;
		}
		FAngelscriptApiSearchRequest Req;
		if (!Args.IsEmpty())
		{
			Req.Query = Args[0];
		}
		if (Args.Num() >= 2)
		{
			Req.OwnerType = Args[1];
		}
		const FAngelscriptApiSearchResult Res = FAngelscriptApiSearch::Search(*Engine, Req);
		OutputDevice.Logf(TEXT("%s"), *FAngelscriptApiSearch::FormatResultText(Res));
	}

#if !UE_BUILD_SHIPPING
	static FAutoConsoleCommand GCodeModeEvalCmd(
		TEXT("as.CodeMode.Eval"),
		TEXT("Evaluate an AngelScript Code Mode statement snippet. Usage: as.CodeMode.Eval <code>"),
		FConsoleCommandWithArgsAndOutputDeviceDelegate::CreateStatic(&ExecuteCodeModeEvalCommand));

	static FAutoConsoleCommand GCodeModeExecCmd(
		TEXT("as.CodeMode.Exec"),
		TEXT("Execute an AngelScript Code Mode statement snippet. Usage: as.CodeMode.Exec <code>"),
		FConsoleCommandWithArgsAndOutputDeviceDelegate::CreateStatic(&ExecuteCodeModeEvalCommand));

	static FAutoConsoleCommand GCodeModeRunFileCmd(
		TEXT("as.CodeMode.RunFile"),
		TEXT("Execute an AngelScript Code Mode FullSource file. Usage: as.CodeMode.RunFile <path> [mutate]"),
		FConsoleCommandWithArgsAndOutputDeviceDelegate::CreateStatic(&ExecuteCodeModeRunFileCommand));

	static FAutoConsoleCommand GCodeModeSearchCmd(
		TEXT("as.CodeMode.Search"),
		TEXT("Search bound AngelScript APIs (C++ and loaded script modules). Usage: as.CodeMode.Search <query> [ownerType]"),
		FConsoleCommandWithArgsAndOutputDeviceDelegate::CreateStatic(&ExecuteCodeModeSearchCommand));
#endif
}

void FAngelscriptEditorCodeModeHook::Register()
{
	FAngelscriptCodeModeRunner::RegisterExecutionHook(this);
}

void FAngelscriptEditorCodeModeHook::Unregister()
{
	FAngelscriptCodeModeRunner::UnregisterExecutionHook(this);
}

TUniquePtr<IAngelscriptCodeModeScopeGuard> FAngelscriptEditorCodeModeHook::BeginExecution(
	const FAngelscriptCodeModeRequest& Request,
	UWorld* ResolvedWorld)
{
	if (Request.AccessMode != EAngelscriptCodeModeAccess::Mutate)
	{
		return nullptr;
	}
	const FString Desc = Request.TransactionDescription.IsEmpty()
		? TEXT("AngelScript Code Mode Execution")
		: Request.TransactionDescription;
	return MakeUnique<AngelscriptEditorCodeModeHook_Private::FEditorTransactionScopeGuard>(FText::FromString(Desc));
}

FAngelscriptCodeModeContextSnapshot FAngelscriptEditorCodeModeHook::CaptureContextSnapshot()
{
	using namespace AngelscriptEditorCodeModeHook_Private;

	FAngelscriptCodeModeContextSnapshot Snapshot;
	if (UWorld* World = GetActiveEditorWorld())
	{
		Snapshot.WorldName = World->GetName();
		Snapshot.LevelName = World->GetMapName();
	}
	Snapshot.SelectedActorCount = EditorGetSelectedActorsImpl().Num();
	Snapshot.DirtyPackageCount = EditorGetDirtyPackageNamesImpl().Num();
	Snapshot.UndoQueueLength = EditorGetUndoQueueLengthImpl();
	Snapshot.bCanEverRender = FApp::CanEverRender();
	return Snapshot;
}

int32 FAngelscriptEditorCodeModeHook::CleanupTrackedFixturePackages()
{
	using namespace AngelscriptEditorCodeModeHook_Private;

	TArray<TWeakObjectPtr<UPackage>> PackagesToClean;
	{
		FScopeLock Lock(&GFixturePackageLock);
		PackagesToClean = MoveTemp(GTrackedFixturePackages);
		GTrackedFixturePackages.Reset();
	}

	int32 CleanedCount = 0;
	for (const TWeakObjectPtr<UPackage>& WeakPkg : PackagesToClean)
	{
		UPackage* Pkg = WeakPkg.Get();
		if (Pkg == nullptr)
		{
			continue;
		}
		TArray<UObject*> ObjectsInPkg;
		GetObjectsWithOuter(Pkg, ObjectsInPkg, true);
		for (UObject* Obj : ObjectsInPkg)
		{
			if (Obj != nullptr)
			{
				FAssetRegistryModule::AssetDeleted(Obj);
				Obj->ClearFlags(RF_Public | RF_Standalone);
				Obj->MarkAsGarbage();
			}
		}
		Pkg->ClearDirtyFlag();
		Pkg->ClearFlags(RF_Public | RF_Standalone);
		Pkg->MarkAsGarbage();
		++CleanedCount;
	}

	if (CleanedCount > 0)
	{
		::CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
	}
	return CleanedCount;
}
