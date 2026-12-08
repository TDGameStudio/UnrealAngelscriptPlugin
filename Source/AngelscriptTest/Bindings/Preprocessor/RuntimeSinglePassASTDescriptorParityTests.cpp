#include "RuntimePreprocessorTestUtils.h"

#include "frontend/Unreal/AngelscriptSinglePassASTLowering.h"

#include "StartAngelscriptHeaders.h"
#include "as_builder.h"
#include "frontend/AST/as_type_context.h"
#include "EndAngelscriptHeaders.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

namespace AngelscriptSinglePassASTParityTests_Private
{
	using namespace AngelscriptPreprocessorTestUtils;

	struct FSinglePassOutcome
	{
		bool bSucceeded = false;
		TSharedPtr<FAngelscriptModuleDesc> Module;
		TUniquePtr<asCBuilder> Builder;
		FString Error;
		TArray<FString> Errors;
	};

	TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe> MakeUtf8Source(
		const FString& LogicalKey,
		const FString& SourceText)
	{
		const FTCHARToUTF8 Conv(*SourceText, SourceText.Len());
		FUtf8String Utf8 = Conv.Length() > 0
			? FUtf8String::ConstructFromPtrSize(reinterpret_cast<const UTF8CHAR*>(Conv.Get()), Conv.Length())
			: FUtf8String();
		return MakeShared<FAngelscriptSource, ESPMode::ThreadSafe>(LogicalKey, MoveTemp(Utf8));
	}

	void RunSinglePass(
		FAngelscriptEngine& OwnerEngine,
		const FString& RelativeFilename,
		const FString& ModuleName,
		const FString& SourceText,
		const TMap<FString, bool>& ExtraFlags,
		FSinglePassOutcome& OutOutcome,
		bool bCompileToByteCode = false)
	{
		FAngelscriptEngineScope EngineScope(OwnerEngine);

		FAngelscriptPreprocessorContext Context = FAngelscriptPreprocessorContext::CreateFromEngine(OwnerEngine);
		for (const TPair<FString, bool>& Flag : ExtraFlags)
		{
			Context.PreprocessorFlags.Add(Flag.Key, Flag.Value);
		}
		Context.DiagnosticSink = [&OutOutcome](const FString&, const FAngelscriptEngine::FDiagnostic& Diag)
		{
			if (Diag.bIsError)
			{
				OutOutcome.Errors.Add(Diag.Message);
			}
		};

		const FString VirtualPath = TEXT("/Angelscript/Memory/SinglePass/") + RelativeFilename;
		asSBuilderOptions Options;
		Options.StableScope = TEXT("single-pass-contract:") + ModuleName;
		Options.PreprocessorFlags = FAngelscriptSinglePassASTLowering::BuildPreprocessorFlagMap(Context);
		Options.PreprocessorIfdefRequiresEnabled = true;
		Options.TagSourceValueStorage = true;
		Options.ReadOnlyValueParameters = true;
		Options.NativeCallableLayouts = {
			sizeof(FScriptDelegate),
			alignof(FScriptDelegate),
			sizeof(FMulticastScriptDelegate),
			alignof(FMulticastScriptDelegate)
		};
		asCScriptEngine* ScriptEngine = static_cast<asCScriptEngine*>(OwnerEngine.GetScriptEngine());
		const asCDefinitions* HostGraph = nullptr;
		if (ScriptEngine != nullptr)
		{
			for (const asCDefinitions* Defs : ScriptEngine->GetRegisteredDefinitions())
			{
				if (Defs != nullptr && Defs->IsFrozen()
					&& Defs->GetOptions().Kind == asETypeInfoKind::HostProcess
					&& Defs->GetIdentityContext() != nullptr)
				{
					HostGraph = Defs;
					Options.Dependencies.AddUnique(const_cast<asCDefinitions*>(Defs));
					break;
				}
			}
		}

		const auto HostContext = (HostGraph != nullptr) ? HostGraph->GetIdentityContext() : nullptr;
		asSTypeContextOptions TypeOpts = HostContext ? HostContext->GetOptions() : asSTypeContextOptions{};
		if (ScriptEngine != nullptr)
		{
			TypeOpts.UseCharacterLiterals = ScriptEngine->GetEngineProperty(asEP_USE_CHARACTER_LITERALS) != 0;
		}
		if (HostContext)
		{
			Options.TypeContext = MakeShared<asCTypeContext, ESPMode::ThreadSafe>(
				TypeOpts,
				MakeShared<asCStableIdentityRegistry, ESPMode::ThreadSafe>(HostContext->GetIdentityRegistryOwner()));
		}
		else
		{
			Options.TypeContext = MakeShared<asCTypeContext, ESPMode::ThreadSafe>(TypeOpts);
		}

		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> BuilderSources;
		BuilderSources.Add(MakeUtf8Source(VirtualPath, SourceText));

		OutOutcome.Builder = MakeUnique<asCBuilder>(BuilderSources, Options);
		if (!OutOutcome.Builder->RunThrough(asEBuilderStage::DeclarationsCollected))
		{
			OutOutcome.bSucceeded = false;
			OutOutcome.Error = TEXT("Builder failed to reach DeclarationsCollected");
			for (uint8 Stage = 0; Stage < uint8(asEBuilderStage::Failed); ++Stage)
			{
				if (const asSBuilderStageResult* StageRes = OutOutcome.Builder->GetStageResult(static_cast<asEBuilderStage>(Stage)))
				{
					if (!StageRes->Succeeded)
					{
						OutOutcome.Error = FString::Printf(TEXT("DeclarationsCollected stage %d failed: %s"), int32(Stage), *StageRes->Error);
						break;
					}
				}
			}
			return;
		}

		OutOutcome.Module = MakeShared<FAngelscriptModuleDesc>();
		OutOutcome.Module->ModuleName = ModuleName;

		FAngelscriptSinglePassModuleUnit Unit;
		Unit.Module = OutOutcome.Module.Get();
		Unit.Builder = OutOutcome.Builder.Get();
		Unit.RelativeFilename = RelativeFilename;
		Unit.AbsoluteFilename = RelativeFilename;

		TArray<FAngelscriptSinglePassModuleUnit> UnitList;
		UnitList.Add(Unit);

		OutOutcome.bSucceeded = FAngelscriptSinglePassASTLowering::LowerAndProjectBatch(
			Context,
			&OwnerEngine,
			UnitList,
			OutOutcome.Error);

		if (OutOutcome.bSucceeded && bCompileToByteCode)
		{
			if (!OutOutcome.Builder->RunThrough(asEBuilderStage::ByteCodeEmitted))
			{
				OutOutcome.bSucceeded = false;
				for (uint8 Stage = 0; Stage < uint8(asEBuilderStage::Failed); ++Stage)
				{
					if (const asSBuilderStageResult* StageRes = OutOutcome.Builder->GetStageResult(static_cast<asEBuilderStage>(Stage)))
					{
						if (!StageRes->Succeeded)
						{
							OutOutcome.Error = FString::Printf(TEXT("ByteCodeEmitted stage %d failed: %s"), int32(Stage), *StageRes->Error);
							break;
						}
					}
				}
			}
		}
	}

	TSharedPtr<FAngelscriptClassDesc> FindClass(const FAngelscriptModuleDesc& Mod, const FString& Name)
	{
		for (const TSharedRef<FAngelscriptClassDesc>& Cls : Mod.Classes)
		{
			if (Cls->ClassName == Name)
			{
				return Cls;
			}
		}
		return nullptr;
	}

	TSharedPtr<FAngelscriptPropertyDesc> FindProperty(const FAngelscriptClassDesc& Cls, const FString& Name)
	{
		for (const TSharedRef<FAngelscriptPropertyDesc>& Prop : Cls.Properties)
		{
			if (Prop->PropertyName == Name)
			{
				return Prop;
			}
		}
		return nullptr;
	}

	TSharedPtr<FAngelscriptFunctionDesc> FindMethod(const FAngelscriptClassDesc& Cls, const FString& Name)
	{
		for (const TSharedRef<FAngelscriptFunctionDesc>& Fn : Cls.Methods)
		{
			if (Fn->FunctionName == Name)
			{
				return Fn;
			}
		}
		return nullptr;
	}
}

TEST_CLASS_WITH_FLAGS(
	SinglePassASTDescriptorParity,
	"Angelscript.UnitTest.Bindings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(UClassHierarchyInterfacesAndSubsystemsParity)
	{
		using namespace AngelscriptSinglePassASTParityTests_Private;

		FRuntimeLiteralFixture Fixture(*TestRunner);
		if (!Fixture.EnsurePreprocessOwner())
		{
			return;
		}
		FAngelscriptEngine* Owner = Fixture.PreprocessContext();
		if (!TestRunner->TestNotNull(TEXT("Preprocess owner engine"), Owner))
		{
			return;
		}

		const FString Source = TEXT(
			"/** Base object with implicit UObject parent */\n"
			"UCLASS(Abstract, Config=Game, Meta=(DisplayName=\"Base Parity Object\", BlueprintSpawnableComponent))\n"
			"class UParityBaseObject\n"
			"{\n"
			"}\n"
			"\n"
			"// Script child actor implementing a native interface\n"
			"UCLASS(Blueprintable)\n"
			"class AParityActor : AActor, IBlendableInterface\n"
			"{\n"
			"    UPROPERTY(DefaultComponent, RootComponent)\n"
			"    USceneComponent RootComp;\n"
			"\n"
			"    UPROPERTY(DefaultComponent, Attach=RootComp, AttachSocket=HeadSocket)\n"
			"    UStaticMeshComponent MeshComp;\n"
			"}\n"
			"\n"
			"UCLASS()\n"
			"class UParityComponent : UActorComponent\n"
			"{\n"
			"}\n"
			"\n"
			"UCLASS()\n"
			"class UParityWorldSubsystem : UWorldSubsystem\n"
			"{\n"
			"}\n");

		FSinglePassOutcome Outcome;
		RunSinglePass(
			*Owner,
			TEXT("Tests/SinglePass/ParityClasses.as"),
			TEXT("Tests.SinglePass.ParityClasses"),
			Source,
			{},
			Outcome);

		TestRunner->TestTrue(FString::Printf(TEXT("Single-pass AST lowering succeeded (%s)"), *Outcome.Error), Outcome.bSucceeded);
		if (!TestRunner->TestTrue(TEXT("Module descriptor created"), Outcome.Module.IsValid()))
		{
			return;
		}

		const FAngelscriptModuleDesc& Mod = *Outcome.Module;
		TestRunner->TestEqual(TEXT("Class count"), Mod.Classes.Num(), 4);

		auto BaseObj = FindClass(Mod, TEXT("UParityBaseObject"));
		if (TestRunner->TestTrue(TEXT("UParityBaseObject projected"), BaseObj.IsValid()))
		{
			TestRunner->TestEqual(TEXT("UParityBaseObject SuperClass"), BaseObj->SuperClass, FString(TEXT("UObject")));
			TestRunner->TestTrue(TEXT("UParityBaseObject bAbstract"), BaseObj->bAbstract);
			TestRunner->TestEqual(TEXT("UParityBaseObject ConfigName"), BaseObj->ConfigName, FString(TEXT("Game")));
			const FString* DisplayName = BaseObj->Meta.Find(TEXT("DisplayName"));
			TestRunner->TestTrue(TEXT("UParityBaseObject DisplayName meta"), DisplayName && *DisplayName == TEXT("Base Parity Object"));
		}

		auto ActorCls = FindClass(Mod, TEXT("AParityActor"));
		if (TestRunner->TestTrue(TEXT("AParityActor projected"), ActorCls.IsValid()))
		{
			TestRunner->TestEqual(TEXT("AParityActor SuperClass"), ActorCls->SuperClass, FString(TEXT("AActor")));
			auto RootComp = FindProperty(*ActorCls, TEXT("RootComp"));
			auto MeshComp = FindProperty(*ActorCls, TEXT("MeshComp"));
			if (TestRunner->TestTrue(TEXT("RootComp projected"), RootComp.IsValid()))
			{
				TestRunner->TestTrue(TEXT("RootComp DefaultComponent meta"), RootComp->Meta.Contains(TEXT("DefaultComponent")));
				TestRunner->TestTrue(TEXT("RootComp RootComponent meta"), RootComp->Meta.Contains(TEXT("RootComponent")));
			}
			if (TestRunner->TestTrue(TEXT("MeshComp projected"), MeshComp.IsValid()))
			{
				TestRunner->TestTrue(TEXT("MeshComp DefaultComponent meta"), MeshComp->Meta.Contains(TEXT("DefaultComponent")));
				const FString* AttachTo = MeshComp->Meta.Find(TEXT("Attach"));
				const FString* AttachSocket = MeshComp->Meta.Find(TEXT("AttachSocket"));
				TestRunner->TestTrue(TEXT("MeshComp Attach meta"), AttachTo && *AttachTo == TEXT("RootComp"));
				TestRunner->TestTrue(TEXT("MeshComp AttachSocket meta"), AttachSocket && *AttachSocket == TEXT("HeadSocket"));
			}
		}

		TestRunner->TestTrue(TEXT("UParityComponent projected"), FindClass(Mod, TEXT("UParityComponent")).IsValid());
		TestRunner->TestTrue(TEXT("UParityWorldSubsystem projected"), FindClass(Mod, TEXT("UParityWorldSubsystem")).IsValid());
	}

	TEST_METHOD(UStructAndUPropertySpecifiersParity)
	{
		using namespace AngelscriptSinglePassASTParityTests_Private;

		FRuntimeLiteralFixture Fixture(*TestRunner);
		if (!Fixture.EnsurePreprocessOwner())
		{
			return;
		}
		FAngelscriptEngine* Owner = Fixture.PreprocessContext();
		if (!TestRunner->TestNotNull(TEXT("Preprocess owner engine"), Owner))
		{
			return;
		}

		const FString Source = TEXT(
			"/** Replicated player stats struct */\n"
			"USTRUCT(BlueprintType)\n"
			"struct FParityStats\n"
			"{\n"
			"    /** Health points */\n"
			"    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category=\"Stats\", Meta=(ClampMin=\"0\", ClampMax=\"100\"))\n"
			"    int32 Health = 100;\n"
			"\n"
			"    UPROPERTY(NotReplicated, SaveGame, Transient)\n"
			"    float CachedScore = 0.0;\n"
			"}\n"
			"\n"
			"UCLASS()\n"
			"class AParityRepActor : AActor\n"
			"{\n"
			"    UPROPERTY(Replicated, ReplicationCondition=OwnerOnly)\n"
			"    int32 RepAmmo = 30;\n"
			"\n"
			"    UPROPERTY(ReplicatedUsing=OnRep_Health, EditDefaultsOnly, AdvancedDisplay)\n"
			"    float RepHealth = 100.0;\n"
			"\n"
			"    UFUNCTION()\n"
			"    void OnRep_Health()\n"
			"    {\n"
			"    }\n"
			"}\n");

		FSinglePassOutcome Outcome;
		RunSinglePass(
			*Owner,
			TEXT("Tests/SinglePass/ParityProperties.as"),
			TEXT("Tests.SinglePass.ParityProperties"),
			Source,
			{},
			Outcome);

		TestRunner->TestTrue(FString::Printf(TEXT("Single-pass AST lowering succeeded (%s)"), *Outcome.Error), Outcome.bSucceeded);
		if (!TestRunner->TestTrue(TEXT("Module descriptor created"), Outcome.Module.IsValid()))
		{
			return;
		}

		const FAngelscriptModuleDesc& Mod = *Outcome.Module;
		auto Stats = FindClass(Mod, TEXT("FParityStats"));
		if (TestRunner->TestTrue(TEXT("FParityStats projected"), Stats.IsValid()))
		{
			TestRunner->TestTrue(TEXT("FParityStats bIsStruct"), Stats->bIsStruct);
			auto Health = FindProperty(*Stats, TEXT("Health"));
			if (TestRunner->TestTrue(TEXT("Health projected"), Health.IsValid()))
			{
				TestRunner->TestTrue(TEXT("Health bEditableOnDefaults"), Health->bEditableOnDefaults);
				TestRunner->TestTrue(TEXT("Health bBlueprintReadable"), Health->bBlueprintReadable);
				TestRunner->TestFalse(TEXT("Health bBlueprintWritable"), Health->bBlueprintWritable);
				const FString* ClampMax = Health->Meta.Find(TEXT("ClampMax"));
				TestRunner->TestTrue(TEXT("Health ClampMax meta"), ClampMax && *ClampMax == TEXT("100"));
			}
			auto CachedScore = FindProperty(*Stats, TEXT("CachedScore"));
			if (TestRunner->TestTrue(TEXT("CachedScore projected"), CachedScore.IsValid()))
			{
				TestRunner->TestTrue(TEXT("CachedScore bSkipReplication"), CachedScore->bSkipReplication);
				TestRunner->TestTrue(TEXT("CachedScore bSaveGame"), CachedScore->bSaveGame);
				TestRunner->TestTrue(TEXT("CachedScore bTransient"), CachedScore->bTransient);
			}
		}

		auto RepActor = FindClass(Mod, TEXT("AParityRepActor"));
		if (TestRunner->TestTrue(TEXT("AParityRepActor projected"), RepActor.IsValid()))
		{
			auto RepAmmo = FindProperty(*RepActor, TEXT("RepAmmo"));
			if (TestRunner->TestTrue(TEXT("RepAmmo projected"), RepAmmo.IsValid()))
			{
				TestRunner->TestTrue(TEXT("RepAmmo bReplicated"), RepAmmo->bReplicated);
				TestRunner->TestEqual(TEXT("RepAmmo ReplicationCondition"), RepAmmo->ReplicationCondition, ELifetimeCondition::COND_OwnerOnly);
			}
			auto RepHealth = FindProperty(*RepActor, TEXT("RepHealth"));
			if (TestRunner->TestTrue(TEXT("RepHealth projected"), RepHealth.IsValid()))
			{
				TestRunner->TestTrue(TEXT("RepHealth bReplicated"), RepHealth->bReplicated);
				TestRunner->TestTrue(TEXT("RepHealth bRepNotify"), RepHealth->bRepNotify);
				TestRunner->TestTrue(TEXT("RepHealth bAdvancedDisplay"), RepHealth->bAdvancedDisplay);
			}
		}
	}

	TEST_METHOD(UFunctionSpecifiersUParamAndStaticsClassParity)
	{
		using namespace AngelscriptSinglePassASTParityTests_Private;

		FRuntimeLiteralFixture Fixture(*TestRunner);
		if (!Fixture.EnsurePreprocessOwner())
		{
			return;
		}
		FAngelscriptEngine* Owner = Fixture.PreprocessContext();
		if (!TestRunner->TestNotNull(TEXT("Preprocess owner engine"), Owner))
		{
			return;
		}

		const FString Source = TEXT(
			"/** Global blueprint helper */\n"
			"UFUNCTION(BlueprintCallable, Category=\"ParityGlobal\")\n"
			"int32 GlobalAdd(int32 A, int32 B)\n"
			"{\n"
			"    return A + B;\n"
			"}\n"
			"\n"
			"UCLASS()\n"
			"class AParityFunctionActor : AActor\n"
			"{\n"
			"    /** Pure getter */\n"
			"    UFUNCTION(BlueprintPure, Category=\"Getters\")\n"
			"    int32 GetMagic() const\n"
			"    {\n"
			"        return 42;\n"
			"    }\n"
			"\n"
			"    UFUNCTION(BlueprintEvent, Category=\"Events\")\n"
			"    int32 OnComputeDamage(UPARAM(ref) FVector& InOutHit, const FString& Label = \"Default\", int32 Scale = 2)\n"
			"    {\n"
			"        return Scale;\n"
			"    }\n"
			"\n"
			"    UFUNCTION(BlueprintOverride)\n"
			"    void BeginPlay()\n"
			"    {\n"
			"    }\n"
			"\n"
			"    UFUNCTION(Server, WithValidation, Reliable)\n"
			"    void ServerFire(int32 ShotCount)\n"
			"    {\n"
			"    }\n"
			"\n"
			"    bool ServerFire_Validate(int32 ShotCount)\n"
			"    {\n"
			"        return ShotCount > 0;\n"
			"    }\n"
			"}\n");

		FSinglePassOutcome Outcome;
		RunSinglePass(
			*Owner,
			TEXT("Tests/SinglePass/ParityFunctions.as"),
			TEXT("Tests.SinglePass.ParityFunctions"),
			Source,
			{},
			Outcome);

		TestRunner->TestTrue(FString::Printf(TEXT("Single-pass AST lowering succeeded (%s)"), *Outcome.Error), Outcome.bSucceeded);
		if (!TestRunner->TestTrue(TEXT("Module descriptor created"), Outcome.Module.IsValid()))
		{
			return;
		}

		const FAngelscriptModuleDesc& Mod = *Outcome.Module;
		TSharedPtr<FAngelscriptClassDesc> StaticsCls;
		for (const TSharedRef<FAngelscriptClassDesc>& Cls : Mod.Classes)
		{
			if (Cls->bIsStaticsClass)
			{
				StaticsCls = Cls;
				break;
			}
		}
		if (TestRunner->TestTrue(TEXT("Statics class projected for global UFUNCTION"), StaticsCls.IsValid()))
		{
			auto GlobalAdd = FindMethod(*StaticsCls, TEXT("GlobalAdd"));
			TestRunner->TestTrue(TEXT("GlobalAdd projected on statics class"), GlobalAdd.IsValid() && GlobalAdd->bIsStatic && GlobalAdd->bBlueprintCallable);
		}

		auto FnActor = FindClass(Mod, TEXT("AParityFunctionActor"));
		if (TestRunner->TestTrue(TEXT("AParityFunctionActor projected"), FnActor.IsValid()))
		{
			auto GetMagic = FindMethod(*FnActor, TEXT("GetMagic"));
			TestRunner->TestTrue(TEXT("GetMagic projected as BlueprintPure"), GetMagic.IsValid() && GetMagic->bBlueprintPure);

			auto OnComputeDamage = FindMethod(*FnActor, TEXT("OnComputeDamage"));
			TestRunner->TestTrue(TEXT("OnComputeDamage projected as BlueprintEvent"), OnComputeDamage.IsValid() && OnComputeDamage->bBlueprintEvent);

			auto BeginPlay = FindMethod(*FnActor, TEXT("BeginPlay"));
			TestRunner->TestTrue(TEXT("BeginPlay projected as BlueprintOverride"), BeginPlay.IsValid() && BeginPlay->bBlueprintOverride);

			auto ServerFire = FindMethod(*FnActor, TEXT("ServerFire"));
			TestRunner->TestTrue(TEXT("ServerFire projected as reliable Server RPC with validation"),
				ServerFire.IsValid() && ServerFire->bNetServer && ServerFire->bNetValidate && !ServerFire->bUnreliable);
		}
	}

	TEST_METHOD(UEnumUMetaAndDocCommentsParity)
	{
		using namespace AngelscriptSinglePassASTParityTests_Private;

		FRuntimeLiteralFixture Fixture(*TestRunner);
		if (!Fixture.EnsurePreprocessOwner())
		{
			return;
		}
		FAngelscriptEngine* Owner = Fixture.PreprocessContext();
		if (!TestRunner->TestNotNull(TEXT("Preprocess owner engine"), Owner))
		{
			return;
		}

		const FString Source = TEXT(
			"/** Parity enum documentation */\n"
			"UENUM(BlueprintType, Category=\"ParityEnums\")\n"
			"enum class EParityMode : uint8\n"
			"{\n"
			"    // Idle state tooltip\n"
			"    Idle UMETA(DisplayName=\"Idle State\"),\n"
			"    /** Running state tooltip */\n"
			"    Running UMETA(DisplayName=\"Running State\", ToolTip=\"Explicit Running ToolTip\")\n"
			"}\n");

		FSinglePassOutcome Outcome;
		RunSinglePass(
			*Owner,
			TEXT("Tests/SinglePass/ParityEnums.as"),
			TEXT("Tests.SinglePass.ParityEnums"),
			Source,
			{},
			Outcome);

		TestRunner->TestTrue(FString::Printf(TEXT("Single-pass AST lowering succeeded (%s)"), *Outcome.Error), Outcome.bSucceeded);
		if (!TestRunner->TestTrue(TEXT("Module descriptor created"), Outcome.Module.IsValid()))
		{
			return;
		}

		const FAngelscriptModuleDesc& Mod = *Outcome.Module;
		if (TestRunner->TestEqual(TEXT("Enum count"), Mod.Enums.Num(), 1))
		{
			const FAngelscriptEnumDesc& EnumDesc = *Mod.Enums[0];
			TestRunner->TestEqual(TEXT("EnumName"), EnumDesc.EnumName, FString(TEXT("EParityMode")));
			const FString* IdleDisplay = EnumDesc.Meta.Find(TPair<FName, int32>(TEXT("DisplayName"), 0));
			TestRunner->TestTrue(TEXT("Idle DisplayName meta"), IdleDisplay && *IdleDisplay == TEXT("Idle State"));
			const FString* RunningToolTip = EnumDesc.Meta.Find(TPair<FName, int32>(TEXT("ToolTip"), 1));
			TestRunner->TestTrue(TEXT("Running explicit ToolTip meta"), RunningToolTip && *RunningToolTip == TEXT("Explicit Running ToolTip"));
		}
	}

	TEST_METHOD(DefaultsDirectivesAndEndToEndByteCodeParity)
	{
		using namespace AngelscriptSinglePassASTParityTests_Private;

		FRuntimeLiteralFixture Fixture(*TestRunner);
		if (!Fixture.EnsurePreprocessOwner())
		{
			return;
		}
		FAngelscriptEngine* Owner = Fixture.PreprocessContext();
		if (!TestRunner->TestNotNull(TEXT("Preprocess owner engine"), Owner))
		{
			return;
		}

		const FString Source = TEXT(
			"#restrict usage allow Tests.SinglePass.*\n"
			"#restrict usage disallow Forbidden.*\n"
			"\n"
			"UCLASS()\n"
			"class AParityCompiledActor : AActor\n"
			"{\n"
			"    UPROPERTY()\n"
			"    int32 InitialHealth = 50;\n"
			"\n"
			"    UPROPERTY()\n"
			"    bool bEnableShield = false;\n"
			"\n"
			"    AParityCompiledActor()\n"
			"    {\n"
			"        InitialHealth = 100;\n"
			"        bEnableShield = true;\n"
			"    }\n"
			"\n"
			"#if EDITOR\n"
			"    UPROPERTY()\n"
			"    int32 EditorDebugCounter = 0;\n"
			"\n"
			"    UFUNCTION()\n"
			"    void EditorOnlyPing()\n"
			"    {\n"
			"        EditorDebugCounter += 1;\n"
			"    }\n"
			"#endif\n"
			"\n"
			"    UFUNCTION(BlueprintEvent)\n"
			"    int32 ComputeBonus(int32 Base = 10)\n"
			"    {\n"
			"        return Base + InitialHealth;\n"
			"    }\n"
			"\n"
			"    int32 CallGeneratedHelpers()\n"
			"    {\n"
			"        UClass Cls = AParityCompiledActor::StaticClass();\n"
			"        AParityCompiledActor Spawned = AParityCompiledActor::Spawn();\n"
			"        return ComputeBonus(5) + (Cls != nullptr ? 1 : 0) + (Spawned != nullptr ? 1 : 0);\n"
			"    }\n"
			"}\n");

		TMap<FString, bool> Flags;
		Flags.Add(TEXT("EDITOR"), true);

		FSinglePassOutcome Outcome;
		RunSinglePass(
			*Owner,
			TEXT("Tests/SinglePass/ParityCompiledActor.as"),
			TEXT("Tests.SinglePass.ParityCompiledActor"),
			Source,
			Flags,
			Outcome,
			/*bCompileToByteCode=*/true);

		TestRunner->TestTrue(
			FString::Printf(TEXT("Single-pass AST lowering + ByteCodeEmitted succeeded (%s)"), *Outcome.Error),
			Outcome.bSucceeded);
		if (Outcome.Builder.IsValid())
		{
			TestRunner->TestEqual(
				TEXT("Builder reached ByteCodeEmitted"),
				static_cast<int32>(Outcome.Builder->GetStage()),
				static_cast<int32>(asEBuilderStage::ByteCodeEmitted));
		}
		if (Outcome.Module.IsValid())
		{
			TestRunner->TestEqual(TEXT("UsageRestrictions count"), Outcome.Module->UsageRestrictions.Num(), 2);
			TestRunner->TestTrue(TEXT("EditorOnlyBlockLines recorded"), Outcome.Module->EditorOnlyBlockLines.Num() >= 1);
			auto ActorCls = FindClass(*Outcome.Module, TEXT("AParityCompiledActor"));
			if (TestRunner->TestTrue(TEXT("AParityCompiledActor projected"), ActorCls.IsValid()))
			{
				TestRunner->TestTrue(TEXT("InitialHealth projected on AParityCompiledActor"), FindProperty(*ActorCls, TEXT("InitialHealth")).IsValid());
				TestRunner->TestTrue(TEXT("bEnableShield projected on AParityCompiledActor"), FindProperty(*ActorCls, TEXT("bEnableShield")).IsValid());
				TestRunner->TestTrue(TEXT("EditorDebugCounter projected under #if EDITOR"), FindProperty(*ActorCls, TEXT("EditorDebugCounter")).IsValid());
				TestRunner->TestTrue(TEXT("EditorOnlyPing projected under #if EDITOR"), FindMethod(*ActorCls, TEXT("EditorOnlyPing")).IsValid());
			}
		}
	}
};

#endif
