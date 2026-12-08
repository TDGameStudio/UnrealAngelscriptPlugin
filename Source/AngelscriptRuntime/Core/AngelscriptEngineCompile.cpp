#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptEngineInternal.h"

#include "AngelscriptBindDatabase.h"
#include "AngelscriptBinds.h"
#include "AngelscriptBindsInternal.h"
#include "AngelscriptDocs.h"
#include "AngelscriptMemoryTags.h"
#include "AngelscriptPerformanceStats.h"
#include "AngelscriptSourceProvider.h"
#include "Artifacts/AngelscriptFunctionRoute.h"
#include "Async/ParallelFor.h"
#include "Binds/Bind_Primitives.h"
#include "ClassGenerator/AngelscriptClassGenerator.h"
#include "ClassGenerator/AngelscriptReloadObjectState.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASStruct.h"
#include "Compilation/AngelscriptCompilationContext.h"
#include "Compilation/AngelscriptCompilationEvents.h"
#include "Containers/StringConv.h"
#include "Containers/Utf8String.h"
#include "Core/AngelscriptThreadingPolicy.h"
#include "Debugging/AngelscriptDebugServer.h"
#include "Engine/AssetManager.h"
#include "Engine/Engine.h"
#include "Engine/UserDefinedEnum.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Guid.h"
#include "Misc/MessageDialog.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Misc/ScopedSlowTask.h"
#include "ModuleCache/AngelscriptModuleCachePlanner.h"
#include "ModuleCache/AngelscriptModuleCacheStore.h"
#include "ModuleCache/AngelscriptModuleCacheWriter.h"
#include "ModuleCache/AngelscriptModuleDescCodec.h"
#include "RuntimeJIT/AngelscriptJITCoordinator.h"
#include "StaticJIT/AngelscriptJITBindingContext.h"
#include "StaticJIT/AngelscriptJITLibraryRegistry.h"
#include "StaticJIT/AngelscriptJITLibraryRouter.h"
#include "StaticJIT/AngelscriptStaticJITGenerationSnapshot.h"
#include "StaticJIT/StaticJITHeader.h"
#include "UObject/MetaData.h"
#include "UObject/Package.h"
#include "UObject/UObjectHash.h"
#include "UObject/UnrealType.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SWindow.h"
#include "frontend/Basic/as_diagnostic_renderer.h"
#include "frontend/Basic/as_diagnostics.h"
#include "frontend/Sema/as_ast_checks.h"
#include "frontend/Unreal/AngelscriptSinglePassASTLowering.h"

#if WITH_AS_COVERAGE
#include "Extension/CodeCoverage/AngelscriptCodeCoverage.h"
#endif

#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
#include "Testing/AngelscriptBindExecutionObservation.h"
#endif

#include "StartAngelscriptHeaders.h"
#include "as_builder.h"
#include "as_bytecode_image.h"
#include "as_bytecode_image_codec.h"
#include "as_context.h"
#include "as_definitions.h"
#include "as_definitions_codec.h"
#include "as_engine_compile_registration.h"
#include "as_execution_snapshot.h"
#include "as_module.h"
#include "as_namespace.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_thread.h"
#include "as_typeinfo.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_decl.h"
#include "frontend/AST/as_type_context.h"
#include "EndAngelscriptHeaders.h"

static FName NAME_ReplicatedUsing("ReplicatedUsing");

static int32 GAngelscriptRecompileAvoidance = 1;
static FAutoConsoleVariableRef CVar_AngelscriptRecompileAvoidance(TEXT("angelscript.UseRecompileAvoidance"), GAngelscriptRecompileAvoidance, TEXT(""));


namespace AngelscriptEngineBuilderJoin_Private
{
	int32 CountUtf16CodeUnitsFromUtf8Prefix(const uint8* Bytes, const uint32 ByteOffset)
	{
		int32 CodeUnits = 0;
		uint32 Index = 0;
		while (Index < ByteOffset)
		{
			const uint8 Lead = Bytes[Index];
			if (Lead < 0x80u)
			{
				++CodeUnits;
				++Index;
			}
			else if ((Lead & 0xE0u) == 0xC0u)
			{
				++CodeUnits;
				Index += 2u;
			}
			else if ((Lead & 0xF0u) == 0xE0u)
			{
				++CodeUnits;
				Index += 3u;
			}
			else if ((Lead & 0xF8u) == 0xF0u)
			{
				CodeUnits += 2;
				Index += 4u;
			}
			else
			{
				++CodeUnits;
				++Index;
			}
		}
		return CodeUnits;
	}

	TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe> BuildBuilderSourceForHost(
		const FAngelscriptModuleDesc& Host)
	{
		if (Host.Code.Num() == 1 && Host.Code[0].PrebuiltUtf8Source.IsValid())
		{
			return Host.Code[0].PrebuiltUtf8Source.ToSharedRef();
		}

		int32 TotalUtf8Bytes = 0;
		for (const FAngelscriptModuleDesc::FCodeSection& Section : Host.Code)
		{
			if (Section.PrebuiltUtf8Source.IsValid())
			{
				const FUtf8String& Utf8 = Section.PrebuiltUtf8Source->GetSourceText();
				TotalUtf8Bytes += Utf8.Len();
				if (Utf8.Len() > 0 && Utf8[Utf8.Len() - 1] != UTF8CHAR('\n'))
				{
					TotalUtf8Bytes += 1;
				}
			}
			else if (!Section.Code.IsEmpty())
			{
				const FTCHARToUTF8 Converted(*Section.Code, Section.Code.Len());
				TotalUtf8Bytes += Converted.Length();
				if (Converted.Length() > 0 && Converted.Get()[Converted.Length() - 1] != '\n')
				{
					TotalUtf8Bytes += 1;
				}
			}
		}

		FUtf8String CombinedUtf8;
		CombinedUtf8.Reserve(TotalUtf8Bytes);
		for (const FAngelscriptModuleDesc::FCodeSection& Section : Host.Code)
		{
			if (Section.PrebuiltUtf8Source.IsValid())
			{
				const FUtf8String& Utf8 = Section.PrebuiltUtf8Source->GetSourceText();
				if (Utf8.Len() > 0)
				{
					CombinedUtf8.AppendChars(Utf8.GetCharArray().GetData(), Utf8.Len());
					if (Utf8[Utf8.Len() - 1] != UTF8CHAR('\n'))
					{
						CombinedUtf8.AppendChar(UTF8CHAR('\n'));
					}
				}
			}
			else if (!Section.Code.IsEmpty())
			{
				const FTCHARToUTF8 Converted(*Section.Code, Section.Code.Len());
				if (Converted.Length() > 0)
				{
					CombinedUtf8.AppendChars(
						reinterpret_cast<const UTF8CHAR*>(Converted.Get()),
						Converted.Length());
					if (Converted.Get()[Converted.Length() - 1] != '\n')
					{
						CombinedUtf8.AppendChar(UTF8CHAR('\n'));
					}
				}
			}
		}

		return MakeShared<FAngelscriptSource, ESPMode::ThreadSafe>(
			Host.ModuleName,
			MoveTemp(CombinedUtf8));
	}

	FString BuilderFailure(const asCBuilder& Builder)
	{
		for (uint8 Stage = 0; Stage < uint8(asEBuilderStage::Failed); ++Stage)
		{
			if (const auto* Result = Builder.GetStageResult(asEBuilderStage(Stage));
				Result && !Result->Succeeded)
			{
				FString Failure = FString::Printf(
					TEXT("Stage %d: %s"),
					int32(Stage),
					*Result->Error);
				// Preserve compact file:line:col: message lines for existing diagnostic consumers
				// and append Clang-style source snippets, carets (^~~~), notes, and FixIt hints.
				const auto DiagnosticResult = Builder.CaptureDiagnosticResult();
				const auto AppendCompact = [&Failure, &DiagnosticResult](const asSDiagnosticRecord& Record)
				{
					if (const auto* Descriptor = asFindDiagnosticCatalog(Record.DiagnosticID))
					{
						const FString Message = asCDiagnosticRenderer::Render(Descriptor->Format, Record);
						asSPresumedLocation Location;
						if (Record.bHasLocation && DiagnosticResult->GetSources().TryGetPresumedLocation(Record.PrimaryRange.Begin, Location))
						{
							Failure += FString::Printf(TEXT("\n%s:%u:%u: %s"), *Location.FilePath, Location.Line, Location.Column, *Message);
						}
						else
						{
							Failure += TEXT("\n") + Message;
						}
					}
				};
				for (const auto& Group : DiagnosticResult->GetVisibleGroups())
				{
					AppendCompact(Group.Primary);
					for (const auto& Note : Group.Notes)
					{
						AppendCompact(Note);
					}
				}
				if (UAngelscriptSettings::Get().bUseClangStyleDiagnostics)
				{
					const asCDiagnosticRenderer Renderer;
					const FString ClangRendered = Renderer.FormatAllClang(*DiagnosticResult);
					if (!ClangRendered.IsEmpty())
					{
						Failure += TEXT("\n") + ClangRendered;
					}
				}
				if (!Result->Json.IsEmpty())
				{
					Failure += TEXT(" ") + Result->Json.Left(512);
				}
				return Failure;
			}
		}
		return TEXT("asCBuilder failed");
	}

	void ForwardBuilderDiagnostics(const asCBuilder& Builder, const FAngelscriptModuleDesc& Host, asCScriptEngine& ScriptEngine)
	{
		FAngelscriptEngine* Owner = FAngelscriptEngine::TryGetByScriptEngine(&ScriptEngine);
		if (!Owner) return;
		const auto Result = Builder.CaptureDiagnosticResult();
		const auto Forward = [&](const asSDiagnosticRecord& Record)
		{
			const auto* Descriptor = asFindDiagnosticCatalog(Record.DiagnosticID);
			if (!Descriptor) return;
			FAngelscriptEngine::FDiagnostic Diagnostic;
			Diagnostic.Message = asCDiagnosticRenderer::Render(Descriptor->Format, Record);
			Diagnostic.bIsError = Record.Severity == asEDiagnosticSeverity::Error;
			Diagnostic.bIsInfo = !Diagnostic.bIsError && Record.Severity != asEDiagnosticSeverity::Warning;
			if (Diagnostic.bIsError) Diagnostic.Message += TEXT("\n") + BuilderFailure(Builder);
			else if (!Diagnostic.bIsInfo && UAngelscriptSettings::Get().bUseClangStyleDiagnostics)
			{
				Diagnostic.Message = FString::Printf(TEXT("[AS%u] %s"), Record.DiagnosticID, *Diagnostic.Message);
				if (const TCHAR* Advice = asFindDiagnosticAdvice(Record.DiagnosticID))
				{
					Diagnostic.Message += FString::Printf(TEXT(" (help: %s)"), Advice);
				}
			}
			Diagnostic.Row = 0; Diagnostic.Column = 0;
			FString Filename = Host.ModuleName;
			asSPresumedLocation PresumedLocation;
			TConstArrayView<uint8> Bytes;
			if (Record.bHasLocation
				&& Host.Code.Num() == 1
				&& Result->GetSources().TryGetPresumedLocation(Record.PrimaryRange.Begin, PresumedLocation))
			{
				const auto& Section = Host.Code[0];
				Filename = !Section.AbsoluteFilename.IsEmpty() ? Section.AbsoluteFilename
					: !Section.VirtualPath.IsEmpty() ? Section.VirtualPath : Section.RelativeFilename;
				Diagnostic.Row = int32(PresumedLocation.Line);
				Diagnostic.Column = int32(PresumedLocation.Column);
			}
			else if (Record.bHasLocation && Result->GetSources().TryGetBytes(Record.PrimaryRange.Begin.FileID, Bytes)
				&& Record.PrimaryRange.Begin.ByteOffset <= uint32(Bytes.Num()))
			{
				int32 Offset = CountUtf16CodeUnitsFromUtf8Prefix(Bytes.GetData(), Record.PrimaryRange.Begin.ByteOffset);
				for (const auto& Section : Host.Code)
				{
					const int32 Length = Section.Code.Len();
					const int32 AddedNewline = Length && !Section.Code.EndsWith(TEXT("\n")) ? 1 : 0;
					if (Offset > Length || (Offset == Length && &Section != &Host.Code.Last()))
					{ Offset -= Length + AddedNewline; continue; }
					Filename = !Section.AbsoluteFilename.IsEmpty() ? Section.AbsoluteFilename
						: !Section.VirtualPath.IsEmpty() ? Section.VirtualPath : Section.RelativeFilename;
					Diagnostic.Row = 1; Diagnostic.Column = 1;
					for (int32 Index = 0; Index < FMath::Min(Offset, Length); ++Index)
						if (Section.Code[Index] == TEXT('\n')) { ++Diagnostic.Row; Diagnostic.Column = 1; }
						else ++Diagnostic.Column;
					break;
				}
			}
			Owner->ScriptCompileError(Filename, Diagnostic);
		};
		for (const auto& Group : Result->GetVisibleGroups())
		{
			Forward(Group.Primary);
			for (const auto& Note : Group.Notes) Forward(Note);
		}
	}

	void FillScriptConstructBehavior(asCObjectType& Type)
	{
		if (Type.beh.construct != 0 || Type.engine == nullptr)
		{
			return;
		}
		auto TryBind = [&Type](asCScriptFunction* Function)
		{
			const bool bNamedConstructor = Function
				&& Function->name == Type.name
				&& Function->GetParamCount() == 0;
			if (!Function
				|| Function->id <= 0
				|| Function->GetParamCount() != 0
				|| (Function->objectType != nullptr && Function->objectType != &Type)
				|| (!Function->traits.GetTrait(asTRAIT_CONSTRUCTOR) && !bNamedConstructor))
			{
				return false;
			}
			Type.beh.construct = Function->id;
			if (Type.beh.constructors.IndexOf(Function->id) < 0)
			{
				Type.beh.constructors.PushLast(Function->id);
			}
			return true;
		};
		for (asUINT Index = 0; Index < Type.methods.GetLength(); ++Index)
		{
			if (TryBind(Type.engine->GetScriptFunction(Type.methods[Index])))
			{
				return;
			}
		}
		if (asCDefinitions* Set = Type.GetDefinitions())
		{
			for (asCScriptFunction* Function : Set->GetFunctions())
			{
				if (TryBind(Function))
				{
					return;
				}
			}
		}
	}

	void AttachRegisteredType(asCModule& Shell, asCTypeInfo* Type)
	{
		if (!Type)
		{
			return;
		}
		if (Type->nameSpace != nullptr && Shell.defaultNamespace != Type->nameSpace)
		{
			Shell.defaultNamespace = Type->nameSpace;
		}
		if (asCObjectType* Object = CastToObjectType(Type))
		{
			FillScriptConstructBehavior(*Object);
		}
		if (Type->module == &Shell)
		{
			return;
		}
		if (Type->module)
		{
			return;
		}
		if (!Type->GetDefinitions())
		{
			Type->AddRefInternal();
		}
		Type->module = &Shell;
		if (asCObjectType* Object = CastToObjectType(Type))
		{
			FillScriptConstructBehavior(*Object);
			Shell.AddClassType(Object);
			return;
		}
		if (asCEnumType* Enum = CastToEnumType(Type))
		{
			Shell.AddEnumType(Enum);
			return;
		}
		if (asCCallableType* Callable = CastToCallableType(Type))
		{
			Shell.AddCallableType(Callable);
		}
	}

	bool AttachHostDescriptorsToShell(
		asCScriptEngine& ScriptEngine,
		FAngelscriptModuleDesc& Host,
		FString& OutError)
	{
		asCModule* Shell = Host.ScriptModule;
		if (!Shell)
		{
			OutError = FString::Printf(
				TEXT("Module %s has no asCModule shell to attach."),
				*Host.ModuleName);
			return false;
		}
		for (const TSharedRef<FAngelscriptClassDesc>& ClassDesc : Host.Classes)
		{
			if (ClassDesc->bIsStaticsClass)
			{
				continue;
			}
			const FString Namespace = ClassDesc->Namespace.IsSet() ? ClassDesc->Namespace.GetValue() : FString();
			asCTypeInfo* Type = ScriptEngine.FindType(TCHAR_TO_UTF8(*Namespace), TCHAR_TO_UTF8(*ClassDesc->ClassName));
			if (!Type)
			{
				OutError = FString::Printf(
					TEXT("Registered type %s was not found for module %s."),
					*ClassDesc->ClassName,
					*Host.ModuleName);
				return false;
			}
			AttachRegisteredType(*Shell, Type);
			if (!Shell->GetType(TCHAR_TO_UTF8(*ClassDesc->ClassName), Type->nameSpace))
			{
				OutError = FString::Printf(
					TEXT("Module %s cannot look up class %s after attach."),
					*Host.ModuleName,
					*ClassDesc->ClassName);
				return false;
			}
		}
		for (const TSharedRef<FAngelscriptEnumDesc>& EnumDesc : Host.Enums)
		{
			asCTypeInfo* Type = ScriptEngine.FindType(
				TCHAR_TO_UTF8(*EnumDesc->Namespace), TCHAR_TO_UTF8(*EnumDesc->EnumName));
			if (!Type)
			{
				OutError = FString::Printf(
					TEXT("Registered enum %s was not found for module %s."),
					*EnumDesc->EnumName,
					*Host.ModuleName);
				return false;
			}
			AttachRegisteredType(*Shell, Type);
			if (!Shell->GetType(TCHAR_TO_UTF8(*EnumDesc->EnumName), Type->nameSpace))
			{
				OutError = FString::Printf(
					TEXT("Module %s cannot look up enum %s after attach."),
					*Host.ModuleName,
					*EnumDesc->EnumName);
				return false;
			}
		}
		for (const TSharedRef<FAngelscriptDelegateDesc>& DelegateDesc : Host.Delegates)
		{
			asCTypeInfo* Type = static_cast<asCTypeInfo*>(
				Shell->GetTypeInfoByName(TCHAR_TO_ANSI(*DelegateDesc->DelegateName)));
			if (!Type)
			{
				Type = static_cast<asCTypeInfo*>(
					ScriptEngine.GetTypeInfoByName(TCHAR_TO_ANSI(*DelegateDesc->DelegateName)));
			}
			if (!Type)
			{
				OutError = FString::Printf(
					TEXT("Registered delegate %s was not found for module %s."),
					*DelegateDesc->DelegateName,
					*Host.ModuleName);
				return false;
			}
			AttachRegisteredType(*Shell, Type);
			if (!Shell->GetTypeInfoByName(TCHAR_TO_ANSI(*DelegateDesc->DelegateName)))
			{
				OutError = FString::Printf(
					TEXT("Module %s cannot look up delegate %s after attach."),
					*Host.ModuleName,
					*DelegateDesc->DelegateName);
				return false;
			}
		}
		return true;
	}

	TSharedPtr<asCTypeContext, ESPMode::ThreadSafe> CreateCompilationTypeContext(
		const asCDefinitions* Graph, const asCScriptEngine& ScriptEngine)
	{
		const auto HostContext = Graph ? Graph->GetIdentityContext() : nullptr;
		asSTypeContextOptions Options = HostContext ? HostContext->GetOptions() : asSTypeContextOptions{};
		Options.UseCharacterLiterals = ScriptEngine.GetEngineProperty(asEP_USE_CHARACTER_LITERALS) != 0;
		if (HostContext)
		{
			return MakeShared<asCTypeContext, ESPMode::ThreadSafe>(Options,
				MakeShared<asCStableIdentityRegistry, ESPMode::ThreadSafe>(HostContext->GetIdentityRegistryOwner()));
		}
		return MakeShared<asCTypeContext, ESPMode::ThreadSafe>(Options);
	}

	asCDefinitions* ScriptSetFromHost(FAngelscriptModuleDesc& Host)
	{
		if (Host.RuntimeDefinitions.IsValid()) return Host.RuntimeDefinitions->Get();
		auto FindSet = [](asCTypeInfo* Type) -> asCDefinitions*
		{
			return Type ? Type->GetDefinitions() : nullptr;
		};
		for (const TSharedRef<FAngelscriptClassDesc>& ClassDesc : Host.Classes)
		{
			if (ClassDesc->bIsStaticsClass)
			{
				continue;
			}
			asCTypeInfo* Type = nullptr;
			if (auto* Shell = Host.ScriptModule)
			{
				const FString Namespace = ClassDesc->Namespace.IsSet() ? ClassDesc->Namespace.GetValue() : FString();
				Type = Shell->engine->FindType(TCHAR_TO_UTF8(*Namespace), TCHAR_TO_UTF8(*ClassDesc->ClassName));
				if (Type && Type->module != Shell) Type = nullptr;
			}
			if (asCDefinitions* Set = FindSet(Type))
			{
				return Set;
			}
		}
		for (const TSharedRef<FAngelscriptEnumDesc>& EnumDesc : Host.Enums)
		{
			asCTypeInfo* Type = Host.ScriptModule ? Host.ScriptModule->engine->FindType(
				TCHAR_TO_UTF8(*EnumDesc->Namespace), TCHAR_TO_UTF8(*EnumDesc->EnumName)) : nullptr;
			if (Type && Type->module != Host.ScriptModule) Type = nullptr;
			if (asCDefinitions* Set = FindSet(Type))
			{
				return Set;
			}
		}

		for (const TSharedRef<FAngelscriptFunctionDesc>& FunctionDesc : Host.GlobalFunctions)
		{
			if (auto* Function = static_cast<asCScriptFunction*>(FunctionDesc->ScriptFunction))
				if (asCDefinitions* Set = Function->GetDefinitions()) return Set;
		}
		if (Host.ScriptModule != nullptr)
		{
			const asUINT FnCount = Host.ScriptModule->GetFunctionCount();
			for (asUINT Index = 0; Index < FnCount; ++Index)
			{
				if (asCScriptFunction* Function = static_cast<asCScriptFunction*>(Host.ScriptModule->GetFunctionByIndex(Index)))
				{
					if (asCDefinitions* Set = Function->GetDefinitions())
					{
						return Set;
					}
				}
			}
		}
		return nullptr;
	}

	void* CastNativeUObjectReference(void* Address, const asCObjectType* From, const asCObjectType* To)
	{
		auto IsUObjectFamily = [](const asCObjectType* Type)
		{
			TSet<const asCObjectType*> Seen;
			for (; Type && !Seen.Contains(Type); Type = Type->derivedFrom)
			{
				Seen.Add(Type);
				if (Type->GetUserData() == UObject::StaticClass()) return true;
			}
			return false;
		};
		if (!Address || !IsUObjectFamily(From) || !IsUObjectFamily(To)) return nullptr;
		const UClass* SourceClass = static_cast<UClass*>(From->GetUserData());
		const UClass* TargetClass = static_cast<UClass*>(To->GetUserData());
		if (!SourceClass || !TargetClass) return nullptr;
		UObject* Object = static_cast<UObject*>(Address);
		auto Matches = [Object](const UClass* Class)
		{
			return Class->HasAnyClassFlags(CLASS_Interface) ? Object->GetClass()->ImplementsInterface(Class) : Object->IsA(Class);
		};
		return Matches(SourceClass) && Matches(TargetClass) ? Object : nullptr;
	}

	struct FBuiltModuleCandidate
	{
		TUniquePtr<asCBuilder> Builder;
		TUniquePtr<asCDefinitions> Definitions;
		TMap<asSStableKey, std::shared_ptr<void>> ClassValues;
		TArray<TPair<asEBuilderStage, bool>> ObservedStages;
		FString Error;
		bool bSucceeded = false;
	};

	void RebaseDefinitionsForUnreal(asCDefinitions* Definitions, const FAngelscriptModuleDesc& Host)
	{
		if (!Definitions)
		{
			return;
		}
		TMap<asCObjectType*, int32> OriginalSizes;
		TMap<asCObjectType*, int32> NativePrefixes;
		for (asCTypeInfo* Type : Definitions->GetTypes())
			if (asCObjectType* Object = CastToObjectType(Type)) OriginalSizes.Add(Object, Object->size);
		for (const TSharedRef<FAngelscriptClassDesc>& ClassDesc : Host.Classes)
		{
			if (!ClassDesc->bSuperIsCodeClass || !ClassDesc->CodeSuperClass) continue;
			const int32 Prefix = ClassDesc->CodeSuperClass->GetPropertiesSize();
			for (auto& Pair : OriginalSizes)
				if (FCStringAnsi::Strcmp(Pair.Key->GetName(), TCHAR_TO_ANSI(*ClassDesc->ClassName)) == 0) NativePrefixes.Add(Pair.Key, Prefix);
		}
		TSet<asCObjectType*> Rebased;
		TFunction<void(asCObjectType*)> Rebase = [&](asCObjectType* Object)
		{
			if (!Object || !OriginalSizes.Contains(Object) || Rebased.Contains(Object)) return;
			Rebased.Add(Object);
			int32 Delta = 0;
			if (asCObjectType* Parent = Object->derivedFrom; Parent && OriginalSizes.Contains(Parent))
			{
				Rebase(Parent);
				Delta = Parent->size - OriginalSizes.FindChecked(Parent);
			}
			if (const int32* Prefix = NativePrefixes.Find(Object)) Delta = FMath::Max(Delta, *Prefix - Object->basePropertyOffset);
			if (Delta <= 0) return;
			// Preserve every finalized field alignment when adding native storage.
			Delta = Align(Delta, Object->alignment);
			for (asUINT Index = 0; Index < Object->localProperties.GetLength(); ++Index)
				if (asCObjectProperty* Property = Object->localProperties[Index]) Property->byteOffset += Delta;
			Object->size += Delta;
			Object->basePropertyOffset += Delta;
		};
		for (auto& Pair : OriginalSizes) Rebase(Pair.Key);
	}

	void FinalizeCandidateAfterEmit(
		const FAngelscriptModuleDesc& Host,
		const asCDefinitions* Graph,
		FBuiltModuleCandidate& OutCandidate)
	{
		if (!OutCandidate.Builder)
		{
			OutCandidate.Error = TEXT("Builder missing during candidate finalization.");
			return;
		}
		asCBuilder& Builder = *OutCandidate.Builder;
		const UAngelscriptSettings& DiagSettings = UAngelscriptSettings::Get();
#if !UE_BUILD_SHIPPING
		if (DiagSettings.bEnableStaticCodeChecks && Builder.GetCompilationSession() != nullptr)
		{
			asCASTCheckRunner CheckRunner;
			CheckRunner.AddDefaultAICodeChecks();
			CheckRunner.Run(*Builder.GetCompilationSession(), Builder.GetCompilationSession()->GetDiagnosticsEngine());
			if (DiagSettings.bTreatAngelscriptWarningsAsErrors
				&& Builder.CaptureDiagnosticResult()->HasWarningPolicyFailure())
			{
				OutCandidate.Error = BuilderFailure(Builder);
				return;
			}
		}
#endif
		if (!Builder.GetCompileOutput())
		{
			OutCandidate.Error = TEXT("Builder produced no CompileOutput.");
			return;
		}
		OutCandidate.Definitions = Builder.TakeDefinitions();
		if (!OutCandidate.Definitions)
		{
			OutCandidate.Error = TEXT("Builder produced no definitions.");
			return;
		}
		for (const TSharedRef<FAngelscriptClassDesc>& ClassDesc : Host.Classes)
		{
			if (ClassDesc->StaticClassGlobalVariableName.IsEmpty())
			{
				continue;
			}
			const FString Namespace = ClassDesc->Namespace.IsSet() ? ClassDesc->Namespace.GetValue() : FString();
			const asCGlobalProperty* Variable = nullptr;
			for (const asCGlobalProperty* Global : OutCandidate.Definitions->GetGlobals())
			{
				if (ClassDesc->StaticClassGlobalVariableName == UTF8_TO_TCHAR(Global->name.AddressOf())
					&& Namespace == UTF8_TO_TCHAR(Global->nameSpace->name.AddressOf()))
				{
					Variable = Global;
					break;
				}
			}
			const asCObjectType* Type = Variable ? CastToObjectType(Variable->type.GetTypeInfo()) : nullptr;
			if (!Type || !Variable->type.IsReadOnly() || Variable->type.IsObjectHandle()
				|| Type->GetTemplateDefinition() != Graph->FindType("TSubclassOf") || Type->templateSubTypes.GetLength() != 1
				|| Type->templateSubTypes[0].GetTypeInfo() != Graph->FindType("UObject")
				|| Type->size != sizeof(TSubclassOf<UObject>))
			{
				OutCandidate.Error = TEXT("Missing or invalid generated class-value declaration: ") + ClassDesc->StaticClassGlobalVariableName;
				return;
			}
			OutCandidate.ClassValues.Add(Variable->GetStableKey(), std::make_shared<TSubclassOf<UObject>>(nullptr));
		}
		OutCandidate.bSucceeded = true;
	}

	bool CreateModuleCandidateBuilder(
		const FAngelscriptModuleDesc& Host,
		const asCDefinitions* Graph,
		const TSharedPtr<asCTypeContext, ESPMode::ThreadSafe>& TypeContext,
		const TConstArrayView<asCDefinitions*> AttachedScriptSets,
		const int32 InnerWorkerCount,
		const bool bIncludeJITInstructions,
		const bool bTwoPhaseDeclarationFirst,
		FBuiltModuleCandidate& OutCandidate,
		const TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe>& SharedSymbolIndex = nullptr,
		const TMap<FString, bool>* PreprocessorFlags = nullptr)
	{
		OutCandidate = FBuiltModuleCandidate();
		// A retained source section may intentionally contain no declarations:
		// deleted-file candidates must still compile before old types retire.
		if (Host.Code.IsEmpty())
		{
			OutCandidate.Error = FString::Printf(
				TEXT("Module %s has no source for Initial Builder join."),
				*Host.ModuleName);
			return false;
		}

		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
		Sources.Add(BuildBuilderSourceForHost(Host));

		asSBuilderOptions Options;
		Options.StableScope = FString::Printf(TEXT("compile-modules-initial:%s"), *Host.ModuleName);
		Options.TypeContext = TypeContext;
		Options.WorkerCount = FMath::Max(1, InnerWorkerCount);
		const UAngelscriptSettings& DiagSettings = UAngelscriptSettings::Get();
		Options.Diagnostics.bWarningsAsErrors = DiagSettings.bTreatAngelscriptWarningsAsErrors;
		Options.Diagnostics.ErrorReportLimit = FMath::Max(0, DiagSettings.DiagnosticErrorReportLimit);
		Options.bOptimizeByteCode = DiagSettings.bOptimizeByteCode;
		Options.bIncludeJITInstructions = bIncludeJITInstructions;
		Options.bTwoPhaseDeclarationFirst = bTwoPhaseDeclarationFirst;
		Options.TagSourceValueStorage = true;
		Options.ReadOnlyValueParameters = true;
		Options.NativeCallableLayouts = {sizeof(FScriptDelegate), alignof(FScriptDelegate), sizeof(FMulticastScriptDelegate), alignof(FMulticastScriptDelegate)};
		if (PreprocessorFlags != nullptr)
		{
			Options.PreprocessorFlags = *PreprocessorFlags;
			Options.PreprocessorIfdefRequiresEnabled = true;
		}
		if (SharedSymbolIndex.IsValid())
		{
			Options.SharedSymbolIndex = SharedSymbolIndex;
		}
		else
		{
			Options.Dependencies.Add(const_cast<asCDefinitions*>(Graph));
			for (asCDefinitions* Set : AttachedScriptSets)
			{
				Options.Dependencies.AddUnique(Set);
			}
		}
		OutCandidate.Builder = MakeUnique<asCBuilder>(Sources, Options);
		return true;
	}

	void BuildModuleCandidateThroughBuilder(
		FAngelscriptModuleDesc& Host,
		const asCDefinitions* Graph,
		const TSharedPtr<asCTypeContext, ESPMode::ThreadSafe>& TypeContext,
		const TConstArrayView<asCDefinitions*> AttachedScriptSets,
		const int32 InnerWorkerCount,
		const bool bIncludeJITInstructions,
		FBuiltModuleCandidate& OutCandidate,
		const TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe>& SharedSymbolIndex = nullptr,
		const FAngelscriptPreprocessorContext* PreprocessorContext = nullptr,
		FAngelscriptEngine* OwnerEngine = nullptr,
		const bool bRejectUETypeDeclarations = false)
	{
		TMap<FString, bool> PreprocessorFlagMap;
		const TMap<FString, bool>* PreprocessorFlagPtr = nullptr;
		if (PreprocessorContext != nullptr)
		{
			PreprocessorFlagMap = FAngelscriptSinglePassASTLowering::BuildPreprocessorFlagMap(*PreprocessorContext);
			PreprocessorFlagPtr = &PreprocessorFlagMap;
		}
		if (!CreateModuleCandidateBuilder(
			Host, Graph, TypeContext, AttachedScriptSets, InnerWorkerCount, bIncludeJITInstructions,
			/*bTwoPhaseDeclarationFirst=*/ false, OutCandidate, SharedSymbolIndex, PreprocessorFlagPtr))
		{
			return;
		}
		asCBuilder& Builder = *OutCandidate.Builder;
		const auto RunObserved = [&](asEBuilderStage Stage)
		{
			const bool bSucceeded = Builder.RunThrough(Stage);
			if (const auto* Result = Builder.GetStageResult(Stage))
			{
				OutCandidate.ObservedStages.Emplace(Stage, Result->Succeeded);
			}
			return bSucceeded;
		};
		const auto BroadcastPreprocessFailure = [&]()
		{
			if (!Host.bNeedsSinglePassLowering || !FAngelscriptCompilationEvents::HasListeners())
			{
				return;
			}
			FAngelscriptCompilationEvent Event;
			Event.Type = EAngelscriptCompilationEventType::PreprocessPostProcessCode;
			Event.Phase = TEXT("Preprocess.PostProcessCode");
			Event.bSucceeded = false;
			Event.bFailed = true;
			Event.PreprocessorSummary.Stage = EAngelscriptPreprocessorSummaryStage::PostProcessCode;
			Event.PreprocessorSummary.bSucceeded = false;
			Event.PreprocessorSummary.bHasError = true;
			Event.PreprocessorSummary.FileCount = 1;
			Event.PreprocessorSummary.ModuleCount = 1;
			FAngelscriptPreprocessorFileSummary FileSummary;
			FileSummary.ModuleName = Host.ModuleName;
			if (!Host.Code.IsEmpty())
			{
				FileSummary.RelativeFilename = Host.Code[0].RelativeFilename;
				FileSummary.AbsoluteFilename = !Host.Code[0].AbsoluteFilename.IsEmpty()
					? Host.Code[0].AbsoluteFilename : Host.Code[0].VirtualPath;
				FileSummary.ProcessedCodeCharacterCount = Host.Code[0].PrebuiltUtf8Source.IsValid()
					? Host.Code[0].PrebuiltUtf8Source->SourceText.Len()
					: Host.Code[0].Code.Len();
			}
			Event.PreprocessorSummary.ProcessedCodeCharacterCount = FileSummary.ProcessedCodeCharacterCount;
			Event.PreprocessorSummary.Files.Add(MoveTemp(FileSummary));
			FAngelscriptCompilationEvents::Broadcast(Event);
		};
		for (asEBuilderStage Stage : {asEBuilderStage::SourceReady, asEBuilderStage::DeclarationsCollected})
		{
			if (!RunObserved(Stage))
			{
				BroadcastPreprocessFailure();
				OutCandidate.Error = BuilderFailure(Builder);
				return;
			}
		}

		if (Host.bNeedsSinglePassLowering)
		{
			FAngelscriptPreprocessorContext LocalContext;
			const FAngelscriptPreprocessorContext* EffectiveContext = PreprocessorContext;
			if (EffectiveContext == nullptr)
			{
				LocalContext = FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext();
				EffectiveContext = &LocalContext;
			}
			FAngelscriptSinglePassModuleUnit Unit;
			Unit.Module = &Host;
			Unit.Builder = &Builder;
			if (!Host.Code.IsEmpty())
			{
				Unit.RelativeFilename = !Host.Code[0].RelativeFilename.IsEmpty()
					? Host.Code[0].RelativeFilename : Host.Code[0].VirtualPath;
				Unit.AbsoluteFilename = !Host.Code[0].AbsoluteFilename.IsEmpty()
					? Host.Code[0].AbsoluteFilename : Host.Code[0].VirtualPath;
			}
			FString LowerError;
			FString LowerFailureFilename;
			if (!FAngelscriptSinglePassASTLowering::LowerAndProjectBatch(
				*EffectiveContext, OwnerEngine, MakeArrayView(&Unit, 1), LowerError, &LowerFailureFilename))
			{
				const FString RawReason = LowerError.IsEmpty() ? TEXT("Single-pass AST lowering failed.") : LowerError;
				const FString& FailFile = !LowerFailureFilename.IsEmpty() ? LowerFailureFilename : Unit.AbsoluteFilename;
				OutCandidate.Error = !FailFile.IsEmpty()
					? FString::Printf(TEXT("Preprocess failed: %s: %s"), *FailFile, *RawReason)
					: FString::Printf(TEXT("Preprocess failed: %s"), *RawReason);
				return;
			}
			Host.bNeedsSinglePassLowering = false;
		}

		if (bRejectUETypeDeclarations
			&& (!Host.Classes.IsEmpty() || !Host.Enums.IsEmpty() || !Host.Delegates.IsEmpty()))
		{
			OutCandidate.Error = TEXT("Transient snippet fast path does not allow UE type declarations.");
			return;
		}

		for (asEBuilderStage Stage : {asEBuilderStage::DefinitionsBuilt, asEBuilderStage::LayoutsFinalized})
		{
			if (!RunObserved(Stage))
			{
				OutCandidate.Error = BuilderFailure(Builder);
				return;
			}
		}

		RebaseDefinitionsForUnreal(Builder.GetDefinitions(), Host);
		if (!RunObserved(asEBuilderStage::ByteCodeEmitted))
		{
			OutCandidate.Error = BuilderFailure(Builder);
			return;
		}
		FinalizeCandidateAfterEmit(Host, Graph, OutCandidate);
	}

	void PatchVirtualPathScriptSectionIndices(
		asCScriptEngine& ScriptEngine,
		const FAngelscriptModuleDesc& Host,
		const asCDefinitions* RegisteredDefinitions)
	{
		if (RegisteredDefinitions == nullptr
			|| Host.Code.Num() != 1
			|| !Host.Code[0].AbsoluteFilename.IsEmpty()
			|| Host.Code[0].VirtualPath.IsEmpty())
		{
			return;
		}
		const int SectionIndex = ScriptEngine.GetScriptSectionNameIndex(TCHAR_TO_UTF8(*Host.Code[0].VirtualPath));
		for (asCScriptFunction* Function : RegisteredDefinitions->GetFunctions())
		{
			if (!Function || !Function->scriptData) continue;
			Function->scriptData->scriptSectionIdx = SectionIndex;
			if (asCExecutableFunction* Executable = ScriptEngine.FindPublishedExecutable(Function->GetStableKey());
				Executable && Executable->scriptData)
			{
				Executable->scriptData->scriptSectionIdx = SectionIndex;
			}
		}
	}

	bool CommitCachedModuleArtifact(
		asCScriptEngine& ScriptEngine,
		const asCDefinitions* HostGraph,
		FAngelscriptModuleDesc& Host,
		TUniquePtr<asCDefinitions> DecodedDefs,
		TUniquePtr<asCByteCodeImage> ByteCode,
		FString& OutError,
		asCDefinitions*& OutDefinitions,
		TArray<asSDeferredByteCodeLink>* OutDeferredByteCodes)
	{
		OutDefinitions = nullptr;
		if (!DecodedDefs || !ByteCode || !HostGraph)
		{
			OutError = TEXT("Cached module artifact missing definitions or bytecode.");
			return false;
		}

		TMap<asSStableKey, std::shared_ptr<void>> ClassValues;
		for (const TSharedRef<FAngelscriptClassDesc>& ClassDesc : Host.Classes)
		{
			if (ClassDesc->StaticClassGlobalVariableName.IsEmpty())
			{
				continue;
			}
			const FString Namespace = ClassDesc->Namespace.IsSet() ? ClassDesc->Namespace.GetValue() : FString();
			const asCGlobalProperty* Variable = nullptr;
			for (const asCGlobalProperty* Global : DecodedDefs->GetGlobals())
			{
				if (ClassDesc->StaticClassGlobalVariableName == UTF8_TO_TCHAR(Global->name.AddressOf())
					&& Namespace == UTF8_TO_TCHAR(Global->nameSpace->name.AddressOf()))
				{
					Variable = Global;
					break;
				}
			}
			const asCObjectType* Type = Variable ? CastToObjectType(Variable->type.GetTypeInfo()) : nullptr;
			if (!Type || !Variable->type.IsReadOnly() || Variable->type.IsObjectHandle()
				|| Type->GetTemplateDefinition() != HostGraph->FindType("TSubclassOf") || Type->templateSubTypes.GetLength() != 1
				|| Type->templateSubTypes[0].GetTypeInfo() != HostGraph->FindType("UObject")
				|| Type->size != sizeof(TSubclassOf<UObject>))
			{
				OutError = TEXT("Cached module missing or invalid generated class-value declaration: ") + ClassDesc->StaticClassGlobalVariableName;
				return false;
			}
			ClassValues.Add(Variable->GetStableKey(), std::make_shared<TSubclassOf<UObject>>(nullptr));
		}

		DecodedDefs->AdoptEmittedByteCode(MoveTemp(ByteCode));
		TArray<TUniquePtr<asCDefinitions>> Units;
		Units.Add(MoveTemp(DecodedDefs));
		asCDefinitions* const RegisteredDefinitions = Units[0].Get();

		asCEngineCompileRegistration Registration(ScriptEngine, MoveTemp(ClassValues));
		const TMap<const asCTypeInfo*, int> EmptyTypeIds;
		const TMap<const asCScriptFunction*, int> EmptyFunctionIds;
		const asERegistrationResult Registered = Registration.Register(MoveTemp(Units), EmptyTypeIds, EmptyFunctionIds, OutDeferredByteCodes);
		if (Registered != asERegistrationResult::Succeeded)
		{
			FAngelscriptEngine* OwningEng = FAngelscriptEngine::TryGetByScriptEngine(&ScriptEngine);
			const FString Diag = OwningEng ? OwningEng->FormatDiagnostics() : FString();
			OutError = FString::Printf(TEXT("Cached module Register failed for %s: %d%s%s"),
				*Host.ModuleName, int32(Registered), Diag.IsEmpty() ? TEXT("") : TEXT(" | "), *Diag);
			return false;
		}

		const FTCHARToUTF8 NameUtf8(*Host.ModuleName);
		if (ScriptEngine.GetModule(NameUtf8.Get()))
		{
			OutError = FString::Printf(TEXT("Cached module shell name conflict: %s"), *Host.ModuleName);
			return false;
		}
		asCModule* Shell = asNEW(asCModule)(NameUtf8.Get(), &ScriptEngine);
		if (!Shell)
		{
			OutError = FString::Printf(TEXT("Could not allocate asCModule shell for cached module %s."), *Host.ModuleName);
			return false;
		}
		ScriptEngine.scriptModules.PushLast(Shell);
		ScriptEngine.scriptModulesByName.Add(Shell);
		Host.ScriptModule = Shell;

		for (const TSharedRef<FAngelscriptFunctionDesc>& FunctionDesc : Host.GlobalFunctions)
		{
			asCScriptFunction* Function = ScriptEngine.FindFunction(FunctionDesc->Semantic.StableDeclarationKey);
			if (!Function || Shell->AttachDeclaredGlobalFunction(Function) < 0)
			{
				OutError = FString::Printf(TEXT("Cached module %s failed to attach global function %s."), *Host.ModuleName, *FunctionDesc->FunctionName);
				return false;
			}
			FunctionDesc->ScriptFunction = Function;
		}

		if (!AttachHostDescriptorsToShell(ScriptEngine, Host, OutError))
		{
			return false;
		}

		for (asCTypeInfo* Type : RegisteredDefinitions->GetTypes())
		{
			if (asCObjectType* Object = CastToObjectType(Type);
				Object && Object->IsInterface() && Object->GetDefinitions() == RegisteredDefinitions)
			{
				AttachRegisteredType(*Shell, Object);
			}
		}

		PatchVirtualPathScriptSectionIndices(ScriptEngine, Host, RegisteredDefinitions);

		Host.RuntimeDefinitions = MakeShared<asCDefinitionGraphLease, ESPMode::ThreadSafe>(RegisteredDefinitions->RetainGraph());
		OutDefinitions = RegisteredDefinitions;
		return true;
	}

	bool CommitBuiltModuleCandidate(
		asCScriptEngine& ScriptEngine,
		FAngelscriptModuleDesc& Host,
		FBuiltModuleCandidate& Candidate,
		const bool bReplaceExisting,
		int32& TempNameIndex,
		FString& OutError,
		asCDefinitions*& OutDefinitions,
		const TFunction<void(asEBuilderStage, bool)>& ObserveStage,
		const TFunction<void(const FAngelscriptModuleDesc&, const asCDefinitions&, FBuiltByteCodeCapture&&)>& OnModuleCommitted = {},
		const bool bRetainBuilder = false,
		const bool bEncodeByteCodeForCache = true,
		TArray<asSDeferredByteCodeLink>* OutDeferredByteCodes = nullptr)
	{
		OutDefinitions = nullptr;
		if (ObserveStage)
		{
			for (const TPair<asEBuilderStage, bool>& Observed : Candidate.ObservedStages)
			{
				ObserveStage(Observed.Key, Observed.Value);
			}
		}
		if (Candidate.Builder)
		{
			ForwardBuilderDiagnostics(*Candidate.Builder, Host, ScriptEngine);
		}
		if (!Candidate.bSucceeded)
		{
			OutError = Candidate.Error;
			return false;
		}

		const asCCompileOutput* Output = Candidate.Builder->GetCompileOutput();
		TArray<TUniquePtr<asCDefinitions>> Units;
		Units.Add(MoveTemp(Candidate.Definitions));
		asCModule* Relocated = nullptr;
		FString RelocatedName;
		if (bReplaceExisting)
		{
			Relocated = static_cast<asCModule*>(
				ScriptEngine.GetModule(TCHAR_TO_ANSI(*Host.ModuleName)));
			if (Relocated)
			{
				RelocatedName = UTF8_TO_TCHAR(Relocated->GetName());
				const FString TrashName = FString::Printf(
					TEXT("%s_RELOAD_%d"),
					*Host.ModuleName,
					TempNameIndex++);
				Relocated->SetName(TCHAR_TO_ANSI(*TrashName));
			}
		}
		asCEngineCompileRegistration Registration(ScriptEngine, MoveTemp(Candidate.ClassValues));
		asCDefinitions* const RegisteredDefinitions = Units[0].Get();
		FBuiltByteCodeCapture ByteCodeCapture;
		if (OnModuleCommitted)
		{
			if (const asCByteCodeImage* EmittedBC = RegisteredDefinitions ? RegisteredDefinitions->PeekEmittedByteCode() : nullptr)
			{
				ByteCodeCapture.Requirements = EmittedBC->Requirements;
				if (!bEncodeByteCodeForCache
					|| asCByteCodeImageCodec::Encode(*EmittedBC, ByteCodeCapture.EncodedBytes) == asEByteCodeImageStatus::Succeeded)
				{
					ByteCodeCapture.bValid = true;
				}
			}
			else if (!bEncodeByteCodeForCache)
			{
				ByteCodeCapture.bValid = true;
			}
		}
		const asERegistrationResult Registered =
			Registration.Register(MoveTemp(Units), *Output, OutDeferredByteCodes);
		if (Registered != asERegistrationResult::Succeeded)
		{
			if (Relocated)
			{
				Relocated->SetName(TCHAR_TO_ANSI(*RelocatedName));
			}
			OutError = FString::Printf(
				TEXT("Register failed: %d"),
				int32(Registered));
			return false;
		}
		for (const TSharedRef<FAngelscriptModuleDesc>& OutputModule :
			Output->GetDefinitionOutput().GetModules())
		{
			if (OutputModule->ModuleName != Host.ModuleName || !OutputModule->ScriptModule)
			{
				continue;
			}
			Host.ScriptModule = OutputModule->ScriptModule;
			Host.GlobalFunctions = OutputModule->GlobalFunctions;
			for (const TSharedRef<FAngelscriptDelegateDesc>& Projected : OutputModule->Delegates)
			{
				bool bExists = false;
				for (const TSharedRef<FAngelscriptDelegateDesc>& Existing : Host.Delegates)
				{
					if (Existing->DelegateName != Projected->DelegateName)
					{
						continue;
					}
					bExists = true;
					Existing->bIsDynamic = Projected->bIsDynamic;
					Existing->bIsMulticast = Projected->bIsMulticast;
					if (!Existing->Signature.IsValid())
					{
						Existing->Signature = Projected->Signature;
					}
					break;
				}
				if (!bExists)
				{
					Host.Delegates.Add(Projected);
				}
			}
			break;
		}
		if (Host.ScriptModule == nullptr)
		{
			OutError = FString::Printf(
				TEXT("Module %s received no asCModule shell."),
				*Host.ModuleName);
			return false;
		}
		if (!AttachHostDescriptorsToShell(ScriptEngine, Host, OutError)) return false;
		// Pure script interfaces have no UE reflection descriptor, but still
		// belong to the module that compiled their definition graph.
		for (asCTypeInfo* Type : RegisteredDefinitions->GetTypes())
		{
			if (asCObjectType* Object = CastToObjectType(Type);
				Object && Object->IsInterface() && Object->GetDefinitions() == RegisteredDefinitions)
			{
				AttachRegisteredType(*Host.ScriptModule, Object);
			}
		}
        // The detached Builder groups declarations by module identity. Keep the
        // memory provider's authored source identity on both registered views.
        PatchVirtualPathScriptSectionIndices(ScriptEngine, Host, RegisteredDefinitions);

		Host.RuntimeDefinitions = MakeShared<asCDefinitionGraphLease, ESPMode::ThreadSafe>(RegisteredDefinitions->RetainGraph());
		if (bRetainBuilder && Candidate.Builder)
		{
			Host.StaticJITRetainedBuilder = TSharedPtr<asCBuilder, ESPMode::ThreadSafe>(Candidate.Builder.Release());
		}
		if (OnModuleCommitted && ByteCodeCapture.bValid)
		{
			OnModuleCommitted(Host, *RegisteredDefinitions, MoveTemp(ByteCodeCapture));
		}
		OutDefinitions = RegisteredDefinitions;
		return true;
	}

	static FCriticalSection GEngineTypeContextLock;
	static TMap<const asCScriptEngine*, TSharedPtr<asCTypeContext, ESPMode::ThreadSafe>> GEngineTypeContexts;
	static TMap<const asCScriptEngine*, TMap<FString, asCDefinitions*>> GEnginePublishedScriptSets;

	TSharedPtr<asCTypeContext, ESPMode::ThreadSafe> GetOrCreateEngineTypeContext(
		const asCDefinitions* Graph,
		const asCScriptEngine& ScriptEngine)
	{
		FScopeLock Lock(&GEngineTypeContextLock);
		if (TSharedPtr<asCTypeContext, ESPMode::ThreadSafe>* Existing = GEngineTypeContexts.Find(&ScriptEngine))
		{
			if (Existing->IsValid())
			{
				return *Existing;
			}
		}
		TSharedPtr<asCTypeContext, ESPMode::ThreadSafe> Created = CreateCompilationTypeContext(Graph, ScriptEngine);
		GEngineTypeContexts.Add(&ScriptEngine, Created);
		return Created;
	}

	void RecordPublishedScriptSet(const asCScriptEngine* ScriptEngine, const FString& ModuleName, asCDefinitions* Set)
	{
		if (ScriptEngine == nullptr || ModuleName.IsEmpty() || Set == nullptr || ModuleName.Contains(TEXT("Immediate.")))
		{
			return;
		}
		FScopeLock Lock(&GEngineTypeContextLock);
		GEnginePublishedScriptSets.FindOrAdd(ScriptEngine).Add(ModuleName, Set);
	}

	void RemovePublishedScriptSet(const asCScriptEngine* ScriptEngine, const FString& ModuleName)
	{
		if (ScriptEngine == nullptr || ModuleName.IsEmpty())
		{
			return;
		}
		FScopeLock Lock(&GEngineTypeContextLock);
		if (TMap<FString, asCDefinitions*>* Map = GEnginePublishedScriptSets.Find(ScriptEngine))
		{
			Map->Remove(ModuleName);
		}
	}

	void CollectPublishedScriptSets(
		const asCScriptEngine* ScriptEngine,
		const TSet<FString>& ExcludeModuleNames,
		TArray<asCDefinitions*>& OutSets)
	{
		if (ScriptEngine == nullptr)
		{
			return;
		}
		FScopeLock Lock(&GEngineTypeContextLock);
		if (const TMap<FString, asCDefinitions*>* Map = GEnginePublishedScriptSets.Find(ScriptEngine))
		{
			for (const TPair<FString, asCDefinitions*>& Pair : *Map)
			{
				if (Pair.Value != nullptr && !ExcludeModuleNames.Contains(Pair.Key))
				{
					OutSets.AddUnique(Pair.Value);
				}
			}
		}
	}

	TMap<FString, asCDefinitions*> SnapshotPublishedScriptSets(const asCScriptEngine* ScriptEngine)
	{
		if (ScriptEngine == nullptr)
		{
			return {};
		}
		FScopeLock Lock(&GEngineTypeContextLock);
		if (const TMap<FString, asCDefinitions*>* Map = GEnginePublishedScriptSets.Find(ScriptEngine))
		{
			return *Map;
		}
		return {};
	}

	void RestorePublishedScriptSets(const asCScriptEngine* ScriptEngine, TMap<FString, asCDefinitions*>&& Saved)
	{
		if (ScriptEngine == nullptr)
		{
			return;
		}
		FScopeLock Lock(&GEngineTypeContextLock);
		if (Saved.IsEmpty())
		{
			GEnginePublishedScriptSets.Remove(ScriptEngine);
		}
		else
		{
			GEnginePublishedScriptSets.Add(ScriptEngine, MoveTemp(Saved));
		}
	}

	void ClearEngineTypeContext(const asCScriptEngine* ScriptEngine)
	{
		if (ScriptEngine == nullptr)
		{
			return;
		}
		FScopeLock Lock(&GEngineTypeContextLock);
		GEngineTypeContexts.Remove(ScriptEngine);
		GEnginePublishedScriptSets.Remove(ScriptEngine);
	}

	bool CompileInitialModulesThroughBuilder(
		asCScriptEngine& ScriptEngine,
		const TArray<TSharedRef<FAngelscriptModuleDesc>>& Modules,
		const bool bReplaceExisting,
		int32& TempNameIndex,
		FString& OutError,
		FString* OutFailureFilename,
        const TFunction<void(const TSharedRef<FAngelscriptModuleDesc>&,asEBuilderStage,bool)>& ObserveStage,
		TConstArrayView<asCDefinitions*> InitialAttachedScriptSets,
		const TFunction<void(const FAngelscriptModuleDesc&, const asCDefinitions&, FBuiltByteCodeCapture&&)>& OnModuleCommitted,
		TArray<asCDefinitions*>* OutAttachedScriptSets,
		TSharedPtr<asCTypeContext, ESPMode::ThreadSafe> SharedTypeContext,
		const bool bRetainBuildersForStaticJIT,
		const bool bEncodeByteCodeForCache,
		const TSet<const asCDefinitions*>* ExcludedScriptSets)
	{
		TArray<TSharedRef<FAngelscriptModuleDesc>> Pending;
		TSet<FString> SeenNames;
		for (const TSharedRef<FAngelscriptModuleDesc>& Module : Modules)
		{
			if (Module->bLoadedPrecompiledCode || Module->ScriptModule != nullptr)
			{
				continue;
			}
			if (Module->ModuleName.IsEmpty())
			{
				OutError = TEXT("Initial Builder join requires ModuleName.");
				return false;
			}
			if (SeenNames.Contains(Module->ModuleName))
			{
				OutError = FString::Printf(
					TEXT("Duplicate module %s"),
					*Module->ModuleName);
				return false;
			}
			SeenNames.Add(Module->ModuleName);
			Pending.Add(Module);
		}
		if (Pending.IsEmpty())
		{
			return true;
		}

		FString HostDiagnostic;
		if (!FAngelscriptBind::EnsureSharedDefinitionsCollection(HostDiagnostic))
		{
			OutError = HostDiagnostic.IsEmpty()
				? TEXT("Process host capture failed.")
				: HostDiagnostic;
			return false;
		}
		const UE::Angelscript::Private::FAngelscriptBindCollection* Host =
			FAngelscriptBind::GetSharedDefinitionsCollection();
		const asCDefinitions* Graph = Host ? Host->GetSharedDefinitions() : nullptr;
		if (!Graph || Graph->GetState() != asEDefinitionState::Frozen)
		{
			OutError = TEXT("HostProcess graph is not frozen.");
			return false;
		}
		FAngelscriptEngine* OwningEngine = FAngelscriptEngine::TryGetByScriptEngine(&ScriptEngine);
		if (OwningEngine == nullptr)
		{
			OwningEngine = FAngelscriptEngine::TryGetCurrentEngine();
		}
		if (FAngelscriptTypeDatabase* TypeDatabase = OwningEngine ? OwningEngine->GetTypeDatabase() : nullptr)
		{
			if (!TypeDatabase->TypesByAngelscriptName.Contains(TEXT("int")))
			{
				FAngelscriptType::Register(*TypeDatabase, MakeShared<FIntType>());
			}
		}

		// Deterministic lexical ordering by ModuleName.
		Pending.Sort([](const auto& Left, const auto& Right)
		{
			return Left->ModuleName.Compare(Right->ModuleName, ESearchCase::CaseSensitive) < 0;
		});

		const auto TypeContext = SharedTypeContext.IsValid() ? SharedTypeContext : GetOrCreateEngineTypeContext(Graph, ScriptEngine);
		const int32 TotalWorkers = FAngelscriptThreadingPolicy::ResolveCompilerWorkerCount();
		TArray<asCDefinitions*> AttachedScriptSets;
		AttachedScriptSets.Append(InitialAttachedScriptSets.GetData(), InitialAttachedScriptSets.Num());

		TUniquePtr<asCSharedSymbolIndex> SharedSymbolIndex;
		bool bSharedIndexReady = false;
		if (TypeContext.IsValid() && Graph != nullptr)
		{
			SharedSymbolIndex = MakeUnique<asCSharedSymbolIndex>(TypeContext.ToSharedRef());
			bSharedIndexReady = SharedSymbolIndex->SetHostDefinitions(const_cast<asCDefinitions*>(Graph))
				&& SharedSymbolIndex->AppendDefinitionsBatch(InitialAttachedScriptSets, ExcludedScriptSets);
		}

		const bool bIncludeJITInstructions =
			ScriptEngine.GetEngineProperty(asEP_INCLUDE_JIT_INSTRUCTIONS) != 0;

		const TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe> InitialSnapshot =
			bSharedIndexReady
				? TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe>(SharedSymbolIndex->FreezeSnapshot())
				: nullptr;

		FAngelscriptEngine* OwnerEngine = FAngelscriptEngine::TryGetByScriptEngine(&ScriptEngine);
		const FAngelscriptPreprocessorContext PreprocessorContext =
			(OwnerEngine != nullptr && FAngelscriptEngine::TryGetCurrentEngine() != OwnerEngine)
				? FAngelscriptPreprocessorContext::CreateFromEngine(*OwnerEngine)
				: FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext();
		const TMap<FString, bool> PreprocessorFlagMap =
			FAngelscriptSinglePassASTLowering::BuildPreprocessorFlagMap(PreprocessorContext);

		// Single-module fast path: no sibling cross-module dependencies exist, so run the
		// single-phase Builder directly (avoids two-phase snapshot overhead and preserves
		// exact single-module stage-failure observability).
		if (Pending.Num() == 1)
		{
			FBuiltModuleCandidate SingleCandidate;
			BuildModuleCandidateThroughBuilder(
				*Pending[0],
				Graph,
				TypeContext,
				AttachedScriptSets,
				TotalWorkers,
				bIncludeJITInstructions,
				SingleCandidate,
				InitialSnapshot,
				&PreprocessorContext,
				OwnerEngine);
			asCDefinitions* CompiledDefinitions = nullptr;
			if (!CommitBuiltModuleCandidate(
				ScriptEngine,
				*Pending[0],
				SingleCandidate,
				bReplaceExisting,
				TempNameIndex,
				OutError,
				CompiledDefinitions,
				[&](asEBuilderStage Stage, bool bSucceeded)
				{
					if (ObserveStage)
					{
						ObserveStage(Pending[0], Stage, bSucceeded);
					}
				},
				OnModuleCommitted,
				bRetainBuildersForStaticJIT,
				bEncodeByteCodeForCache))
			{
				if (OutFailureFilename && !Pending[0]->Code.IsEmpty())
				{
					*OutFailureFilename = Pending[0]->Code[0].AbsoluteFilename;
				}
				return false;
			}
			AttachedScriptSets.AddUnique(CompiledDefinitions);
			RecordPublishedScriptSet(&ScriptEngine, Pending[0]->ModuleName, CompiledDefinitions);
			if (OutAttachedScriptSets)
			{
				*OutAttachedScriptSets = MoveTemp(AttachedScriptSets);
			}
			return true;
		}

		// =====================================================================
		// 3-Barrier Two-Phase Parallel Pipeline
		//   Phase 1A (Parallel): SourceReady -> DeclarationsCollected for ALL modules
		//   Phase 1B (Minimal AST declaration-type waves): DeclarationsResolved ->
		//       DefinitionsBuilt -> LayoutsFinalized -> UE Rebase -> DefinitionsFrozen
		//   Phase 2  (100% Parallel across ALL modules, zero wave barriers):
		//       RefreshSharedSymbolIndex(FullSnapshot) -> BodiesAnalyzed ->
		//       ASTVerified -> ByteCodeEmitted
		// =====================================================================
		TArray<FBuiltModuleCandidate> Candidates;
		Candidates.SetNum(Pending.Num());

		auto RunObservedStage = [](FBuiltModuleCandidate& Candidate, asEBuilderStage Stage) -> bool
		{
			asCBuilder& Builder = *Candidate.Builder;
			const bool bSucceeded = Builder.RunThrough(Stage);
			if (const auto* Result = Builder.GetStageResult(Stage))
			{
				Candidate.ObservedStages.Emplace(Stage, Result->Succeeded);
			}
			if (!bSucceeded)
			{
				Candidate.Error = BuilderFailure(Builder);
			}
			return bSucceeded;
		};

		// Barrier 1: Phase 1A — parallel lex + preprocess + declaration AST collection for ALL modules.
		const int32 InnerWorkers = Pending.Num() == 1 ? TotalWorkers : 1;
		auto RunPhase1AOne = [&](int32 Index)
		{
			FBuiltModuleCandidate& Candidate = Candidates[Index];
			if (!CreateModuleCandidateBuilder(
				*Pending[Index],
				Graph,
				TypeContext,
				AttachedScriptSets,
				InnerWorkers,
				bIncludeJITInstructions,
				/*bTwoPhaseDeclarationFirst=*/ bSharedIndexReady,
				Candidate,
				InitialSnapshot,
				&PreprocessorFlagMap))
			{
				return;
			}
			if (!RunObservedStage(Candidate, asEBuilderStage::SourceReady)) return;
			RunObservedStage(Candidate, asEBuilderStage::DeclarationsCollected);
		};
		if (TotalWorkers > 1 && Pending.Num() > 1)
		{
			ParallelFor(Pending.Num(), RunPhase1AOne, EParallelForFlags::Unbalanced);
		}
		else
		{
			for (int32 Index = 0; Index < Pending.Num(); ++Index)
			{
				RunPhase1AOne(Index);
			}
		}

		// Check Phase 1A failures deterministically in lexical order.
		for (int32 Index = 0; Index < Pending.Num(); ++Index)
		{
			if (!Candidates[Index].Error.IsEmpty()
				|| !Candidates[Index].Builder
				|| Candidates[Index].Builder->GetStage() != asEBuilderStage::DeclarationsCollected)
			{
				if (Candidates[Index].Builder)
				{
					ForwardBuilderDiagnostics(*Candidates[Index].Builder, *Pending[Index], ScriptEngine);
				}
				if (ObserveStage)
				{
					for (const TPair<asEBuilderStage, bool>& Observed : Candidates[Index].ObservedStages)
					{
						ObserveStage(Pending[Index], Observed.Key, Observed.Value);
					}
				}
				if (FAngelscriptCompilationEvents::HasListeners())
				{
					FAngelscriptCompilationEvent Event;
					Event.Type = EAngelscriptCompilationEventType::PreprocessPostProcessCode;
					Event.Phase = TEXT("Preprocess.PostProcessCode");
					Event.bSucceeded = false;
					Event.bFailed = true;
					Event.PreprocessorSummary.Stage = EAngelscriptPreprocessorSummaryStage::PostProcessCode;
					Event.PreprocessorSummary.bSucceeded = false;
					Event.PreprocessorSummary.bHasError = true;
					for (const TSharedRef<FAngelscriptModuleDesc>& PendingMod : Pending)
					{
						if (!PendingMod->bNeedsSinglePassLowering)
						{
							continue;
						}
						FAngelscriptPreprocessorFileSummary FileSummary;
						FileSummary.ModuleName = PendingMod->ModuleName;
						if (!PendingMod->Code.IsEmpty())
						{
							FileSummary.RelativeFilename = PendingMod->Code[0].RelativeFilename;
							FileSummary.AbsoluteFilename = !PendingMod->Code[0].AbsoluteFilename.IsEmpty()
								? PendingMod->Code[0].AbsoluteFilename : PendingMod->Code[0].VirtualPath;
							FileSummary.ProcessedCodeCharacterCount = PendingMod->Code[0].PrebuiltUtf8Source.IsValid()
								? PendingMod->Code[0].PrebuiltUtf8Source->SourceText.Len()
								: PendingMod->Code[0].Code.Len();
						}
						Event.PreprocessorSummary.ProcessedCodeCharacterCount += FileSummary.ProcessedCodeCharacterCount;
						Event.PreprocessorSummary.Files.Add(MoveTemp(FileSummary));
					}
					Event.PreprocessorSummary.FileCount = Event.PreprocessorSummary.Files.Num();
					Event.PreprocessorSummary.ModuleCount = Event.PreprocessorSummary.Files.Num();
					if (Event.PreprocessorSummary.FileCount > 0)
					{
						FAngelscriptCompilationEvents::Broadcast(Event);
					}
				}
				OutError = Candidates[Index].Error.IsEmpty() ? TEXT("Phase 1A declaration collection failed.") : Candidates[Index].Error;
				if (OutFailureFilename && !Pending[Index]->Code.IsEmpty())
				{
					*OutFailureFilename = Pending[Index]->Code[0].AbsoluteFilename;
				}
				return false;
			}
		}

		// Single-pass AST lowering and UE descriptor projection across all raw-source modules
		// right after DeclarationsCollected and before building the AST dependency graph.
		TArray<FAngelscriptSinglePassModuleUnit> SinglePassUnits;
		for (int32 Index = 0; Index < Pending.Num(); ++Index)
		{
			if (Pending[Index]->bNeedsSinglePassLowering)
			{
				FAngelscriptSinglePassModuleUnit& Unit = SinglePassUnits.AddDefaulted_GetRef();
				Unit.Module = &Pending[Index].Get();
				Unit.Builder = Candidates[Index].Builder.Get();
				if (!Pending[Index]->Code.IsEmpty())
				{
					Unit.RelativeFilename = !Pending[Index]->Code[0].RelativeFilename.IsEmpty()
						? Pending[Index]->Code[0].RelativeFilename : Pending[Index]->Code[0].VirtualPath;
					Unit.AbsoluteFilename = !Pending[Index]->Code[0].AbsoluteFilename.IsEmpty()
						? Pending[Index]->Code[0].AbsoluteFilename : Pending[Index]->Code[0].VirtualPath;
				}
			}
		}
		if (!SinglePassUnits.IsEmpty())
		{
			if (!FAngelscriptSinglePassASTLowering::LowerAndProjectBatch(
				PreprocessorContext, OwnerEngine, SinglePassUnits, OutError, OutFailureFilename))
			{
				const FString RawReason = OutError.IsEmpty() ? TEXT("Single-pass AST lowering failed.") : OutError;
				if (OutFailureFilename && !OutFailureFilename->IsEmpty())
				{
					OutError = FString::Printf(TEXT("Preprocess failed: %s: %s"), **OutFailureFilename, *RawReason);
				}
				else
				{
					OutError = FString::Printf(TEXT("Preprocess failed: %s"), *RawReason);
				}
				return false;
			}
			for (FAngelscriptSinglePassModuleUnit& Unit : SinglePassUnits)
			{
				Unit.Module->bNeedsSinglePassLowering = false;
			}
		}

		// Build exact AST declaration-type dependency graph (replacing the old ad-hoc text scan).
		TMap<FString, int32> ModuleIndices;
		TMap<FString, int32> TypeOwners;
		TMap<FString, int32> ConstOwners;
		auto RegisterOwner = [](TMap<FString, int32>& Map, const FString& Name, int32 OwnerIdx)
		{
			if (Name.IsEmpty()) return;
			if (int32* Prev = Map.Find(Name))
			{
				if (*Prev != OwnerIdx) *Prev = INDEX_NONE;
			}
			else
			{
				Map.Add(Name, OwnerIdx);
			}
		};
		for (int32 Index = 0; Index < Pending.Num(); ++Index)
		{
			ModuleIndices.Add(Pending[Index]->ModuleName, Index);
			const asCCompilationSession* Session = Candidates[Index].Builder->GetCompilationSession();
			const asCTranslationUnitDecl* TU = Session ? Session->GetTranslationUnit() : nullptr;
			if (!TU) continue;
			TFunction<void(const asCDeclContext&, const FString&)> CollectDeclaredSymbols =
				[&](const asCDeclContext& Ctx, const FString& Scope)
			{
				for (const asCDecl* Decl : Ctx.GetDecls())
				{
					if (const auto* Ns = dyn_cast<asCNamespaceDecl>(Decl))
					{
						const FString NextScope = Scope.IsEmpty() ? Ns->GetName() : (Scope + TEXT("::") + Ns->GetName());
						CollectDeclaredSymbols(*Ns, NextScope);
					}
					else if (const auto* Rec = dyn_cast<asCRecordDecl>(Decl))
					{
						const FString QName = Scope.IsEmpty() ? Rec->GetName() : (Scope + TEXT("::") + Rec->GetName());
						RegisterOwner(TypeOwners, Rec->GetName(), Index);
						RegisterOwner(TypeOwners, QName, Index);
						RegisterOwner(ConstOwners, Rec->GetName(), Index);
						RegisterOwner(ConstOwners, QName, Index);
						CollectDeclaredSymbols(*Rec, QName);
					}
					else if (const auto* Callable = dyn_cast<asCCallableTypeDecl>(Decl))
					{
						const FString QName = Scope.IsEmpty() ? Callable->GetName() : (Scope + TEXT("::") + Callable->GetName());
						RegisterOwner(TypeOwners, Callable->GetName(), Index);
						RegisterOwner(TypeOwners, QName, Index);
					}
					else if (const auto* Alias = dyn_cast<asCTypeAliasDecl>(Decl))
					{
						const FString QName = Scope.IsEmpty() ? Alias->GetName() : (Scope + TEXT("::") + Alias->GetName());
						RegisterOwner(TypeOwners, Alias->GetName(), Index);
						RegisterOwner(TypeOwners, QName, Index);
					}
					else if (const auto* EnumConst = dyn_cast<asCEnumConstantDecl>(Decl))
					{
						const FString QName = Scope.IsEmpty() ? EnumConst->GetName() : (Scope + TEXT("::") + EnumConst->GetName());
						RegisterOwner(ConstOwners, EnumConst->GetName(), Index);
						RegisterOwner(ConstOwners, QName, Index);
					}
					else if (const auto* Var = dyn_cast<asCVarDecl>(Decl))
					{
						if (Var->GetTypeSyntax().bConst)
						{
							const FString QName = Scope.IsEmpty() ? Var->GetName() : (Scope + TEXT("::") + Var->GetName());
							RegisterOwner(ConstOwners, Var->GetName(), Index);
							RegisterOwner(ConstOwners, QName, Index);
						}
					}
				}
			};
			CollectDeclaredSymbols(*TU, FString());
		}

		TArray<TSet<int32>> StrictLayoutDeps;
		TArray<TSet<int32>> DeclTypeDeps;
		StrictLayoutDeps.SetNum(Pending.Num());
		DeclTypeDeps.SetNum(Pending.Num());

		auto ResolveTypeOwner = [&](const FString& RawName, const FString& Scope) -> int32
		{
			if (RawName.IsEmpty()) return INDEX_NONE;
			if (!Scope.IsEmpty() && !RawName.Contains(TEXT("::")))
			{
				if (const int32* Found = TypeOwners.Find(Scope + TEXT("::") + RawName))
				{
					if (*Found != INDEX_NONE) return *Found;
				}
			}
			if (const int32* Found = TypeOwners.Find(RawName))
			{
				return *Found;
			}
			const int32 ColonIdx = RawName.Find(TEXT("::"), ESearchCase::CaseSensitive, ESearchDir::FromEnd);
			if (ColonIdx != INDEX_NONE && ColonIdx + 2 < RawName.Len())
			{
				if (const int32* Found = TypeOwners.Find(RawName.Mid(ColonIdx + 2)))
				{
					return *Found;
				}
			}
			return INDEX_NONE;
		};

		for (int32 Index = 0; Index < Pending.Num(); ++Index)
		{
			for (const FString& Import : Pending[Index]->ImportedModules)
			{
				if (const int32* Owner = ModuleIndices.Find(Import); Owner && *Owner != Index)
				{
					DeclTypeDeps[Index].Add(*Owner);
				}
			}
			const asCCompilationSession* Session = Candidates[Index].Builder->GetCompilationSession();
			const asCTranslationUnitDecl* TU = Session ? Session->GetTranslationUnit() : nullptr;
			if (!TU) continue;

			const TConstArrayView<asSDirectiveProcessResult> Preprocessed = Candidates[Index].Builder->GetPreprocessedSources();

			TFunction<void(const asSTypeSyntax&, const FString&, bool)> RecordTypeSyntax =
				[&](const asSTypeSyntax& Syntax, const FString& Scope, bool bStrictLayout)
			{
				if (!Syntax.IsValid()) return;
				const FString QName = Syntax.GetQualifiedName();
				const int32 Owner = ResolveTypeOwner(QName, Scope);
				if (Owner != INDEX_NONE && Owner != Index)
				{
					DeclTypeDeps[Index].Add(Owner);
					if (bStrictLayout && !Syntax.bHandle && Syntax.Reference == asETypeReferenceDirection::None)
					{
						StrictLayoutDeps[Index].Add(Owner);
					}
				}
				for (const asSTypeSyntax& Arg : Syntax.GenericArguments)
				{
					// Generic arguments (e.g. TArray<S>) need the type's definition in Phase 1B,
					// but container storage is heap-allocated so it is not a direct value-layout cycle.
					RecordTypeSyntax(Arg, Scope, /*bStrictLayout=*/ false);
				}
			};

			auto RecordInitializerConstTokens = [&](const asCSourceRange& Range)
			{
				if (!Range.IsOrdered()) return;
				for (const asSDirectiveProcessResult& Source : Preprocessed)
				{
					if (Source.SnapshotID != Range.Begin.SnapshotID) continue;
					for (const asCToken& Tok : Source.ActiveTokens)
					{
						if (Tok.Kind == asETokenKind::Identifier
							&& Tok.Range.Begin.FileID == Range.Begin.FileID
							&& Tok.Range.Begin.ByteOffset >= Range.Begin.ByteOffset
							&& Tok.Range.End.ByteOffset <= Range.End.ByteOffset)
						{
							TConstArrayView<uint8> Bytes;
							asCSourceManager SrcMgr(Session->GetASTContext().GetSources());
							if (SrcMgr.TryGetBytes(Tok.Range, Bytes) && !Bytes.IsEmpty())
							{
								const FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
								const FString Ident = FString::ConstructFromPtrSize(Conv.Get(), Conv.Length());
								if (const int32* Owner = ConstOwners.Find(Ident); Owner && *Owner != INDEX_NONE && *Owner != Index)
								{
									DeclTypeDeps[Index].Add(*Owner);
								}
							}
						}
					}
				}
			};

			TFunction<void(const asCDeclContext&, const FString&, bool)> CollectDeclEdges =
				[&](const asCDeclContext& Ctx, const FString& Scope, bool bInsideRecord)
			{
				for (const asCDecl* Decl : Ctx.GetDecls())
				{
					if (const auto* Ns = dyn_cast<asCNamespaceDecl>(Decl))
					{
						const FString NextScope = Scope.IsEmpty() ? Ns->GetName() : (Scope + TEXT("::") + Ns->GetName());
						CollectDeclEdges(*Ns, NextScope, false);
					}
					else if (const auto* Rec = dyn_cast<asCRecordDecl>(Decl))
					{
						for (const FString& BaseName : Rec->GetUnresolvedBases())
						{
							const int32 Owner = ResolveTypeOwner(BaseName, Scope);
							if (Owner != INDEX_NONE && Owner != Index)
							{
								StrictLayoutDeps[Index].Add(Owner);
								DeclTypeDeps[Index].Add(Owner);
							}
						}
						const FString NextScope = Scope.IsEmpty() ? Rec->GetName() : (Scope + TEXT("::") + Rec->GetName());
						CollectDeclEdges(*Rec, NextScope, true);
					}
					else if (const auto* Var = dyn_cast<asCVarDecl>(Decl))
					{
						const bool bStrictField = bInsideRecord
							&& !Var->GetTypeSyntax().bHandle
							&& Var->GetTypeSyntax().Reference == asETypeReferenceDirection::None;
						RecordTypeSyntax(Var->GetTypeSyntax(), Scope, bStrictField);
						if (!bInsideRecord && Var->HasDeferredInitializer())
						{
							const auto& Syn = Var->GetTypeSyntax();
							const bool bAuto = Syn.NameParts.Num() == 1 && Syn.NameParts[0] == TEXT("auto");
							if (Syn.bConst || bAuto)
							{
								RecordInitializerConstTokens(Var->GetDeferredInitializerRange());
							}
						}
					}
					else if (const auto* Fn = dyn_cast<asCFunctionDecl>(Decl))
					{
						RecordTypeSyntax(Fn->GetReturnTypeSyntax(), Scope, false);
						for (const asCVarDecl* Param : Fn->GetParameters())
						{
							if (Param) RecordTypeSyntax(Param->GetTypeSyntax(), Scope, false);
						}
					}
					else if (const auto* Callable = dyn_cast<asCCallableTypeDecl>(Decl))
					{
						RecordTypeSyntax(Callable->GetReturnTypeSyntax(), Scope, false);
						for (const asCVarDecl* Param : Callable->GetParameters())
						{
							if (Param) RecordTypeSyntax(Param->GetTypeSyntax(), Scope, false);
						}
					}
					else if (const auto* Alias = dyn_cast<asCTypeAliasDecl>(Decl))
					{
						RecordTypeSyntax(Alias->GetTypeSyntax(), Scope, false);
					}
					else if (const auto* EnumConst = dyn_cast<asCEnumConstantDecl>(Decl))
					{
						if (EnumConst->HasDeferredInitializer())
						{
							RecordInitializerConstTokens(EnumConst->GetDeferredInitializerRange());
						}
					}
				}
			};
			CollectDeclEdges(*TU, FString(), false);
		}

		// Validate strict layout/inheritance acyclicity (true cyclic inheritance or value-member cycles).
		{
			TSet<int32> LayoutDone;
			while (LayoutDone.Num() < Pending.Num())
			{
				bool bProgress = false;
				for (int32 Index = 0; Index < Pending.Num(); ++Index)
				{
					if (LayoutDone.Contains(Index)) continue;
					bool bReady = true;
					for (int32 Dep : StrictLayoutDeps[Index])
					{
						if (!LayoutDone.Contains(Dep)) { bReady = false; break; }
					}
					if (bReady)
					{
						LayoutDone.Add(Index);
						bProgress = true;
					}
				}
				if (!bProgress)
				{
					OutError = TEXT("Cyclic script inheritance or by-value struct layout dependency.");
					for (int32 Index = 0; Index < Pending.Num(); ++Index)
					{
						if (!LayoutDone.Contains(Index))
						{
							OutError += TEXT(" ") + Pending[Index]->ModuleName;
							if (OutFailureFilename && OutFailureFilename->IsEmpty() && !Pending[Index]->Code.IsEmpty())
							{
								*OutFailureFilename = Pending[Index]->Code[0].AbsoluteFilename;
							}
						}
					}
					return false;
				}
			}
		}

		// Partition Phase 1B into minimal AST declaration-type waves.
		TArray<TArray<int32>> DeclWaves;
		{
			TSet<int32> Placed;
			while (Placed.Num() < Pending.Num())
			{
				TArray<int32> Wave;
				for (int32 Index = 0; Index < Pending.Num(); ++Index)
				{
					if (Placed.Contains(Index)) continue;
					bool bReady = true;
					for (int32 Dep : DeclTypeDeps[Index])
					{
						if (!Placed.Contains(Dep)) { bReady = false; break; }
					}
					if (bReady) Wave.Add(Index);
				}
				if (Wave.IsEmpty())
				{
					// Non-strict declaration-signature cycle (e.g. mutual handle fields):
					// break deterministically by picking remaining modules whose strict layout deps are satisfied.
					for (int32 Index = 0; Index < Pending.Num(); ++Index)
					{
						if (Placed.Contains(Index)) continue;
						bool bStrictReady = true;
						for (int32 Dep : StrictLayoutDeps[Index])
						{
							if (!Placed.Contains(Dep)) { bStrictReady = false; break; }
						}
						if (bStrictReady) Wave.Add(Index);
					}
					if (Wave.IsEmpty())
					{
						for (int32 Index = 0; Index < Pending.Num(); ++Index)
						{
							if (!Placed.Contains(Index)) Wave.Add(Index);
						}
					}
				}
				for (int32 Index : Wave) Placed.Add(Index);
				DeclWaves.Add(MoveTemp(Wave));
			}
		}

		// Barrier 2: Phase 1B — DeclarationsResolved -> DefinitionsBuilt -> LayoutsFinalized -> UE Rebase -> DefinitionsFrozen.
		if (bSharedIndexReady)
		{
			for (const TArray<int32>& DeclWave : DeclWaves)
			{
				const TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe> DeclSnapshot(
					SharedSymbolIndex->FreezeSnapshot());
				auto RunPhase1BOne = [&](int32 Slot)
				{
					const int32 ModIdx = DeclWave[Slot];
					FBuiltModuleCandidate& Candidate = Candidates[ModIdx];
					asCBuilder& Builder = *Candidate.Builder;
					if (!Builder.RefreshSharedSymbolIndex(DeclSnapshot))
					{
						Candidate.Error = TEXT("Phase 1B RefreshSharedSymbolIndex failed.");
						return;
					}
					if (!RunObservedStage(Candidate, asEBuilderStage::DefinitionsBuilt)) return;
					if (!RunObservedStage(Candidate, asEBuilderStage::LayoutsFinalized)) return;
					RebaseDefinitionsForUnreal(Builder.GetDefinitions(), *Pending[ModIdx]);
					if (!Builder.RunStage(asEBuilderStage::DefinitionsFrozen))
					{
						Candidate.Error = BuilderFailure(Builder);
						return;
					}
				};
				if (TotalWorkers > 1 && DeclWave.Num() > 1)
				{
					ParallelFor(DeclWave.Num(), RunPhase1BOne, EParallelForFlags::Unbalanced);
				}
				else
				{
					for (int32 Slot = 0; Slot < DeclWave.Num(); ++Slot)
					{
						RunPhase1BOne(Slot);
					}
				}

				TArray<asCDefinitions*> WaveFrozenDefs;
				WaveFrozenDefs.Reserve(DeclWave.Num());
				for (int32 Slot = 0; Slot < DeclWave.Num(); ++Slot)
				{
					const int32 ModIdx = DeclWave[Slot];
					FBuiltModuleCandidate& Candidate = Candidates[ModIdx];
					if (!Candidate.Error.IsEmpty() || Candidate.Builder->GetStage() != asEBuilderStage::DefinitionsFrozen)
					{
						ForwardBuilderDiagnostics(*Candidate.Builder, *Pending[ModIdx], ScriptEngine);
						if (ObserveStage)
						{
							for (const TPair<asEBuilderStage, bool>& Observed : Candidate.ObservedStages)
							{
								ObserveStage(Pending[ModIdx], Observed.Key, Observed.Value);
							}
						}
						OutError = Candidate.Error.IsEmpty() ? TEXT("Phase 1B declaration freeze failed.") : Candidate.Error;
						if (OutFailureFilename && !Pending[ModIdx]->Code.IsEmpty())
						{
							*OutFailureFilename = Pending[ModIdx]->Code[0].AbsoluteFilename;
						}
						return false;
					}
					if (asCDefinitions* Defs = Candidate.Builder->GetDefinitions())
					{
						WaveFrozenDefs.Add(Defs);
					}
				}
				if (!WaveFrozenDefs.IsEmpty() && !SharedSymbolIndex->AppendDefinitionsBatch(WaveFrozenDefs))
				{
					OutError = TEXT("Failed to append Phase 1B frozen definitions to SharedSymbolIndex.");
					return false;
				}
			}

			// Barrier 3: Phase 2 — 100% parallel BodiesAnalyzed -> ASTVerified -> ByteCodeEmitted across ALL modules!
			const TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe> FullSnapshot(
				SharedSymbolIndex->FreezeSnapshot());
			auto RunPhase2One = [&](int32 Index)
			{
				FBuiltModuleCandidate& Candidate = Candidates[Index];
				asCBuilder& Builder = *Candidate.Builder;
				if (!Builder.RefreshSharedSymbolIndex(FullSnapshot))
				{
					Candidate.Error = TEXT("Phase 2 RefreshSharedSymbolIndex failed.");
					return;
				}
				if (!RunObservedStage(Candidate, asEBuilderStage::ByteCodeEmitted))
				{
					return;
				}
				FinalizeCandidateAfterEmit(*Pending[Index], Graph, Candidate);
			};
			if (TotalWorkers > 1 && Pending.Num() > 1)
			{
				ParallelFor(Pending.Num(), RunPhase2One, EParallelForFlags::Unbalanced);
			}
			else
			{
				for (int32 Index = 0; Index < Pending.Num(); ++Index)
				{
					RunPhase2One(Index);
				}
			}

			// Commit ALL modules in deterministic Phase 1B topological wave order on the
			// calling thread: Pass 1 registers all definitions (guaranteeing every Set's
			// declaration dependencies are registered before it), then Pass 2 links all
			// bytecode images (supporting reverse-alphabetical and mutual A <-> B calls).
			TArray<asSDeferredByteCodeLink> DeferredByteCodes;
			TArray<int32> DeferredByteCodeModuleIndices;
			DeferredByteCodes.Reserve(Pending.Num());
			DeferredByteCodeModuleIndices.Reserve(Pending.Num());
			for (const TArray<int32>& DeclWave : DeclWaves)
			{
				for (int32 Index : DeclWave)
				{
					const TSharedRef<FAngelscriptModuleDesc>& Module = Pending[Index];
					asCDefinitions* CompiledDefinitions = nullptr;
					if (!CommitBuiltModuleCandidate(
						ScriptEngine,
						*Module,
						Candidates[Index],
						bReplaceExisting,
						TempNameIndex,
						OutError,
						CompiledDefinitions,
						[&](asEBuilderStage Stage, bool bSucceeded)
						{
							if (ObserveStage)
							{
								ObserveStage(Module, Stage, bSucceeded);
							}
						},
						OnModuleCommitted,
						bRetainBuildersForStaticJIT,
						bEncodeByteCodeForCache,
						&DeferredByteCodes))
					{
						if (OutFailureFilename && !Module->Code.IsEmpty())
						{
							*OutFailureFilename = Module->Code[0].AbsoluteFilename;
						}
						return false;
					}
					while (DeferredByteCodeModuleIndices.Num() < DeferredByteCodes.Num())
					{
						DeferredByteCodeModuleIndices.Add(Index);
					}
					AttachedScriptSets.AddUnique(CompiledDefinitions);
					RecordPublishedScriptSet(&ScriptEngine, Module->ModuleName, CompiledDefinitions);
				}
			}
			for (int32 LinkIdx = 0; LinkIdx < DeferredByteCodes.Num(); ++LinkIdx)
			{
				const int32 ModIdx = DeferredByteCodeModuleIndices.IsValidIndex(LinkIdx) ? DeferredByteCodeModuleIndices[LinkIdx] : 0;
				const asERegistrationResult LinkResult = asCEngineCompileRegistration::LinkDeferredByteCode(
					ScriptEngine, MoveTemp(DeferredByteCodes[LinkIdx]));
				if (LinkResult != asERegistrationResult::Succeeded)
				{
					OutError = FString::Printf(TEXT("Deferred bytecode link failed for %s: %d"),
						*Pending[ModIdx]->ModuleName, int32(LinkResult));
					if (OutFailureFilename && !Pending[ModIdx]->Code.IsEmpty())
					{
						*OutFailureFilename = Pending[ModIdx]->Code[0].AbsoluteFilename;
					}
					return false;
				}
				PatchVirtualPathScriptSectionIndices(ScriptEngine, *Pending[ModIdx], ScriptSetFromHost(*Pending[ModIdx]));
			}
		}
		else
		{
			// Fallback when SharedSymbolIndex is unavailable: sequential waves through single-phase builder.
			for (const TArray<int32>& Wave : DeclWaves)
			{
				for (int32 ModIdx : Wave)
				{
					const TSharedRef<FAngelscriptModuleDesc>& Module = Pending[ModIdx];
					BuildModuleCandidateThroughBuilder(
						*Module, Graph, TypeContext, AttachedScriptSets, TotalWorkers, bIncludeJITInstructions, Candidates[ModIdx]);
					asCDefinitions* CompiledDefinitions = nullptr;
					if (!CommitBuiltModuleCandidate(
						ScriptEngine, *Module, Candidates[ModIdx], bReplaceExisting, TempNameIndex, OutError, CompiledDefinitions,
						[&](asEBuilderStage Stage, bool bSucceeded) { if (ObserveStage) ObserveStage(Module, Stage, bSucceeded); },
						OnModuleCommitted, bRetainBuildersForStaticJIT, bEncodeByteCodeForCache))
					{
						if (OutFailureFilename && !Module->Code.IsEmpty()) *OutFailureFilename = Module->Code[0].AbsoluteFilename;
						return false;
					}
					AttachedScriptSets.AddUnique(CompiledDefinitions);
					RecordPublishedScriptSet(&ScriptEngine, Module->ModuleName, CompiledDefinitions);
				}
			}
		}
		if (OutAttachedScriptSets)
		{
			*OutAttachedScriptSets = MoveTemp(AttachedScriptSets);
		}
		return true;
	}
}


namespace AngelscriptEngineCompilationEvents_Private
{
	void AddModuleSummary(FAngelscriptCompilationEvent& Event, const TSharedRef<FAngelscriptModuleDesc>& Module)
	{
		Event.ModuleNames.AddUnique(Module->ModuleName);
		for (const FAngelscriptModuleDesc::FCodeSection& Section : Module->Code)
		{
			Event.FileNames.AddUnique(Section.RelativeFilename);
		}

		for (const FString& ImportedModuleName : Module->ImportedModules)
		{
			Event.ImportedModuleNames.AddUnique(ImportedModuleName);
		}

		Event.ImportCount += Module->ImportedModules.Num();
		Event.ClassCount += Module->Classes.Num();
		for (const TSharedRef<FAngelscriptClassDesc>& ClassDesc : Module->Classes)
		{
			Event.FunctionCount += ClassDesc->Methods.Num();
		}

		Event.bLoadedPrecompiledCode |= Module->bLoadedPrecompiledCode;
		Event.bLoadedIncrementalCache |= Module->bLoadedIncrementalCache;
	}

	void FinalizeModuleCounts(FAngelscriptCompilationEvent& Event)
	{
		Event.ModuleCount = Event.ModuleNames.Num();
		Event.FileCount = Event.FileNames.Num();
	}

	void AddModulesSummary(FAngelscriptCompilationEvent& Event, const TArray<TSharedRef<FAngelscriptModuleDesc>>& Modules)
	{
		for (const TSharedRef<FAngelscriptModuleDesc>& Module : Modules)
		{
			AddModuleSummary(Event, Module);
		}
		FinalizeModuleCounts(Event);
	}

	void AddDiagnosticSummary(FAngelscriptCompilationEvent& Event, const TMap<FString, FAngelscriptEngine::FDiagnostics>& Diagnostics)
	{
		for (const TPair<FString, FAngelscriptEngine::FDiagnostics>& DiagnosticSet : Diagnostics)
		{
			for (const FAngelscriptEngine::FDiagnostic& Diagnostic : DiagnosticSet.Value.Diagnostics)
			{
				++Event.DiagnosticCount;
				Event.Messages.Add(Diagnostic.Message);
			}
		}
	}

	void BroadcastCompileEvent(
		EAngelscriptCompilationEventType EventType,
		FName Phase,
		uint64 CompilationRunId,
		ECompileType CompileType,
		EAngelscriptCompileCachePolicy CachePolicy,
		const TArray<TSharedRef<FAngelscriptModuleDesc>>& Modules)
	{
		if (!FAngelscriptCompilationEvents::HasListeners())
		{
			return;
		}

		FAngelscriptCompilationEvent Event;
		Event.Type = EventType;
		Event.Phase = Phase;
		Event.CompilationRunId = CompilationRunId;
		Event.CompileType = CompileType;
		Event.CachePolicy = CachePolicy;
		AddModulesSummary(Event, Modules);
		FAngelscriptCompilationEvents::Broadcast(Event);
	}

	void BroadcastModuleEvent(
		EAngelscriptCompilationEventType EventType,
		FName Phase,
		uint64 CompilationRunId,
		ECompileType CompileType,
		EAngelscriptCompileCachePolicy CachePolicy,
		const TSharedRef<FAngelscriptModuleDesc>& Module,
		bool bSucceeded,
		bool bJitAvailable = false,
		bool bJitHandoff = false)
	{
		if (!FAngelscriptCompilationEvents::HasListeners())
		{
			return;
		}

		FAngelscriptCompilationEvent Event;
		Event.Type = EventType;
		Event.Phase = Phase;
		Event.CompilationRunId = CompilationRunId;
		Event.CompileType = CompileType;
		Event.CachePolicy = CachePolicy;
		Event.bSucceeded = bSucceeded;
		Event.bFailed = !bSucceeded;
		Event.bJitAvailable = bJitAvailable;
		Event.bJitHandoff = bJitHandoff;
		AddModuleSummary(Event, Module);
		FinalizeModuleCounts(Event);
		FAngelscriptCompilationEvents::Broadcast(Event);
	}
}


EAngelscriptStartupCompileFailureResponse
ResolveAngelscriptStartupCompileFailureResponse(
	const FAngelscriptEngineConfig& Config,
	bool bInteractiveRetryAvailable)
{
	if (Config.bRunningCommandlet
		|| Config.bExitOnError
		|| Config.bIsUnattended
		|| !bInteractiveRetryAvailable)
	{
		return EAngelscriptStartupCompileFailureResponse::RequestExit;
	}

	return EAngelscriptStartupCompileFailureResponse::InteractiveRetry;
}

FAngelscriptStartupCompileFailureExitRequest
ResolveAngelscriptStartupCompileFailureExitRequest(
	const FAngelscriptEngineConfig& Config)
{
	(void)Config;
	FAngelscriptStartupCompileFailureExitRequest Request;
	Request.bForce = true;
	Request.Status = 3;
	return Request;
}


bool FAngelscriptEngine::CompileRuntimeModules(
	const TArray<TSharedRef<FAngelscriptModuleDesc>>& Modules,
	const FString& PackageName, TFunctionRef<void()> OnPublishing, FString& OutDiagnostic)
{
	check(bRuntimeContext && Engine);
	if (FindPackage(nullptr, *PackageName))
	{
		OutDiagnostic = TEXT("Runtime script package already exists: ") + PackageName;
		return false;
	}
	FAngelscriptEngineScope Scope(*this);
	FMemMark MemoryMark(FMemStack::Get());
	// Compile the complete SDK candidate before creating any reflected UObject.
	Engine->BeginTemplateInstanceBuildTracking();
	Engine->deferValidationOfTemplateTypes = true;
	Engine->deferCalculatingTemplateSize = true;
	Engine->RequestBuild();
	Engine->PrepareEngine();
	FString FailureFilename;
	const bool bRetainBuildersForStaticJIT =
		RuntimeConfig.Purpose == EAngelscriptEnginePurpose::StaticJITGeneration
		|| RuntimeConfig.bRequireCanonicalASTForStaticJITGeneration;
	const bool bBuilt = AngelscriptEngineBuilderJoin_Private::CompileInitialModulesThroughBuilder(
		*Engine, Modules, false, TempNameIndex, OutDiagnostic, &FailureFilename,
		{}, {},
		[this](const FAngelscriptModuleDesc& CommittedDesc,
			const asCDefinitions&,
			AngelscriptEngineBuilderJoin_Private::FBuiltByteCodeCapture&& ByteCodeCapture)
		{
			auto Entry = MakeShared<FPendingDependencyRequirements>();
			Entry->Requirements = MoveTemp(ByteCodeCapture.Requirements);
			PendingDependencyRequirements.Add(CommittedDesc.ModuleName, MoveTemp(Entry));
		},
		nullptr, nullptr, bRetainBuildersForStaticJIT, /*bEncodeByteCodeForCache=*/ false);
	Engine->deferValidationOfTemplateTypes = false;
	Engine->deferCalculatingTemplateSize = false;
	Engine->BuildCompleted();
	Engine->EndTemplateInstanceBuildTracking();
	if (!bBuilt)
	{
		const FString CompileDiagnostics = FormatDiagnostics();
		if (!CompileDiagnostics.IsEmpty()) OutDiagnostic += TEXT("\n") + CompileDiagnostics;
		if (!FailureFilename.IsEmpty()) OutDiagnostic = FailureFilename + TEXT(": ") + OutDiagnostic;
		return false;
	}

	OnPublishing();
	const FString CandidatePackageName = PackageName + TEXT("_Candidate_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	AngelscriptPackage = CreatePackage(*CandidatePackageName);
	if (!AngelscriptPackage)
	{
		OutDiagnostic = TEXT("Could not create the Runtime script package: ") + PackageName;
		return false;
	}
	bRuntimePackageRooted = !AngelscriptPackage->IsRooted();
	if (bRuntimePackageRooted) AngelscriptPackage->AddToRoot();
	AngelscriptPackage->SetFlags(RF_Transient);
	TArray<TSharedRef<FAngelscriptModuleDesc>> Published;
	// Reuse the existing ClassGen handoff on the already compiled module shells.
	// The Builder join skips these shells; no legacy Engine initialization runs.
	const auto BuilderDiagnostics = Diagnostics;
	const ECompileResult Result = CompileModules(
		ECompileType::Initial,
		Modules,
		Published,
		{});
	// ClassGen's compile entry resets diagnostics; retain successful Builder warnings.
	for (const auto& File : BuilderDiagnostics)
	{
		for (const FDiagnostic& Captured : File.Value.Diagnostics)
		{
			const FDiagnostics* Existing = Diagnostics.Find(File.Key);
			const bool bAlreadyPresent = Existing && Existing->Diagnostics.ContainsByPredicate([&Captured](const FDiagnostic& Current)
			{ return Current.Row == Captured.Row && Current.Column == Captured.Column && Current.Message == Captured.Message
				&& Current.bIsError == Captured.bIsError && Current.bIsInfo == Captured.bIsInfo; });
			if (!bAlreadyPresent) ScriptCompileError(File.Key, Captured);
		}
	}
	if (Result != ECompileResult::FullyHandled || Published.Num() != Modules.Num())
	{
		OutDiagnostic = TEXT("Runtime type publication failed: ") + FormatDiagnostics();
		return false;
	}
	for (const TSharedRef<FAngelscriptModuleDesc>& Module : Published)
	{
		if (Module->bCompileError || Module->bModuleSwapInError || !Module->ScriptModule)
		{
			OutDiagnostic = TEXT("Runtime module was not usable after type publication: ") + Module->ModuleName;
			const FString PublicationDiagnostics = FormatDiagnostics();
			if (!PublicationDiagnostics.IsEmpty()) OutDiagnostic += TEXT("\n") + PublicationDiagnostics;
			return false;
		}
		for (const auto& ClassDesc : Module->Classes)
			if (const auto* Class = Cast<UASClass>(ClassDesc->Class); Class && !Class->DefaultObjectInitializationError.IsEmpty())
			{
				OutDiagnostic = Class->DefaultObjectInitializationError;
				return false;
			}
	}
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	if (!RuntimePublicationFailureForTesting.IsEmpty())
	{
		OutDiagnostic = RuntimePublicationFailureForTesting;
		return false;
	}
#endif
	if (!AngelscriptPackage->Rename(*PackageName, nullptr, REN_DontCreateRedirectors | REN_NonTransactional))
	{
		OutDiagnostic = TEXT("Could not publish the Runtime package: ") + PackageName;
		return false;
	}
#if WITH_METADATA
	AngelscriptEngineRuntimeHelpers_Private::RehashRuntimePackageMetadata(*AngelscriptPackage);
#endif
	AngelscriptPackage->ClearFlags(RF_Transient);
	AngelscriptPackage->SetPackageFlags(PKG_CompiledIn);
	bRuntimePackagePublished = true;
	bIsInitialCompileFinished = true;
	bReadyForPublication = true;
#if WITH_AS_DEBUGSERVER
	// Isolated StartupRequest engines only start a DebugServer when DebugServerPort is explicitly requested,
	// preserving isolation (e.g. DiskStartup tests) and avoiding port 27099 contention with the host Editor engine.
	if (DebugServer == nullptr
		&& RuntimeConfig.Purpose != EAngelscriptEnginePurpose::StaticJITGeneration
		&& StartupRequest.DebugServerPort.IsSet()
		&& StartupRequest.DebugServerPort.GetValue() > 0)
	{
		DebugServer = new FAngelscriptDebugServer(this, StartupRequest.DebugServerPort.GetValue());
	}
#endif
	return true;
}


void FAngelscriptEngine::InitialCompile()
{
	AS_PERF_SCOPE_COMPILE_INITIAL();
	const bool bStaticJITGeneration = RuntimeConfig.Purpose
		== EAngelscriptEnginePurpose::StaticJITGeneration;
	FAngelscriptCompilationEventSuppressionScope SuppressCompilationEvents(
		bStaticJITGeneration);
#if AS_CAN_GENERATE_JIT
	// An external owner may retain the previous immutable result. Its
	// Engine-local AST generation must still be released before this Engine
	// replaces the result; pointer-free audit rows remain owned by that result.
	if (StaticJITGenerationSnapshot.IsValid())
	{
		StaticJITGenerationSnapshot->ReleaseEngineLocalASTLeases();
	}
	StaticJITGenerationSnapshot.Reset();
	StaticJITGenerationCompilePassCount = 0;
#endif

	bool bSuccess = true;
	TArray<TSharedRef<FAngelscriptModuleDesc>> ModulesToCompile;
	TArray<FFilenamePair> Filenames;
	TArray<FAngelscriptSource> Sources;

	ResetDiagnostics();

	// Make sure we scan all plugins for script roots as well.
	AllScriptRoots = DiscoverScriptRootDescriptors();
	AllRootPaths.Reset(AllScriptRoots.Num());
	for (const FAngelscriptSourceRoot& ScriptRoot : AllScriptRoots)
	{
		AllRootPaths.Add(ScriptRoot.AbsolutePath);
	}
	for (const FString& Path : AllRootPaths)
	{
		UE_LOG(Angelscript, Display, TEXT("Angelscript root path: %s"), *Path);
	}
	const FAngelscriptPreprocessorContext PreprocessorContext =
		FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext();

	{
		FAngelscriptScopeTimer Timer(TEXT("load script files from disk"));

		/* Add all files from the script root recursively.*/
		FindAllScriptSources(Sources);

		TArray<FAngelscriptRawModuleBuildInput> RawInputs;
		RawInputs.Reserve(Sources.Num());
		for (const FAngelscriptSource& Source : Sources)
		{
			Filenames.Add(FFilenamePair{
				Source.AbsoluteFilename,
				Source.RelativeFilename,
				Source.VirtualPath.ToString()
			});
			RawInputs.Add(FAngelscriptRawModuleBuildInput{ &Source, false });
		}

		FString ShellError;
		bSuccess = FAngelscriptSinglePassASTLowering::BuildRawModuleShells(
			RawInputs,
			Dependencies.SourceProvider.Get(),
			ModulesToCompile,
			ShellError,
			&PreprocessorContext);
		if (!bSuccess)
		{
			UE_LOG(Angelscript, Error, TEXT("Failed to load script sources: %s"), *ShellError);
		}
	}

	if (bSuccess)
	{
		TArray<TSharedRef<FAngelscriptModuleDesc>> CompiledModules;
		ECompileResult Result = CompileModules(
			ECompileType::Initial,
			ModulesToCompile,
			CompiledModules,
			{});
		if (Result == ECompileResult::Error)
		{
			bSuccess = false;
		}
	}
	else if (!bSuccess)
	{
		UE_LOG(Angelscript, Error, TEXT("Angelscript preprocessing failed!"));
	}

	if (bSuccess && !bStaticJITGeneration)
	{
		const FAngelscriptJITLibraryRouteRefreshResult StaticJITRouting =
			FAngelscriptJITLibraryRouter::Refresh(*this);
		if (!StaticJITRouting.IsApplied())
		{
			UE_LOG(Angelscript, Warning, TEXT("%s"),
				*StaticJITRouting.Detail);
		}
		else if (StaticJITRouting.PublishedNativeCount > 0)
		{
			UE_LOG(Angelscript, Display, TEXT("%s"),
				*StaticJITRouting.Detail);
		}
		else
		{
			UE_LOG(Angelscript, Verbose, TEXT("%s"),
				*StaticJITRouting.Detail);
		}
	}

	bool bInteractiveStartupRetryAvailable = false;
#if PLATFORM_DESKTOP
	bInteractiveStartupRetryAvailable = FSlateApplication::IsInitialized();
#endif

	const EAngelscriptStartupCompileFailureResponse StartupFailureResponse =
		ResolveAngelscriptStartupCompileFailureResponse(
			RuntimeConfig,
			bInteractiveStartupRetryAvailable);

	// Noninteractive hosts must never wait on a Slate modal. UE's Windows launch
	// loop does not propagate a graceful RequestExitWithStatus code through
	// GuardedMain, so close the Cache service lifecycle and emit the explicitly
	// requested report synchronously before a deterministic forced failure exit.
	// BeginEngineShutdown only changes the mutation phase; it does not flush or
	// publish. The previously persisted Store remains authoritative because a
	// failed startup never publishes a replacement Generation.
	if (!bSuccess
		&& StartupFailureResponse
			== EAngelscriptStartupCompileFailureResponse::RequestExit)
	{
		const FAngelscriptStartupCompileFailureExitRequest ExitRequest =
			ResolveAngelscriptStartupCompileFailureExitRequest(RuntimeConfig);
		UE_LOG(Angelscript, Error,
			TEXT("[StartupCompileFailure] Cannot run after startup compile failure. Requesting %s exit with status %u (commandlet=%s exitOnError=%s unattended=%s interactiveRetryAvailable=%s)."),
			ExitRequest.bForce ? TEXT("immediate") : TEXT("graceful"),
			static_cast<uint32>(ExitRequest.Status),
			RuntimeConfig.bRunningCommandlet ? TEXT("true") : TEXT("false"),
			RuntimeConfig.bExitOnError ? TEXT("true") : TEXT("false"),
			RuntimeConfig.bIsUnattended ? TEXT("true") : TEXT("false"),
			bInteractiveStartupRetryAvailable ? TEXT("true") : TEXT("false"));

		Dependencies.HandleStartupCompileFailureExit(ExitRequest);
	}
	else if (!bSuccess)
	{
		bool bPreviousUseHotReloadCheckerThread = bUseHotReloadCheckerThread;

		// Next hot-reload compiles everything, since it's hard to tell what needs reloading.
		for (const FFilenamePair& Filename : Filenames)
			PreviouslyFailedReloadFiles.Add(Filename);

		FThreadSafeBool bErrorResponseDone(false);
		auto ShowErrorDialog = [&]()
		{
			ON_SCOPE_EXIT
			{
				bErrorResponseDone = true;
			};

#if !PLATFORM_DESKTOP
			const FString CompileDiagnostics = FormatDiagnostics();
			const FString Message = FString::Printf(
				TEXT("Angelscript code failed to compile at engine startup:")
				TEXT("\n\n%s"),
				*CompileDiagnostics);

			UE_LOG(Angelscript, Error, TEXT("[StartupCompileFailure] Cannot display reload dialog on non-desktop platform. Requesting exit.\n%s"), *CompileDiagnostics);
			FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Message));
			GIsCriticalError = true;
			FPlatformMisc::RequestExit(true);
			return;
#else
			if (!FSlateApplication::IsInitialized())
			{
				const FString CompileDiagnostics = FormatDiagnostics();
				const FString Message = FString::Printf(
					TEXT("Angelscript code failed to compile at engine startup, but Slate is not initialized so the retry window cannot be shown.")
					TEXT("\n\n%s"),
					*CompileDiagnostics);

				UE_LOG(Angelscript, Error, TEXT("[StartupCompileFailure] Slate is not initialized; cannot display compile-error retry dialog. Requesting exit.\n%s"), *CompileDiagnostics);
				FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Message));
				GIsCriticalError = true;
				FPlatformMisc::RequestExit(true);
				return;
			}

			// Prematurely start the hot reload thread since we will be using it in our modal window
			bUseHotReloadCheckerThread = true;
			StartHotReloadThread();
			UE_LOG(Angelscript, Warning, TEXT("[StartupCompileFailure] Initial compile failed. Opening modal retry dialog for %d failed file(s)."), PreviouslyFailedReloadFiles.Num());

			auto OpenScriptButton = SNew(SButton)
				.Text(FText::FromString("Open Angelscript workspace (VS Code)"))
				.OnClicked_Lambda([this]() -> FReply
				{
					const UAngelscriptSettings* Settings = ConfigSettings != nullptr ? ConfigSettings : GetDefault<UAngelscriptSettings>();
					FString WorkspacePath;
					if (Settings != nullptr && !Settings->VSCodeWorkspacePath.IsEmpty())
					{
						WorkspacePath = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), Settings->VSCodeWorkspacePath);
					}
					else
					{
						WorkspacePath = AllRootPaths.IsEmpty() ? FPaths::ProjectDir() / TEXT("Script") : AllRootPaths[0];
					}

					UE_LOG(Angelscript, Display, TEXT("[StartupCompileFailure] Opening Angelscript workspace in VS Code: %s"), *WorkspacePath);
					FPlatformMisc::OsExecute(nullptr, TEXT("code"), *FString::Printf(TEXT("\"%s\""), *WorkspacePath));
					return FReply::Handled();
				});

			auto PromptWindow = SNew(SWindow)
				.Title(FText::FromString("Angelscript Compile Errors"))
				.ClientSize(FVector2D(800, 600))
				.SizingRule(ESizingRule::UserSized);

			TSharedPtr<SMultiLineEditableTextBox> PromptText;
			PromptWindow->SetContent(
				SNew(SBorder)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.FillHeight(1.f)
					.Padding(10.f)
					[
						SAssignNew(PromptText, SMultiLineEditableTextBox)
						.IsReadOnly(true)
						.AutoWrapText(true)
					]

					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(10.f, 5.f, 10.f, 10.f)
					.HAlign(HAlign_Right)
					[
						OpenScriptButton
					]
				]);

			auto TickHandle = FSlateApplication::Get().GetOnModalLoopTickEvent().AddLambda([&](float DeltaTime)
			{
				if (PreviouslyFailedReloadFiles.Num() == 0)
				{
					// We succesfully compiled! Close the prompt.
					UE_LOG(Angelscript, Display, TEXT("[StartupCompileFailure] Startup compile errors resolved by hot reload. Closing retry dialog."));
					FSlateApplication::Get().RequestDestroyWindow(PromptWindow);
					bSuccess = true;
				}

				// Show an error and prompt for retry
				const FString CompileDiagnostics = FormatDiagnostics();
				const FText Message = FText::FromString(FString::Printf(
					TEXT("Angelscript code failed to compile at engine startup.\n")
					TEXT("Various assets will not load correctly without working angelscript code.\n")
					TEXT("\n\nPlease fix the errors and save the script files to proceed to open the editor.")
					TEXT("\n\n%s"),
					*CompileDiagnostics));
				if (!PromptText->GetText().EqualTo(Message))
				{
					PromptText->SetText(Message);
				}

				// Make sure we detect hot reloads when we need them
				CheckForHotReload(ECompileType::FullReload);

				// Run the debug server if we have one to send diagnostics through
	#if WITH_AS_DEBUGSERVER
				if (DebugServer != nullptr)
					DebugServer->ProcessMessages();
#endif
			});

			UE_LOG(Angelscript, Display, TEXT("[StartupCompileFailure] Showing startup compile-error modal dialog."));
			FSlateApplication::Get().AddModalWindow(PromptWindow, nullptr);
			FSlateApplication::Get().GetOnModalLoopTickEvent().Remove(TickHandle);
			UE_LOG(Angelscript, Display, TEXT("[StartupCompileFailure] Startup compile-error modal dialog closed. success=%s"), bSuccess ? TEXT("true") : TEXT("false"));

			if (!bSuccess)
			{
				UE_LOG(Angelscript, Error, TEXT("[StartupCompileFailure] Startup compile errors were not resolved before dialog close. Requesting exit."));
				GIsCriticalError = true;
				FPlatformMisc::RequestExit(true);
				return;
			}
#endif
		};

		if (IsInGameThread())
		{
			ShowErrorDialog();
		}
		else
		{
			AsyncTask(ENamedThreads::GameThread, [&]() { ShowErrorDialog(); });

			while (!bErrorResponseDone)
				FPlatformProcess::Sleep(0.01f);
		}

		// Reset the hot reload detection mmethod we were using
		bUseHotReloadCheckerThread = bPreviousUseHotReloadCheckerThread;
	}

	// In order to provide proper support for tests that need the AssetManager
	// and UPrimaryDataAsset already created, we need to delay the test discovery
	// until the initial scan is finished.
	if (!bStaticJITGeneration)
	{
		FCoreDelegates::GetOnPostEngineInit().AddLambda([&]()
		{
			UAssetManager* AssetManager = UAssetManager::GetIfInitialized();
			if (AssetManager != nullptr)
			{
				AssetManager->CallOrRegister_OnCompletedInitialScan(
					FSimpleMulticastDelegate::FDelegate::CreateLambda([&]() {
						DiscoverTests();
						bCompletedAssetScan = true;
					})
				);
			}
			else
			{
				UE_LOG(Angelscript, Warning, TEXT("Asset Manager was not ready in PostEngineInit. Tests are discovered without completing an initial asset scan."));
				DiscoverTests();
			}
		});
	}

	bDidInitialCompileSucceed = bSuccess;
	bIsInitialCompileFinished = true;

#if WITH_EDITOR
	if (RuntimeConfig.bDumpDocumentation)
	{
		FAngelscriptDocs::DumpDocumentation(Engine);
		FPlatformMisc::RequestExit(false);
	}
#endif
}


bool FAngelscriptEngine::VerifyPropertySpecifiers(const TArray<TSharedRef<FAngelscriptModuleDesc>>& Modules)
{
	bool bPassedVerification = true;
	for (const TSharedRef<FAngelscriptModuleDesc>& Module : Modules)
	{
		for (const TSharedRef<FAngelscriptClassDesc>& Class : Module->Classes)
		{
			for (const TSharedRef<FAngelscriptPropertyDesc>& Property : Class->Properties)
			{
				FString* RepNotifyFunc = Property->Meta.Find(NAME_ReplicatedUsing);
				bPassedVerification &= VerifyRepFunc(RepNotifyFunc, Property, Class, Module);


			}
		}
	}

	return bPassedVerification;
}

bool FAngelscriptEngine::VerifyRepFunc(FString* FuncName, const TSharedRef<FAngelscriptPropertyDesc>& Property,
	const TSharedRef<FAngelscriptClassDesc>& Class, const TSharedRef<FAngelscriptModuleDesc>& Module)
{
	if (FuncName != nullptr)
	{
		auto FuncDesc = Class->GetMethod(*FuncName);
		// First make sure we can find the method
		if (!FuncDesc.IsValid())
		{
			ScriptCompileError(Module, Property->LineNumber,
				FString::Printf(TEXT("The function '%s' which is specified for %s on property %s::%s "
									 "could not be found within the script class. (It also has to be UFUNCTION())"),
					**FuncName,
					*Property->PropertyName,
					*Class->ClassName,
					*Property->PropertyName
				)
			);
			return false;
		}

		// Having an ReplicatedUsing callback with 0 arguments is OK, we only need to verify the argument if we actually
		// have one!
		if (FuncDesc->Arguments.Num() > 0)
		{
			if (FuncDesc->Arguments.Num() > 1)
			{
				ScriptCompileError(Module, FuncDesc->LineNumber,
					FString::Printf(TEXT("The function '%s' which is specified for ReplicatedUsing on property %s::%s "
										 "can not have more than 1 argument."),
						**FuncName,
						*Class->ClassName,
						*Property->PropertyName
					)
				);
				return false;
			}

			const FAngelscriptTypeUsage& FuncArgType = FuncDesc->Arguments[0].Type;
			const FAngelscriptTypeUsage& PropType = Property->PropertyType;

			// The type of the argument in the function has to be the same as the type of the variable we're
			// replicating!
			if (!FuncArgType.EqualsUnqualified(PropType))
			{
				ScriptCompileError(Module, FuncDesc->LineNumber,
					FString::Printf(TEXT("The function '%s' which is specified for ReplicatedUsing on property %s::%s "
										 "takes an argument of type '%s', but the value replicated is of type '%s'."),
						**FuncName,
						*Class->ClassName,
						*Property->PropertyName,
						*FuncArgType.GetFriendlyTypeName(),
						*PropType.GetFriendlyTypeName()
					)
				);
				return false;
			}
		}
	}
	return true;
}


void FAngelscriptEngine::SwapInModules(const TArray<TSharedRef<struct FAngelscriptModuleDesc>>& Modules, TArray<TSharedRef<FAngelscriptModuleDesc>>& DiscardedModules)
{
	FAngelscriptScopeTimer PostTimer(TEXT("new module swap-in"));

	for (auto Module : Modules)
	{
		// Mark old modules as outdated
		const FString InternalModuleName = MakeModuleName(Module->ModuleName);
		auto* OldModule = ActiveModules.Find(InternalModuleName);
		if (OldModule != nullptr)
		{
			DiscardedModules.Add(*OldModule);

			// Need to rename the angelscript module to something so
			// we don't look it up later.
			FString TrashName = FString::Printf(TEXT("%s_OLD_%d"), *InternalModuleName, TempNameIndex);
			TempNameIndex += 1;

			if ((*OldModule)->ScriptModule)
			{
				SetOutdated((*OldModule)->ScriptModule);
				(*OldModule)->ScriptModule->SetName(TCHAR_TO_ANSI(*TrashName));
			}
		}

		if (Module->ScriptModule != nullptr)
		{
			// Rename the new module to the right name
			Module->ScriptModule->SetName(TCHAR_TO_ANSI(*InternalModuleName));
		}

		ActiveModules.Add(InternalModuleName, Module);
	}

	// Update dependencies for discarded modules
	for (auto OldModule : DiscardedModules)
	{
		if (OldModule->ScriptModule)
			ModulesByScriptModule.Remove(OldModule->ScriptModule);
	}

#if AS_CAN_HOTRELOAD
	// Rebuild the full list of all active types
	ActiveClassesByName.Reset();
	ActiveDelegatesByName.Reset();
	ActiveEnumsByName.Reset();

	for (auto ModuleElem : ActiveModules)
	{
		auto Module = ModuleElem.Value;
		for (auto Class : Module->Classes)
		{
			ActiveClassesByName.Add(Class->ClassName,
				TPair<TSharedPtr<FAngelscriptModuleDesc>,TSharedPtr<FAngelscriptClassDesc>>{
					Module, Class
			});
		}

		for (auto Delegate : Module->Delegates)
		{
			ActiveDelegatesByName.Add(Delegate->DelegateName,
				TPair<TSharedPtr<FAngelscriptModuleDesc>,TSharedPtr<FAngelscriptDelegateDesc>>{
					Module, Delegate
			});
		}

		for (auto Enum : Module->Enums)
		{
			ActiveEnumsByName.Add(Enum->EnumName,
				TPair<TSharedPtr<FAngelscriptModuleDesc>,TSharedPtr<FAngelscriptEnumDesc>>{
					Module, Enum
			});
		}
	}

#endif
}


bool FAngelscriptEngine::CompileTransientCodeModeModule(
	const TSharedRef<FAngelscriptModuleDesc>& Module,
	FString& OutError)
{
	OutError.Reset();
	LLM_SCOPE_BYTAG(Angelscript);

	if (Engine == nullptr)
	{
		OutError = TEXT("Angelscript engine is not initialized.");
		return false;
	}

	if (Module->ModuleName.IsEmpty())
	{
		OutError = TEXT("Transient snippet module requires a non-empty ModuleName.");
		return false;
	}

	if (!Module->Classes.IsEmpty() || !Module->Enums.IsEmpty() || !Module->Delegates.IsEmpty())
	{
		OutError = TEXT("Transient snippet fast path does not allow UE type declarations.");
		return false;
	}

	FMemMark MemoryMark(FMemStack::Get());

	for (const FAngelscriptModuleDesc::FCodeSection& Section : Module->Code)
	{
		const FString DiagKey = !Section.AbsoluteFilename.IsEmpty()
			? Section.AbsoluteFilename
			: Section.VirtualPath;
		FDiagnostics& Diag = Diagnostics.FindOrAdd(DiagKey);
		Diag.Diagnostics.Reset();
		Diag.Filename = DiagKey;
		Diag.bHasEmittedAny = false;
		Diag.bIsCompiling = true;
	}

	FString HostDiagnostic;
	if (!FAngelscriptBind::EnsureSharedDefinitionsCollection(HostDiagnostic))
	{
		OutError = HostDiagnostic.IsEmpty()
			? TEXT("Process host capture failed.")
			: HostDiagnostic;
		Module->bCompileError = true;
		ScriptCompileError(Module, 1, OutError);
		return false;
	}

	const UE::Angelscript::Private::FAngelscriptBindCollection* Host =
		FAngelscriptBind::GetSharedDefinitionsCollection();
	const asCDefinitions* Graph = Host != nullptr ? Host->GetSharedDefinitions() : nullptr;
	if (Graph == nullptr || Graph->GetState() != asEDefinitionState::Frozen)
	{
		OutError = TEXT("HostProcess graph is not frozen.");
		Module->bCompileError = true;
		ScriptCompileError(Module, 1, OutError);
		return false;
	}

	if (FAngelscriptTypeDatabase* TypeDb = GetTypeDatabase())
	{
		if (!TypeDb->TypesByAngelscriptName.Contains(TEXT("int")))
		{
			FAngelscriptType::Register(*TypeDb, MakeShared<FIntType>());
		}
	}

	asCScriptEngine* ScriptEngine = static_cast<asCScriptEngine*>(Engine);

	TSet<FString> ExcludeModuleNames;
	ExcludeModuleNames.Add(Module->ModuleName);
	TArray<asCDefinitions*> AttachedScriptSets;
	AngelscriptEngineBuilderJoin_Private::CollectPublishedScriptSets(
		ScriptEngine,
		ExcludeModuleNames,
		AttachedScriptSets);

	const TSharedPtr<asCTypeContext, ESPMode::ThreadSafe> TypeContext =
		AngelscriptEngineBuilderJoin_Private::GetOrCreateEngineTypeContext(Graph, *ScriptEngine);
	const bool bIncludeJITInstructions =
		ScriptEngine->GetEngineProperty(asEP_INCLUDE_JIT_INSTRUCTIONS) != 0;

	ScriptEngine->BeginTemplateInstanceBuildTracking();
	ScriptEngine->deferValidationOfTemplateTypes = true;
	ScriptEngine->deferCalculatingTemplateSize = true;
	ScriptEngine->RequestBuild();
	ScriptEngine->PrepareEngine();

	ON_SCOPE_EXIT
	{
		ScriptEngine->deferValidationOfTemplateTypes = false;
		ScriptEngine->deferCalculatingTemplateSize = false;
		ScriptEngine->BuildCompleted();
		ScriptEngine->EndTemplateInstanceBuildTracking();
		bIgnoreCompileErrorDiagnostics = false;
	};

	const FAngelscriptPreprocessorContext PreprocessorContext =
		FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext();
	AngelscriptEngineBuilderJoin_Private::FBuiltModuleCandidate Candidate;
	AngelscriptEngineBuilderJoin_Private::BuildModuleCandidateThroughBuilder(
		*Module,
		Graph,
		TypeContext,
		AttachedScriptSets,
		/*InnerWorkerCount=*/ 1,
		bIncludeJITInstructions,
		Candidate,
		/*SharedSymbolIndex=*/ nullptr,
		&PreprocessorContext,
		this,
		/*bRejectUETypeDeclarations=*/ true);

	asCDefinitions* CompiledDefinitions = nullptr;
	FString CommitError;
	const bool bCommitted = AngelscriptEngineBuilderJoin_Private::CommitBuiltModuleCandidate(
		*ScriptEngine,
		*Module,
		Candidate,
		/*bReplaceExisting=*/ false,
		TempNameIndex,
		CommitError,
		CompiledDefinitions,
		{});

	if (!bCommitted || Module->ScriptModule == nullptr)
	{
		OutError = CommitError.IsEmpty()
			? TEXT("Transient snippet compilation failed.")
			: CommitError;
		Module->bCompileError = true;
		Module->ScriptModule = nullptr;

		bool bHasLocatedError = false;
		for (const FAngelscriptModuleDesc::FCodeSection& Section : Module->Code)
		{
			const FString DiagKey = !Section.AbsoluteFilename.IsEmpty()
				? Section.AbsoluteFilename
				: Section.VirtualPath;
			if (const FDiagnostics* FoundDiag = Diagnostics.Find(DiagKey))
			{
				bHasLocatedError |= FoundDiag->Diagnostics.ContainsByPredicate([](const FDiagnostic& Diagnostic)
				{
					return Diagnostic.bIsError && Diagnostic.Row > 0;
				});
			}
		}

		if (!bHasLocatedError)
		{
			ScriptCompileError(Module, 1, OutError);
		}
		return false;
	}

	const FString InternalModuleName = MakeModuleName(Module->ModuleName);
	Module->ScriptModule->SetName(TCHAR_TO_ANSI(*InternalModuleName));
	ActiveModules.Add(InternalModuleName, Module);
	ModulesByScriptModule.Add(Module->ScriptModule, Module);
	TransientCodeModeModules.Add(InternalModuleName);

	return true;
}

struct FAngelscriptEngine::FCompileModulesSession
{
	ECompileType CompileType;
	const TArray<TSharedRef<struct FAngelscriptModuleDesc>>& InModules;
	FAngelscriptCompileOptions CompileOptions;
	FAngelscriptCompilationContext& CompilationContext;
	FScopedSlowTask& SlowTask;
	asCScriptEngine* ScriptEngine = nullptr;
	bool bStaticJITGeneration = false;
	bool bUseRecompileAvoidance = false;

	TUniquePtr<FAngelscriptReloadObjectState> ReloadObjectState;
	bool bObjectStateCanRestore = true;
	TMap<FString, asCDefinitions*> SavedPublishedScriptSets;
	bool bSdkReplacement = false;

	bool bWasFullyHandled = true;
	bool bHadCompileErrors = false;
	bool bCompiledThroughBuilder = false;
	bool bShouldSwapInModules = true;
	bool bFullReloadRequired = false;

	TMap<FString, TSharedRef<struct FAngelscriptModuleDesc>> CompilingModulesByName;
	TMap<FString, TSharedRef<struct FAngelscriptClassDesc>> CompilingClassesByName;
	TArray<TSharedRef<FAngelscriptModuleDesc>> CompiledModules;
	TSet<TSharedRef<FAngelscriptModuleDesc>> ModulesToUpdateReferences;
	asModuleReferenceUpdateMap ScriptUpdateMap;
	TSet<asCModule*> SuppressedActiveModules;
	TArray<TSharedRef<FAngelscriptModuleDesc>> DiscardedModules;
	TArray<FAngelscriptFunctionArtifactIdentity> ValidatedCompileFunctionIdentities;
	TArray<FAngelscriptFunctionArtifactReferenceSet> ValidatedCompileFunctionReferenceSets;

	TSet<asCModule*> CollectFailedScriptModules() const
	{
		TSet<asCModule*> FailedModules;
		for (const TSharedRef<FAngelscriptModuleDesc>& Module : CompiledModules)
		{
			if (Module->bCompileError && Module->ScriptModule != nullptr)
			{
				FailedModules.Add(static_cast<asCModule*>(Module->ScriptModule));
			}
		}
		return FailedModules;
	}
};

void FAngelscriptEngine::CompileModules_RunSinglePassBuilder(FCompileModulesSession& Session)
{
	const ECompileType CompileType = Session.CompileType;
	const auto& InModules = Session.InModules;
	const auto& CompileOptions = Session.CompileOptions;
	auto& CompilationContext = Session.CompilationContext;
	asCScriptEngine* ScriptEngine = Session.ScriptEngine;
	const bool bStaticJITGeneration = Session.bStaticJITGeneration;
	auto& CompilingModulesByName = Session.CompilingModulesByName;
	auto& CompiledModules = Session.CompiledModules;
	bool& bHadCompileErrors = Session.bHadCompileErrors;
	bool& bCompiledThroughBuilder = Session.bCompiledThroughBuilder;

	if (CompileType == ECompileType::Initial
		|| CompileType == ECompileType::FullReload
		|| CompileType == ECompileType::SoftReloadOnly)
	{
		for (const TSharedRef<FAngelscriptModuleDesc>& Module : InModules)
		{
			for (const FAngelscriptModuleDesc::FCodeSection& Section : Module->Code)
			{
				auto& Diag = Diagnostics.FindOrAdd(Section.AbsoluteFilename);
				Diag.Diagnostics.Reset();
				Diag.Filename = Section.AbsoluteFilename;
				Diag.bIsCompiling = true;
			}
			ensureMsgf(
				!CompilingModulesByName.Contains(Module->ModuleName),
				TEXT("Duplicate module %s"),
				*Module->ModuleName);
			CompilingModulesByName.Add(Module->ModuleName, Module);
			CompiledModules.Add(Module);
		}

		TArray<asCDefinitions*> ExistingAttachedScriptSets;
		TSet<const asCDefinitions*> ExcludedReplacedScriptSets;
		if (CompileType != ECompileType::Initial)
		{
			PendingDependencyRequirements.Reset();
			TSet<FString> ReplacingModuleNames;
			TArray<asCDefinitions*> ReplaceSets;
			for (const TSharedRef<FAngelscriptModuleDesc>& Module : InModules)
			{
				ReplacingModuleNames.Add(Module->ModuleName);
				AngelscriptEngineBuilderJoin_Private::RemovePublishedScriptSet(ScriptEngine, Module->ModuleName);
				if (TSharedRef<FAngelscriptModuleDesc>* Old =
					ActiveModules.Find(MakeModuleName(Module->ModuleName)))
				{
					if (asCDefinitions* Set =
						AngelscriptEngineBuilderJoin_Private::ScriptSetFromHost(**Old))
					{
						ReplaceSets.AddUnique(Set);
						ExcludedReplacedScriptSets.Add(Set);
					}
				}
			}
			AngelscriptEngineBuilderJoin_Private::CollectPublishedScriptSets(
				ScriptEngine,
				ReplacingModuleNames,
				ExistingAttachedScriptSets);
			if (ReplaceSets.Num() > 0)
			{
				ScriptEngine->UnpublishDefinitionSets(ReplaceSets);
			}
		}

		auto CompileBuilderWave = [&](
			const TArray<TSharedRef<FAngelscriptModuleDesc>>& WaveModules,
			TArray<asCDefinitions*>& AttachedSets) -> bool
		{
			FString BuilderError;
			if (!AngelscriptEngineBuilderJoin_Private::CompileInitialModulesThroughBuilder(
				*ScriptEngine,
				WaveModules,
				CompileType != ECompileType::Initial,
				TempNameIndex,
				BuilderError,
				nullptr,
				[&](const TSharedRef<FAngelscriptModuleDesc>& Module, asEBuilderStage Stage, bool bSucceeded)
				{
					const auto Emit = [&](EAngelscriptCompilationEventType Type, const TCHAR* Phase)
					{
						AngelscriptEngineCompilationEvents_Private::BroadcastModuleEvent(Type, FName(Phase),
							CompilationContext.GetRunId(), CompileType, CompilationContext.GetCachePolicy(), Module, bSucceeded);
					};
					switch (Stage)
					{
					case asEBuilderStage::SourceReady:
						Emit(EAngelscriptCompilationEventType::CompileModuleAssembly, TEXT("Compile.ModuleAssembly")); break;
					case asEBuilderStage::DeclarationsCollected:
						Emit(EAngelscriptCompilationEventType::CompileModuleParse, TEXT("Compile.ModuleParse")); break;
					case asEBuilderStage::DefinitionsBuilt:
						Emit(EAngelscriptCompilationEventType::CompileModuleGenerateTypes, TEXT("Compile.ModuleGenerateTypes"));
						Emit(EAngelscriptCompilationEventType::CompileModuleGenerateFunctions, TEXT("Compile.ModuleGenerateFunctions")); break;
					case asEBuilderStage::LayoutsFinalized:
						Emit(EAngelscriptCompilationEventType::CompileModuleLayout, TEXT("Compile.ModuleLayout")); break;
					case asEBuilderStage::ByteCodeEmitted:
						Emit(EAngelscriptCompilationEventType::CompileModuleCompileCode, TEXT("Compile.ModuleCompileCode"));
						Emit(EAngelscriptCompilationEventType::CompileModuleGlobals, TEXT("Compile.ModuleGlobals")); break;
					default: break;
					}
				},
				AttachedSets,
				TFunction<void(const FAngelscriptModuleDesc&, const asCDefinitions&, AngelscriptEngineBuilderJoin_Private::FBuiltByteCodeCapture&&)>(
					[this](const FAngelscriptModuleDesc& CommittedDesc,
						const asCDefinitions&,
						AngelscriptEngineBuilderJoin_Private::FBuiltByteCodeCapture&& ByteCodeCapture)
					{
						auto DepEntry = MakeShared<FPendingDependencyRequirements>();
						DepEntry->Requirements = ByteCodeCapture.Requirements;
						PendingDependencyRequirements.Add(CommittedDesc.ModuleName, MoveTemp(DepEntry));
						if (bCaptureModuleCacheArtifactsDuringReload)
						{
							auto Cap = MakeShared<FReloadCapturedModuleArtifact>();
							UE::Angelscript::ModuleCache::FModuleDescCodec::Encode(CommittedDesc, Cap->EncodedModuleDesc);
							Cap->EncodedByteCode = MoveTemp(ByteCodeCapture.EncodedBytes);
							Cap->Requirements = MoveTemp(ByteCodeCapture.Requirements);
							PendingReloadCacheCaptures.Add(CommittedDesc.ModuleName, MoveTemp(Cap));
						}
					}),
				&AttachedSets,
				nullptr,
				false,
				bCaptureModuleCacheArtifactsDuringReload,
				ExcludedReplacedScriptSets.IsEmpty() ? nullptr : &ExcludedReplacedScriptSets))
			{
				bool bHasLocatedError = false;
				for (const auto& Pair : Diagnostics)
					bHasLocatedError |= Pair.Value.Diagnostics.ContainsByPredicate([](const FDiagnostic& Diagnostic)
					{ return Diagnostic.bIsError && Diagnostic.Row > 0; });
				for (const TSharedRef<FAngelscriptModuleDesc>& Module : WaveModules)
				{
					Module->bCompileError = true;
					Module->ScriptModule = nullptr;
					if (!bHasLocatedError) ScriptCompileError(Module, 1, BuilderError);
				}
				bHadCompileErrors = true;
				return false;
			}
			return true;
		};

		if (CompileBuilderWave(InModules, ExistingAttachedScriptSets)
			&& CompileType != ECompileType::Initial
			&& CompileOptions.ExpandDependentModules
			&& !ModuleDependencyIndex.IsEmpty())
		{
			using namespace UE::Angelscript::ModuleCache;

			TMap<FString, FModuleCacheHeader> RecompiledHeaders;
			TSet<FString> AccumulatedDeltaTopLevelNames;
			TArray<TSharedRef<FAngelscriptModuleDesc>> JustCompiledWave = InModules;

			// Build live definitions map (active untouched + freshly compiled candidates).
			TMap<FString, const asCDefinitions*> LiveDefsByName;
			TMap<const asCDefinitions*, FString> LiveDefsToName;
			for (const TPair<FName, TSharedRef<FAngelscriptModuleDesc>>& ActivePair : ActiveModules)
			{
				if (ActivePair.Value->RuntimeDefinitions.IsValid() && ActivePair.Value->RuntimeDefinitions->Get())
				{
					const asCDefinitions* Defs = ActivePair.Value->RuntimeDefinitions->Get();
					LiveDefsByName.Add(ActivePair.Value->ModuleName, Defs);
					LiveDefsToName.Add(Defs, ActivePair.Value->ModuleName);
				}
			}

			while (!JustCompiledWave.IsEmpty() && !bHadCompileErrors)
			{
				for (const TSharedRef<FAngelscriptModuleDesc>& Mod : JustCompiledWave)
				{
					if (Mod->RuntimeDefinitions.IsValid() && Mod->RuntimeDefinitions->Get())
					{
						const asCDefinitions* Defs = Mod->RuntimeDefinitions->Get();
						LiveDefsByName.Add(Mod->ModuleName, Defs);
						LiveDefsToName.Add(Defs, Mod->ModuleName);
					}
				}

				TMap<FString, FModuleCacheHeader> WorkingHeaders = ModuleDependencyIndex.GetAllHeaders();
				for (const TPair<FString, FModuleCacheHeader>& Pair : RecompiledHeaders)
				{
					WorkingHeaders.Add(Pair.Key, Pair.Value);
				}

				TSet<FString> NextWaveNames;
				TSet<FString> WaveLayoutChangedModules;
				TArray<FString> WaveModuleNames;
				WaveModuleNames.Reserve(JustCompiledWave.Num());

				for (const TSharedRef<FAngelscriptModuleDesc>& Mod : JustCompiledWave)
				{
					WaveModuleNames.Add(Mod->ModuleName);
					const asCDefinitions* Defs = (Mod->RuntimeDefinitions.IsValid() ? Mod->RuntimeDefinitions->Get() : nullptr);
					if (!Defs)
					{
						continue;
					}
					FModuleSourceGroup Group;
					Group.ModuleName = Mod->ModuleName;
					TConstArrayView<AS_NAMESPACE_QUALIFIER asSByteCodeRequirement> Reqs;
					if (const TSharedPtr<FPendingDependencyRequirements>* Captured = PendingDependencyRequirements.Find(Mod->ModuleName);
						Captured && Captured->IsValid())
					{
						Reqs = MakeArrayView((*Captured)->Requirements);
					}
					FModuleCacheHeader NewHeader;
					if (!FModuleCachePlanner::BuildModuleHeader(
						ActiveModuleCacheCompat, Group, *Mod, *Defs, Reqs, LiveDefsByName, WorkingHeaders, NewHeader))
					{
						continue;
					}

					const FModuleCacheHeader* OldHeader = ModuleDependencyIndex.FindHeader(Mod->ModuleName);
					const TArray<FString> EmptyNames;
					const TSet<FString> DeltaNames = FModuleCachePlanner::ComputeDeltaTopLevelNames(
						OldHeader ? OldHeader->TopLevelSymbolNames : EmptyNames,
						NewHeader.TopLevelSymbolNames);
					AccumulatedDeltaTopLevelNames.Append(DeltaNames);

					TSet<FString> LayoutDeps;
					TSet<AS_NAMESPACE_QUALIFIER asSStableKey> NewLayoutKeys;
					FAngelscriptModuleDependencyIndex::ExtractLayoutMetadata(*Defs, LiveDefsToName, LayoutDeps, NewLayoutKeys);
					if (ModuleDependencyIndex.HasLayoutContractChanged(Mod->ModuleName, NewHeader, NewLayoutKeys))
					{
						WaveLayoutChangedModules.Add(Mod->ModuleName);
					}

					WorkingHeaders.Add(Mod->ModuleName, NewHeader);
					RecompiledHeaders.Add(Mod->ModuleName, MoveTemp(NewHeader));
				}

				// 1. Direct consumers of this wave checked via fine-grained symbol early cutoff.
				for (const FString& ProviderName : WaveModuleNames)
				{
					if (const TSet<FString>* DirectConsumers = ModuleDependencyIndex.FindDirectConsumers(ProviderName))
					{
						for (const FString& ConsumerName : *DirectConsumers)
						{
							if (CompilingModulesByName.Contains(ConsumerName) || NextWaveNames.Contains(ConsumerName))
							{
								continue;
							}
							const FModuleCacheHeader* ConsumerHeader = ModuleDependencyIndex.FindHeader(ConsumerName);
							if (!ConsumerHeader
								|| !FModuleCachePlanner::CanModuleEarlyCutoff(
									*ConsumerHeader,
									RecompiledHeaders,
									CompileOptions.RemovedModuleNames,
									AccumulatedDeltaTopLevelNames))
							{
								NextWaveNames.Add(ConsumerName);
							}
						}
					}
				}

				// 2. Transitive layout/inheritance consumers when any struct/class layout changed.
				for (const FString& LayoutProvider : WaveLayoutChangedModules)
				{
					TSet<FString> LayoutConsumers;
					ModuleDependencyIndex.CollectTransitiveLayoutConsumers(LayoutProvider, LayoutConsumers);
					for (const FString& ConsumerName : LayoutConsumers)
					{
						if (!CompilingModulesByName.Contains(ConsumerName))
						{
							NextWaveNames.Add(ConsumerName);
						}
					}
				}

				// 3. Name-shadowing guard across all remaining active modules when top-level symbols changed.
				if (!AccumulatedDeltaTopLevelNames.IsEmpty())
				{
					for (const TPair<FString, FModuleCacheHeader>& Pair : ModuleDependencyIndex.GetAllHeaders())
					{
						if (CompilingModulesByName.Contains(Pair.Key) || NextWaveNames.Contains(Pair.Key))
						{
							continue;
						}
						if (FModuleCachePlanner::HasNameShadowingRisk(Pair.Value, AccumulatedDeltaTopLevelNames))
						{
							NextWaveNames.Add(Pair.Key);
						}
					}
				}

				if (NextWaveNames.IsEmpty())
				{
					break;
				}

				TArray<TSharedRef<FAngelscriptModuleDesc>> ExpandedModules;
				if (!CompileOptions.ExpandDependentModules(NextWaveNames, ExpandedModules))
				{
					bHadCompileErrors = true;
					break;
				}

				// Filter out any already-compiling modules and unpublish old sets for the new wave.
				TArray<TSharedRef<FAngelscriptModuleDesc>> WaveToBuild;
				TSet<FString> WaveExcludeNames;
				TArray<asCDefinitions*> WaveReplaceSets;
				for (const TSharedRef<FAngelscriptModuleDesc>& ExpMod : ExpandedModules)
				{
					if (CompilingModulesByName.Contains(ExpMod->ModuleName))
					{
						continue;
					}
					for (const FAngelscriptModuleDesc::FCodeSection& Section : ExpMod->Code)
					{
						auto& Diag = Diagnostics.FindOrAdd(Section.AbsoluteFilename);
						Diag.Diagnostics.Reset();
						Diag.Filename = Section.AbsoluteFilename;
						Diag.bIsCompiling = true;
					}
					CompilingModulesByName.Add(ExpMod->ModuleName, ExpMod);
					CompiledModules.Add(ExpMod);
					WaveToBuild.Add(ExpMod);
					WaveExcludeNames.Add(ExpMod->ModuleName);
					AngelscriptEngineBuilderJoin_Private::RemovePublishedScriptSet(ScriptEngine, ExpMod->ModuleName);
					if (TSharedRef<FAngelscriptModuleDesc>* Old = ActiveModules.Find(MakeModuleName(ExpMod->ModuleName)))
					{
						if (asCDefinitions* OldSet = AngelscriptEngineBuilderJoin_Private::ScriptSetFromHost(**Old))
						{
							WaveReplaceSets.AddUnique(OldSet);
							ExcludedReplacedScriptSets.Add(OldSet);
						}
					}
				}

				if (WaveToBuild.IsEmpty())
				{
					break;
				}
				if (WaveReplaceSets.Num() > 0)
				{
					ScriptEngine->UnpublishDefinitionSets(WaveReplaceSets);
				}

				// Rebuild attached sets from all currently published sets (includes Wave 1's new defs, excludes Wave 2's old defs).
				ExistingAttachedScriptSets.Reset();
				AngelscriptEngineBuilderJoin_Private::CollectPublishedScriptSets(
					ScriptEngine, WaveExcludeNames, ExistingAttachedScriptSets);

				if (!CompileBuilderWave(WaveToBuild, ExistingAttachedScriptSets))
				{
					break;
				}
				JustCompiledWave = MoveTemp(WaveToBuild);
			}
		}
		bCompiledThroughBuilder = true;
		ScriptEngine->deferValidationOfTemplateTypes = false;
		ScriptEngine->deferCalculatingTemplateSize = false;
	}
}

void FAngelscriptEngine::CompileModules_RunLegacyStages(FCompileModulesSession& Session)
{
	const ECompileType CompileType = Session.CompileType;
	const auto& InModules = Session.InModules;
	const auto& CompileOptions = Session.CompileOptions;
	auto& CompilationContext = Session.CompilationContext;
	auto& SlowTask = Session.SlowTask;
	asCScriptEngine* ScriptEngine = Session.ScriptEngine;
	const bool bStaticJITGeneration = Session.bStaticJITGeneration;
	const bool bUseRecompileAvoidance = Session.bUseRecompileAvoidance;
	auto& CompilingModulesByName = Session.CompilingModulesByName;
	auto& CompilingClassesByName = Session.CompilingClassesByName;
	auto& CompiledModules = Session.CompiledModules;
	auto& ModulesToUpdateReferences = Session.ModulesToUpdateReferences;
	auto& ScriptUpdateMap = Session.ScriptUpdateMap;
	auto& SuppressedActiveModules = Session.SuppressedActiveModules;
	bool& bHadCompileErrors = Session.bHadCompileErrors;
	bool& bCompiledThroughBuilder = Session.bCompiledThroughBuilder;
	auto CollectFailedScriptModules = [&Session]() { return Session.CollectFailedScriptModules(); };

	if (!bCompiledThroughBuilder)
	{
		FAngelscriptScopeTimer Timer(TEXT("script compilation total"));
		int32 ProgressUpdateCounter = 0;
		int32 ProgressUpdatesDone = 0;

		TArray<TSharedRef<FAngelscriptModuleDesc>> CompilationQueue;
		bool bRecompiledAnyDependencies = false;

		// Queue up all changed modules for compilation
		CompilationQueue.Append(InModules);

		// Reset diagnostics for each module
		for (auto& Elem : Diagnostics)
			Elem.Value.bIsCompiling = false;

		// Recursively resolve all dependencies
		{
			FAngelscriptScopeTimer StageTimer(TEXT("script compilation stage1 and stage2"));
			while (CompilationQueue.Num() != 0)
			{
				TArray<TSharedRef<FAngelscriptModuleDesc>> CurrentCompileList = MoveTemp(CompilationQueue);
				CompilationQueue.Reset();

				// Initial setup for compilation
				for (int i = 0, Count = CurrentCompileList.Num(); i < Count; ++i)
				{
					auto Module = CurrentCompileList[i];

					// Setup diagnostic capture
					for (auto Section : Module->Code)
					{
						auto& Diag = Diagnostics.FindOrAdd(Section.AbsoluteFilename);
						Diag.Diagnostics.Reset();
						Diag.Filename = Section.AbsoluteFilename;
						Diag.bIsCompiling = true;
					}

					// Add it to a lookup table so imports can do fast lookups later
					ensureMsgf(!CompilingModulesByName.Contains(Module->ModuleName), TEXT("Duplicate module %s"), *Module->ModuleName);
					CompilingModulesByName.Add(Module->ModuleName, Module);
					CompiledModules.Add(Module);

					// Remove the old module so the script engine can no longer see it
					if (CompileType != ECompileType::Initial)
					{
						auto* OldModule = ActiveModules.Find(MakeModuleName(Module->ModuleName));
						if (OldModule != nullptr)
						{
							auto* OldScriptModule = (asCModule*)(*OldModule)->ScriptModule;
							if (OldScriptModule != nullptr)
							{
								OldScriptModule->RemoveTypesAndGlobalsFromEngineAvailability();
								SuppressedActiveModules.Add(OldScriptModule);
							}
						}
					}

					// Mark which classes we're compiling
					for (auto Class : Module->Classes)
						CompilingClassesByName.Add(Class->ClassName, Class);
				}


				// Stage 1
				for (int i = 0, Count = CurrentCompileList.Num(); i < Count; ++i)
				{
					auto Module = CurrentCompileList[i];

					// Update progress indicator
					if (--ProgressUpdateCounter <= 0 && ProgressUpdatesDone < 10)
					{
						SlowTask.EnterProgressFrame(0.025f);
						ProgressUpdateCounter = FMath::Max(CurrentCompileList.Num() / 10, 10);
						ProgressUpdatesDone += 1;
					}

					TArray<TSharedRef<FAngelscriptModuleDesc>> ImportedModules;
					CompileModule_Types_Stage1(
						CompileType,
						Module,
						ImportedModules,
						CompileOptions);

					AngelscriptEngineCompilationEvents_Private::BroadcastModuleEvent(
						EAngelscriptCompilationEventType::CompileModuleAssembly,
						TEXT("Compile.ModuleAssembly"),
						CompilationContext.GetRunId(),
						CompileType,
						CompilationContext.GetCachePolicy(),
						Module,
						!Module->bCompileError);
				}

				// In parallel, parse the script code
				int ModulesPerTask = 100;
				int TaskCount = 1 + CurrentCompileList.Num() / ModulesPerTask;
				ParallelFor(TaskCount, [&](int TaskIndex)
				{
					int StartIndex = (TaskIndex * ModulesPerTask);
					int EndIndex = FMath::Min(StartIndex + ModulesPerTask, CurrentCompileList.Num());
					for (int i = StartIndex; i < EndIndex; ++i)
					{
						auto Module = CurrentCompileList[i];
						asCModule* ScriptModule = Module->ScriptModule;
						if (ScriptModule == nullptr)
							continue;
						if (Module->bLoadedPrecompiledCode)
							continue;
						if (Module->bCompileError)
							continue;

						// Add types from the module into the engine
						int Result = asNOT_SUPPORTED;
						if (Result != asSUCCESS)
						{
							Module->bCompileError = true;
							bHadCompileErrors = true;
						}
					}
				});

				for (int i = 0, Count = CurrentCompileList.Num(); i < Count; ++i)
				{
					auto Module = CurrentCompileList[i];
					asCModule* ScriptModule = Module->ScriptModule;
					if (ScriptModule == nullptr)
						continue;
					if (Module->bLoadedPrecompiledCode)
						continue;

					AngelscriptEngineCompilationEvents_Private::BroadcastModuleEvent(
						EAngelscriptCompilationEventType::CompileModuleParse,
						TEXT("Compile.ModuleParse"),
						CompilationContext.GetRunId(),
						CompileType,
						CompilationContext.GetCachePolicy(),
						Module,
						!Module->bCompileError);
				}

				// Now that everything is parsed, generate the actual types
				for (auto Module : CompiledModules)
				{
					asCModule* ScriptModule = Module->ScriptModule;
					if (ScriptModule == nullptr)
						continue;
					if (Module->bLoadedPrecompiledCode)
						continue;
					if (Module->bCompileError)
						continue;

					// Add types from the module into the engine
					int Result = asNOT_SUPPORTED;
					if (Result != asSUCCESS)
					{
						Module->bCompileError = true;
						bHadCompileErrors = true;
					}

					AngelscriptEngineCompilationEvents_Private::BroadcastModuleEvent(
						EAngelscriptCompilationEventType::CompileModuleGenerateTypes,
						TEXT("Compile.ModuleGenerateTypes"),
						CompilationContext.GetRunId(),
						CompileType,
						CompilationContext.GetCachePolicy(),
						Module,
						!Module->bCompileError);
				}

				// If parsing failed on one of our modules during a hotreload,
				// we want to ignore any non-parsing-related errors afterward.
				// This is so we don't spam errors in dependencies.
				if (bHadCompileErrors && CompileType != ECompileType::Initial)
					bIgnoreCompileErrorDiagnostics = true;

				// Stage 2
				for (int i = 0, Count = CurrentCompileList.Num(); i < Count; ++i)
				{
					auto Module = CurrentCompileList[i];

					// Update progress indicator
					if (--ProgressUpdateCounter <= 0 && ProgressUpdatesDone < 10)
					{
						SlowTask.EnterProgressFrame(0.025f);
						ProgressUpdateCounter = FMath::Max(CurrentCompileList.Num() / 10, 10);
						ProgressUpdatesDone += 1;
					}

					// Perform stage 2 of compilation
					CompileModule_Functions_Stage2(CompileType, Module);

					AngelscriptEngineCompilationEvents_Private::BroadcastModuleEvent(
						EAngelscriptCompilationEventType::CompileModuleGenerateFunctions,
						TEXT("Compile.ModuleGenerateFunctions"),
						CompilationContext.GetRunId(),
						CompileType,
						CompilationContext.GetCachePolicy(),
						Module,
						!Module->bCompileError);

					// Cancel out on a compile error if we're
					// doing a hot-reload compile.
					if (Module->bCompileError)
						bHadCompileErrors = true;
				}

				if (bUseRecompileAvoidance)
				{
					// Collect which types are updated to which for each module we compiled
					for (int i = 0, Count = CurrentCompileList.Num(); i < Count; ++i)
					{
						auto Module = CurrentCompileList[i];
						
						asCModule* ScriptModule = Module->ScriptModule;
						if (ScriptModule == nullptr)
							continue;
						if (Module->bCompileError)
							continue;

						// Link up the old and new script modules
						auto OldModule = ActiveModules.Find(MakeModuleName(Module->ModuleName));
						if (OldModule != nullptr)
						{
							auto* OldScriptModule = (*OldModule)->ScriptModule;
							check(OldScriptModule != nullptr);

							ScriptModule->CollectUpdatedTypeReferences(
								OldScriptModule,
								OUT ScriptUpdateMap);

							ScriptModule->ReloadOldModule = OldScriptModule;
							OldScriptModule->ReloadNewModule = ScriptModule;
						}
					}

					// Each module we just compiled should check whether there were structural changes
					for (int i = 0, Count = CurrentCompileList.Num(); i < Count; ++i)
					{
						auto Module = CurrentCompileList[i];
						
						asCModule* ScriptModule = Module->ScriptModule;
						if (ScriptModule == nullptr)
							continue;
						if (Module->bCompileError)
							continue;

						bool bHasStructuralChanges = false;

						// Link up the old and new script modules
						if (ScriptModule->ReloadOldModule != nullptr)
						{
							ScriptModule->DiffForReferenceUpdate(
								ScriptModule->ReloadOldModule,
								OUT ScriptUpdateMap,
								OUT bHasStructuralChanges);
						}
						else
						{
							bHasStructuralChanges = true;
						}

						if (bHasStructuralChanges)
							ScriptModule->ReloadState = asCModule::EReloadState::RecompiledWithStructuralChanges;
						else
							ScriptModule->ReloadState = asCModule::EReloadState::RecompiledOnlyCodeChanges;

						// Link up the old and new script modules
						if (ScriptModule->ReloadOldModule != nullptr)
							ScriptModule->ReloadOldModule->ReloadState = ScriptModule->ReloadState;
					}

					// Go through all existing modules that we aren't already recompiling, and mark them
					// appropriately based on what the dependencies are doing.
					bool bMarkedNewStructuralChanges = true;
					while (bMarkedNewStructuralChanges)
					{
						bMarkedNewStructuralChanges = false;

						for (auto ModuleElem : ActiveModules)
						{
							auto OldModule = ModuleElem.Value;
							asCModule* OldScriptModule = OldModule->ScriptModule;
							if (OldScriptModule == nullptr)
								continue;
							if (OldScriptModule->ReloadState == asCModule::EReloadState::RecompiledWithStructuralChanges)
								continue;
							if (OldScriptModule->ReloadState == asCModule::EReloadState::QueuedForCompilation)
								continue;

							// Code changes only compiles can get upgraded to structural compiles if any of our structural dependencies changed
							if (OldScriptModule->ReloadState == asCModule::EReloadState::RecompiledOnlyCodeChanges)
							{
								for (const auto& DependencyElem : OldScriptModule->moduleDependencies)
								{
									if (DependencyElem.Value.bIsStructuralDependency)
									{
										if (DependencyElem.Key->ReloadState == asCModule::EReloadState::RecompiledWithStructuralChanges)
										{
											// One of our structural dependencies ended up with a structural change, so we
											// definitely need to have a structural change on our end as well!
											OldScriptModule->ReloadState = asCModule::EReloadState::RecompiledWithStructuralChanges;
											OldScriptModule->ReloadNewModule->ReloadState = asCModule::EReloadState::RecompiledWithStructuralChanges;

											// We need to re-check all moduls after upgrading something to a structural change
											bMarkedNewStructuralChanges = true;

											break;
										}
									}
								}

								continue;
							}

							// If we haven't decided to compile it yet, we might choose to do so now
							check(OldScriptModule->ReloadState == asCModule::EReloadState::None 
								|| OldScriptModule->ReloadState == asCModule::EReloadState::UpdateReferences);

							bool bWantUpdateReferences = false;
							bool bTriggeredCompile = false;

							for (const auto& DependencyElem : OldScriptModule->moduleDependencies)
							{
								if (DependencyElem.Key->ReloadState == asCModule::EReloadState::RecompiledOnlyCodeChanges)
								{
									// If this is a hard value dependency we need to recompile anyway, even if it was only a code change
									if (DependencyElem.Value.bIsHardValueDependency || DependencyElem.Value.bIsStructuralDependency)
									{
										bTriggeredCompile = true;
										break;
									}
									else
									{
										// Otherwise we only update references and don't recompile
										bWantUpdateReferences = true;
									}
								}
								else if (DependencyElem.Key->ReloadState == asCModule::EReloadState::RecompiledWithStructuralChanges)
								{
									bTriggeredCompile = true;
									break;
								}
							}

							if (bTriggeredCompile)
							{
								// We no longer want to update references in the old module
								ModulesToUpdateReferences.Remove(OldModule);

								// Create a copy of the old module's preprocessor data so we can re-compile it
								TSharedRef<FAngelscriptModuleDesc> NewModule = MakeShared<FAngelscriptModuleDesc>(*OldModule);
								NewModule->ScriptModule = nullptr;
								NewModule->bCompileError = false;
								NewModule->bLoadedPrecompiledCode = false;
								NewModule->bLoadedIncrementalCache = false;
								NewModule->Classes.Reset();
								for (int ClassIndex = 0, ClassCount = OldModule->Classes.Num(); ClassIndex < ClassCount; ++ClassIndex)
								{
									TSharedRef<FAngelscriptClassDesc> OldClass = OldModule->Classes[ClassIndex];
									TSharedRef<FAngelscriptClassDesc> NewClass = MakeShared<FAngelscriptClassDesc>(*OldClass);
									NewClass->ScriptType = nullptr;
									NewClass->Class = nullptr;
									NewClass->Struct = nullptr;

									// This can have changed! Make sure we look this up again using the descriptors we are currently recompiling!
									// We need to check the whole inheritance tree, not just one step, in case we haven't propagated stuff yet!
									TSharedPtr<FAngelscriptClassDesc> Supermost = NewClass;
									while (!Supermost->bSuperIsCodeClass)
									{
										TSharedPtr<FAngelscriptClassDesc> CheckSuper;
										auto* CompilingSuper = CompilingClassesByName.Find(Supermost->SuperClass);
										if (CompilingSuper != nullptr)
											CheckSuper = *CompilingSuper;

										if (!CheckSuper.IsValid())
											CheckSuper = FAngelscriptEngine::Get().GetClass(Supermost->SuperClass);
										if (!CheckSuper.IsValid())
											break;

										Supermost = CheckSuper;
									}
									NewClass->CodeSuperClass = Supermost->CodeSuperClass;

									NewClass->Properties.Reset();
									for (int PropertyIndex = 0, PropertyCount = OldClass->Properties.Num(); PropertyIndex < PropertyCount; ++PropertyIndex)
									{
										TSharedRef<FAngelscriptPropertyDesc> OldProperty = OldClass->Properties[PropertyIndex];
										TSharedRef<FAngelscriptPropertyDesc> NewProperty = MakeShared<FAngelscriptPropertyDesc>(*OldProperty);
										NewProperty->ScriptPropertyIndex = -1;
										NewProperty->ScriptPropertyOffset = 0;
										NewProperty->bIsPrivate = false;
										NewProperty->bIsProtected = false;
										NewProperty->PropertyType = FAngelscriptTypeUsage();

										NewClass->Properties.Add(NewProperty);
									}

									NewClass->Methods.Reset();
									for (int MethodIndex = 0, MethodCount = OldClass->Methods.Num(); MethodIndex < MethodCount; ++MethodIndex)
									{
										TSharedRef<FAngelscriptFunctionDesc> OldMethod = OldClass->Methods[MethodIndex];
										TSharedRef<FAngelscriptFunctionDesc> NewMethod = MakeShared<FAngelscriptFunctionDesc>(*OldMethod);
										NewMethod->ScriptFunction = nullptr;
										NewMethod->bIsNoOp = false;
										NewMethod->bIsConstMethod = false;
										if (!NewMethod->OriginalFunctionName.IsEmpty())
										{
											NewMethod->FunctionName = MoveTemp(NewMethod->OriginalFunctionName);
											NewMethod->OriginalFunctionName.Reset();
										}
										NewMethod->bIsPrivate = false;
										NewMethod->bIsProtected = false;
										NewMethod->Arguments.Reset();
										NewMethod->ReturnType = FAngelscriptTypeUsage();

										NewClass->Methods.Add(NewMethod);
									}

									NewModule->Classes.Add(NewClass);
								}

								NewModule->Enums.Reset();
								for (int EnumIndex = 0, EnumCount = OldModule->Enums.Num(); EnumIndex < EnumCount; ++EnumIndex)
								{
									TSharedRef<FAngelscriptEnumDesc> OldEnum = OldModule->Enums[EnumIndex];
									TSharedRef<FAngelscriptEnumDesc> NewEnum = MakeShared<FAngelscriptEnumDesc>(*OldEnum);
									NewEnum->Enum = nullptr;
									NewEnum->ScriptType = nullptr;
									NewEnum->ValueNames.Reset();
									NewEnum->EnumValues.Reset();

									NewModule->Enums.Add(NewEnum);
								}

								NewModule->Delegates.Reset();
								for (int DelegateIndex = 0, DelegateCount = OldModule->Delegates.Num(); DelegateIndex < DelegateCount; ++DelegateIndex)
								{
									TSharedRef<FAngelscriptDelegateDesc> OldDelegate = OldModule->Delegates[DelegateIndex];
									TSharedRef<FAngelscriptDelegateDesc> NewDelegate = MakeShared<FAngelscriptDelegateDesc>(*OldDelegate);
									NewDelegate->ScriptType = nullptr;
									NewDelegate->Signature = nullptr;
									NewDelegate->Function = nullptr;

									NewModule->Delegates.Add(NewDelegate);
								}

								bRecompiledAnyDependencies = true;
								CompilationQueue.Add(NewModule);

								OldScriptModule->ReloadState = asCModule::EReloadState::QueuedForCompilation;
							}
							else if (bWantUpdateReferences)
							{
								// Add the module to have its references updated. We don't need to recompile at this point.
								ModulesToUpdateReferences.Add(OldModule);
								OldScriptModule->ReloadState = asCModule::EReloadState::UpdateReferences;
							}
						}
					}
				}
			}
		}

		// If any dependencies were compiled _later_ than the original batch, we need to do type reference replacement
		// The modules that were compiled first could be referencing the *old* versions of the types declared in
		// the modules that were compiled later, so we just do a big pass on all the type data.
		if (bRecompiledAnyDependencies || ModulesToUpdateReferences.Num() != 0)
		{
			FAngelscriptScopeTimer StageTimer(TEXT("script reload reference replacement"));

			// For each class that was recompiled, we need to check which template instances it had,
			// and then add all the functions and properties to the replacement list
			struct FTemplateReplacementHelper
			{
				static asCTypeInfo* CreateReplacementTemplateType(
					asCScriptEngine* Engine,
					asModuleReferenceUpdateMap& ScriptUpdateMap,
					asCObjectType* OldInstance,
					asCModule* RequestingModule)
				{
					asCTypeInfo* ReplacedInstance = ScriptUpdateMap.Types.FindRef(OldInstance);
					if (ReplacedInstance != nullptr)
					{
						check(ReplacedInstance->module != nullptr && ReplacedInstance->module->ReloadNewModule == nullptr);
						Engine->TrackTemplateInstanceBuildRequest(
							static_cast<asCObjectType*>(ReplacedInstance),
							RequestingModule);
						return ReplacedInstance;
					}

					asCArray<asCDataType> subTypes = OldInstance->templateSubTypes;

					bool bRequiresReplacement = false;
					for (int i = 0, Count = subTypes.GetLength(); i < Count; ++i)
					{
						if (auto* TypeInfo = (asCTypeInfo*)subTypes[i].GetTypeInfo())
						{
							if (auto* Replacement = ScriptUpdateMap.Types.FindRef(TypeInfo))
							{
								subTypes[i].SetTypeInfo(Replacement);
								bRequiresReplacement = true;

								check(Replacement->module != nullptr && Replacement->module->ReloadNewModule == nullptr);
							}
							else if (TypeInfo->flags & asOBJ_TEMPLATE)
							{
								// Need to recursively create subtypes that are also templates, because we
								// might not actually have gotten to this type yet.
								asCTypeInfo* NewSubTemplateInstance = CreateReplacementTemplateType(
									Engine,
									ScriptUpdateMap,
									(asCObjectType*)TypeInfo,
									RequestingModule
								);

								if (NewSubTemplateInstance != nullptr)
								{
									bRequiresReplacement = true;
									subTypes[i].SetTypeInfo(NewSubTemplateInstance);

									check(NewSubTemplateInstance->module != nullptr && NewSubTemplateInstance->module->ReloadNewModule == nullptr);
								}
							}
							else
							{
								if (TypeInfo->module != nullptr && TypeInfo->module->ReloadNewModule != nullptr)
								{
									// This is an old type that no longer exists in the new module (compile errors?)
									// We should avoid replacement on this type entirely.
									return nullptr;
								}
							}
						}
					}

					if (!bRequiresReplacement)
						return nullptr;

					asCObjectType* NewInstance = Engine->GetTemplateInstanceType(
						OldInstance->templateBaseType,
						subTypes,
						RequestingModule);

					// Add the template type and all its functions and properties to the replacement map
					ScriptUpdateMap.Types.Add(OldInstance, NewInstance);

					// Keep the old instance alive, because we might want to replace it back if there's a compile error later
					OldInstance->AddRefInternal();
					ScriptUpdateMap.TemplateInstances.Add(OldInstance, NewInstance);

					check(OldInstance->properties.GetLength() == NewInstance->properties.GetLength());
					for (int i = 0, Count = OldInstance->properties.GetLength(); i < Count; ++i)
						ScriptUpdateMap.ObjectProperties.Add(OldInstance->properties[i], NewInstance->properties[i]);

					check(OldInstance->methods.GetLength() == NewInstance->methods.GetLength());
					for (int i = 0, Count = OldInstance->methods.GetLength(); i < Count; ++i)
					{
						asCScriptFunction* OldFunction = Engine->scriptFunctions[OldInstance->methods[i]];
						if (!OldFunction->traits.GetTrait(asTRAIT_GENERIC_TEMPLATE_FUNCTION))
						{
							asCScriptFunction* NewFunction = Engine->GenerateTemplateFunction(NewInstance, Engine->scriptFunctions[NewInstance->methods[i]]);
							ScriptUpdateMap.Functions.Add(OldFunction, NewFunction);
						}
					}

					check(OldInstance->beh.constructors.GetLength() == NewInstance->beh.constructors.GetLength());
					for (int i = 0, Count = OldInstance->beh.constructors.GetLength(); i < Count; ++i)
					{
						asCScriptFunction* OldFunction = Engine->scriptFunctions[OldInstance->beh.constructors[i]];
						if (!OldFunction->traits.GetTrait(asTRAIT_GENERIC_TEMPLATE_FUNCTION))
						{
							asCScriptFunction* NewFunction = Engine->GenerateTemplateFunction(NewInstance, Engine->scriptFunctions[NewInstance->beh.constructors[i]]);
							ScriptUpdateMap.Functions.Add(OldFunction, NewFunction);
						}
					}

					if (OldInstance->beh.destruct != 0)
					{
						asCScriptFunction* OldDestructor = Engine->scriptFunctions[OldInstance->beh.destruct];
						if (!OldDestructor->traits.GetTrait(asTRAIT_GENERIC_TEMPLATE_FUNCTION))
						{
							asCScriptFunction* NewDestructor = Engine->GenerateTemplateFunction(NewInstance, Engine->scriptFunctions[NewInstance->beh.destruct]);
							ScriptUpdateMap.Functions.Add(OldDestructor, NewDestructor);
						}
					}

					return NewInstance;
				};
			};

			// Generate new template instances
			for (auto Module : CompiledModules)
			{
				if (Module->bCompileError)
					continue;
				asCModule* ScriptModule = Module->ScriptModule;
				if (ScriptModule == nullptr)
					continue;
				if (ScriptModule->ReloadOldModule == nullptr)
					continue;

				for (int n = 0, Count = ScriptModule->ReloadOldModule->templateInstances.Num(); n < Count; ++n)
				{
					asCObjectType* OldInstance = ScriptModule->ReloadOldModule->templateInstances[n];
					FTemplateReplacementHelper::CreateReplacementTemplateType(
						Engine,
						ScriptUpdateMap,
						OldInstance,
						ScriptModule);
				}
			}

			// If we decided to do reference replacement on any modules that were previously compiled, do so
			for (auto Module : ModulesToUpdateReferences)
			{
				asCModule* ScriptModule = Module->ScriptModule;
				if (ScriptModule == nullptr)
					continue;

				ScriptModule->UpdateReferencesInReflectionDataOnly(ScriptUpdateMap);
				UpdateScriptReferencesInUnrealData(ScriptUpdateMap, Module);
			}

			if (bRecompiledAnyDependencies)
			{
				// Replace all the old pointers with the new pointers
				for (auto Module : CompiledModules)
				{
					if (Module->bCompileError)
						continue;
					asCModule* ScriptModule = Module->ScriptModule;
					if (ScriptModule == nullptr)
						continue;

					ScriptModule->UpdateReferencesInReflectionDataOnly(ScriptUpdateMap);
				}
			}
		}

		{
			FAngelscriptScopeTimer StageTimer(TEXT("script compilation class layouting"));

			// Now that we have properly stage1&stage2'd the modules, and all modules have references to the newly generated types,
			// we make sure anything we've actually recompiled is properly layouted
			for (auto Module : CompiledModules)
			{
				asCModule* ScriptModule = Module->ScriptModule;
				if (ScriptModule == nullptr)
					continue;
				if (Module->bLoadedPrecompiledCode)
					continue;
				if (Module->bCompileError)
					continue;

				int Result = asNOT_SUPPORTED;
				if (Result != asSUCCESS)
				{
					Module->bCompileError = true;
					bHadCompileErrors = true;
				}
			}

			// Now that class layouting is done, make sure all template types are layouted as well
			ScriptEngine->PartitionDeferredTemplateInstances(
				CollectFailedScriptModules());
			ScriptEngine->deferCalculatingTemplateSize = false;
			for (asCObjectType* tmpl : ScriptEngine->unvalidatedTemplateInstances)
				tmpl->CalculateTemplateSize();

			// Every freshly registered script global needs its final storage and
			// varAddressMap entry before either compiler publishes bytecode that
			// references it. Reference replacement is a hot-reload-only concern,
			// but allocation is also required by an initial source compile.
			for (auto Module : CompiledModules)
			{
				asCModule* ScriptModule = Module->ScriptModule;
				if (ScriptModule == nullptr)
					continue;
				if (Module->bLoadedPrecompiledCode)
					continue;
				if (Module->bCompileError)
					continue;

				Module->bCompileError = true;
				bHadCompileErrors = true;
			}

			if (ModulesToUpdateReferences.Num() != 0)
			{
				// Add the actual memory for the global variables to the replacement list
				for (const auto& GlobalPropertyElement : ScriptUpdateMap.GlobalProperties)
				{
					asCGlobalProperty* OldProperty = GlobalPropertyElement.Key;
					asCGlobalProperty* NewProperty = GlobalPropertyElement.Value;

					ScriptUpdateMap.GlobalVariablePointers.Add(
						OldProperty->GetAddressOfValue(),
						NewProperty->GetAddressOfValue()
					);
				}

				// Now that all classes are layouted (and global variables have been allocated),
				// we can update references in old modules. We do this before we layout the functions,
				// because that will initialize global variables and could call into old functions.
				for (auto Module : ModulesToUpdateReferences)
				{
					asCModule* ScriptModule = Module->ScriptModule;
					if (ScriptModule == nullptr)
						continue;

					ScriptModule->UpdateReferencesInScriptBytecode(ScriptUpdateMap);
				}
			}

			// Functions also need to be layouted
			for (auto Module : CompiledModules)
			{
				asCModule* ScriptModule = Module->ScriptModule;
				if (ScriptModule == nullptr)
					continue;
				if (Module->bLoadedPrecompiledCode)
					continue;
				if (Module->bCompileError)
					continue;

				int Result = asNOT_SUPPORTED;
				if (Result != asSUCCESS)
				{
					Module->bCompileError = true;
					bHadCompileErrors = true;
				}
			}

			for (auto Module : CompiledModules)
			{
				asCModule* ScriptModule = Module->ScriptModule;
				if (ScriptModule == nullptr)
					continue;
				if (Module->bLoadedPrecompiledCode)
					continue;

				AngelscriptEngineCompilationEvents_Private::BroadcastModuleEvent(
					EAngelscriptCompilationEventType::CompileModuleLayout,
					TEXT("Compile.ModuleLayout"),
					CompilationContext.GetRunId(),
					CompileType,
					CompilationContext.GetCachePolicy(),
					Module,
					!Module->bCompileError);
			}
		}

		// It should be visible which modules are compiling during a hotreload
		if (CompileType != ECompileType::Initial && bIsInitialCompileFinished)
		{
			for (auto Module : CompiledModules)
			{
				asCModule* ScriptModule = Module->ScriptModule;
				if (ScriptModule == nullptr)
					continue;
				if (ScriptModule->ReloadState == asCModule::EReloadState::RecompiledWithStructuralChanges)
				{
					UE_LOG(Angelscript, Log, TEXT("Compiling (structural): %s"), *Module->ModuleName);
				}
				else
				{
					UE_LOG(Angelscript, Log, TEXT("Compiling (code only): %s"), *Module->ModuleName);
				}
			}
		}

		{
			FAngelscriptScopeTimer StageTimer(TEXT("script compilation stage3"));

			for (auto Module : CompiledModules)
			{
				// Update progress indicator
				if (--ProgressUpdateCounter <= 0 && ProgressUpdatesDone < 10)
				{
					SlowTask.EnterProgressFrame(0.025f);
					ProgressUpdateCounter = FMath::Max(CompiledModules.Num() / 10, 10);
					ProgressUpdatesDone += 1;
				}

				const bool bJitAvailable = ScriptEngine != nullptr && ScriptEngine->GetJITCompiler() != nullptr;

				// Perform stage 3 of compilation
				CompileModule_Code_Stage3(CompileType, Module);

				AngelscriptEngineCompilationEvents_Private::BroadcastModuleEvent(
					EAngelscriptCompilationEventType::CompileModuleCompileCode,
					TEXT("Compile.ModuleCompileCode"),
					CompilationContext.GetRunId(),
					CompileType,
					CompilationContext.GetCachePolicy(),
					Module,
					!Module->bCompileError,
					bJitAvailable,
					bJitAvailable && !Module->bCompileError && !Module->bLoadedPrecompiledCode);

				// Cancel out on a compile error if we're
				// doing a hot-reload compile.
				if (Module->bCompileError)
					bHadCompileErrors = true;
			}
		}

		{
			FAngelscriptScopeTimer StageTimer(TEXT("script compilation stage4"));

			// Validate all template instances we've created
			ScriptEngine->PartitionDeferredTemplateInstances(
				CollectFailedScriptModules());
			ScriptEngine->deferValidationOfTemplateTypes = false;

			if (!bHadCompileErrors)
			{
				for (auto Module : CompiledModules)
				{
					// Update progress indicator
					if (--ProgressUpdateCounter <= 0 && ProgressUpdatesDone < 10)
					{
						SlowTask.EnterProgressFrame(0.025f);
						ProgressUpdateCounter = FMath::Max(CompiledModules.Num() / 10, 10);
						ProgressUpdatesDone += 1;
					}

					// Perform stage 4 of compilation
					CompileModule_Globals_Stage4(CompileType, Module);

					AngelscriptEngineCompilationEvents_Private::BroadcastModuleEvent(
						EAngelscriptCompilationEventType::CompileModuleGlobals,
						TEXT("Compile.ModuleGlobals"),
						CompilationContext.GetRunId(),
						CompileType,
						CompilationContext.GetCachePolicy(),
						Module,
						!Module->bCompileError);

					// Cancel out on a compile error if we're
					// doing a hot-reload compile.
					if (Module->bCompileError)
						bHadCompileErrors = true;
				}
			}
		}
	}
}

void FAngelscriptEngine::CompileModules_RunClassGeneration(FCompileModulesSession& Session)
{
	const ECompileType CompileType = Session.CompileType;
	const auto& CompileOptions = Session.CompileOptions;
	auto& CompilationContext = Session.CompilationContext;
	auto& SlowTask = Session.SlowTask;
	asCScriptEngine* ScriptEngine = Session.ScriptEngine;
	const bool bStaticJITGeneration = Session.bStaticJITGeneration;
	auto& CompiledModules = Session.CompiledModules;
	auto& DiscardedModules = Session.DiscardedModules;
	auto& ReloadObjectState = Session.ReloadObjectState;
	bool& bObjectStateCanRestore = Session.bObjectStateCanRestore;
	bool& bWasFullyHandled = Session.bWasFullyHandled;
	bool& bHadCompileErrors = Session.bHadCompileErrors;
	bool& bShouldSwapInModules = Session.bShouldSwapInModules;
	bool& bFullReloadRequired = Session.bFullReloadRequired;
	auto CollectFailedScriptModules = [&Session]() { return Session.CollectFailedScriptModules(); };

	if (bShouldSwapInModules)
	{
		// Keep this timer outside (and declared before) ClassGenerator so its
		// destructor is included. The inner setup/reload timers intentionally do
		// not cover destruction of the analyzed descriptor graph, which made a
		// long post-reload/pre-cache gap otherwise invisible in test engines.
		FAngelscriptScopeTimer ClassGeneratorLifecycleTimer(
			TEXT("class generator lifecycle"));
		FAngelscriptClassGenerator ClassGenerator;

		// Run the delegate that the game might hook to provide more errors/warnings
		AngelscriptEngineCompilationEvents_Private::BroadcastCompileEvent(
			EAngelscriptCompilationEventType::CompileClassGenerationHandoff,
			TEXT("Compile.ClassGenerationHandoff"),
			CompilationContext.GetRunId(),
			CompileType,
			CompilationContext.GetCachePolicy(),
			CompiledModules);
		if (!bStaticJITGeneration)
		{
			GetPreGenerateClasses().Broadcast(CompiledModules);
		}

		for (auto Module : CompiledModules)
		{
			if (Module->ScriptModule != nullptr)
			{
				// Generate classes for the module based on the preprocessed data and the compiled angelscript data
				ClassGenerator.AddModule(Module);
			}
		}

		// Update progress indicator
		SlowTask.EnterProgressFrame(0.5f, FText::FromString(TEXT("Class Generator Setup")));

		// Generation Engines perform semantic descriptor analysis only. Ordinary
		// Engines retain the established reload planning/materialization path.
		const bool bDescriptorAnalysisSucceeded = bStaticJITGeneration
			? ClassGenerator.SetupForStaticJITGeneration()
			: true;
		auto ReloadReq = bStaticJITGeneration
			? FAngelscriptClassGenerator::EReloadRequirement::SoftReload
			: ClassGenerator.Setup();

		bool bVerifiedProperties = true;
		if (GIsEditor || bScriptDevelopmentMode)
		{
			// Verify Unreal properties
			bVerifiedProperties = VerifyPropertySpecifiers(CompiledModules);
		}

		if (!bDescriptorAnalysisSucceeded || !bVerifiedProperties)
		{
			bShouldSwapInModules = false;
			bHadCompileErrors = true;
		}
		else
		{
			// Emit diagnostics before we go into potentially very slow unreal reload
			EmitDiagnostics();

			// Update progress indicator
			SlowTask.EnterProgressFrame(1.5f, FText::FromString(
				bStaticJITGeneration
					? TEXT("StaticJIT Descriptor Freeze")
					: TEXT("Class Generation")));

			const auto PreviousActiveModules = ActiveModules;
			const auto PreviousModuleIndex = ModulesByScriptModule;
#if AS_CAN_HOTRELOAD
			const auto PreviousClasses = ActiveClassesByName;
			const auto PreviousDelegates = ActiveDelegatesByName;
			const auto PreviousEnums = ActiveEnumsByName;
#endif
			auto RestoreFailedReload = [&]()
			{
				for (const auto& Module : CompiledModules)
				{
					if (Module->bCompileError || Module->bModuleSwapInError)
					{
						FString RestoreError;
						if (ReloadObjectState && ReloadObjectState->RestorePublicationState(RestoreError)
							&& ReloadObjectState->RestoreReflectionState(RestoreError))
							bObjectStateCanRestore = true;
						else if (ReloadObjectState)
							ScriptCompileError(Module, 1, RestoreError);
						ActiveModules = PreviousActiveModules;
						ModulesByScriptModule = PreviousModuleIndex;
#if AS_CAN_HOTRELOAD
						ActiveClassesByName = PreviousClasses;
						ActiveDelegatesByName = PreviousDelegates;
						ActiveEnumsByName = PreviousEnums;
#endif
						DiscardedModules.Reset();
						bShouldSwapInModules = false;
						bHadCompileErrors = true;
						return;
					}
				}
			};
			auto PublishReload = [&]()
			{
				bObjectStateCanRestore = false;
				SwapInModules(CompiledModules, DiscardedModules);
			};
			auto ApplySoftReload = [&]()
			{
				ClassGenerator.PerformSoftReload(PublishReload);
				RestoreFailedReload();
			};
			auto ApplyFullReload = [&]()
			{
				if (bRuntimeContext && CompileType != ECompileType::Initial)
					ClassGenerator.PerformFullReload(PublishReload);
				else
				{
					PublishReload();
					ClassGenerator.PerformFullReload();
				}
				RestoreFailedReload();
			};

			if (bStaticJITGeneration)
			{
				// Keep compiled AngelScript modules alive in this temporary Engine,
				// but do not create/link/finalize any script reflection UObject.
				bObjectStateCanRestore = false;
				SwapInModules(CompiledModules, DiscardedModules);
			}
			else switch (ReloadReq)
			{
				case FAngelscriptClassGenerator::EReloadRequirement::SoftReload:
					ApplySoftReload();
					break;
				case FAngelscriptClassGenerator::EReloadRequirement::FullReloadSuggested:
					if (CompileType == ECompileType::SoftReloadOnly)
					{
						if (CompileOptions.bRejectStructuralChanges)
						{
							const FString Msg =
								TEXT("Packaged Runtime reload rejected a structural UPROPERTY/UFUNCTION change. ")
								TEXT("Keeping the last good AngelScript module active until restart.");
							UE_LOG(Angelscript, Warning, TEXT("%s"), *Msg);
							for (const TSharedRef<FAngelscriptModuleDesc>& Module :
								CompiledModules)
							{
								if (ClassGenerator.WantsFullReload(Module))
								{
									TArray<int32> Lines;
									ClassGenerator.GetFullReloadLines(Module, Lines);
									for (const int32 ReloadLine : Lines)
									{
										ScriptCompileError(
											Module, ReloadLine, Msg, false);
									}
								}
							}
							bShouldSwapInModules = false;
							bFullReloadRequired = true;
							break;
						}
#if WITH_EDITOR
						FString Msg =
							TEXT("Performing a Soft Reload during PIE. New UPROPERTY()s and UFUNCTION()s won't show up")
								TEXT(" until full reload. A Full Reload will be queued for after PIE ends.");
						UE_LOG(Angelscript, Warning, TEXT("%s"), *Msg);

						for (auto Module : CompiledModules)
						{
							if (ClassGenerator.WantsFullReload(Module))
							{
								TArray<int32> Lines;
								ClassGenerator.GetFullReloadLines(Module, Lines);
								for (int32 ReloadLine : Lines)
									ScriptCompileError(Module, ReloadLine, Msg, false);
							}
						}
#endif
						bWasFullyHandled = false;
						ApplySoftReload();
					}
					else
					{
						ApplyFullReload();
					}
					break;
				case FAngelscriptClassGenerator::EReloadRequirement::FullReloadRequired:
					if (CompileType == ECompileType::SoftReloadOnly)
					{
						FString Msg =
							TEXT("Full Reload is required due to UPROPERTY() or UFUNCTION() changes, but cannot")
								TEXT(" perform a full reload right now. Keeping old angelscript code active.");
						UE_LOG(Angelscript, Error, TEXT("%s"), *Msg);

						for (auto Module : CompiledModules)
						{
							if (ClassGenerator.NeedsFullReload(Module))
							{
								TArray<int32> Lines;
								ClassGenerator.GetFullReloadLines(Module, Lines);
								for (int32 ReloadLine : Lines)
									ScriptCompileError(Module, ReloadLine, Msg, true);
							}
						}
						bShouldSwapInModules = false;
						bFullReloadRequired = true;
					}
					else
					{
						ApplyFullReload();
					}
					break;
				case FAngelscriptClassGenerator::EReloadRequirement::Error:
					UE_LOG(Angelscript, Error,
						TEXT("An error was encountered during angelscript hot reload. Keeping old angelscript code "
							 "active."));
					bShouldSwapInModules = false;
					bHadCompileErrors = true;
					break;
			}
		}
	}

	if (DiscardedModules.Num() > 0)
	{
		TArray<asCDefinitions*> RetiredSets;
		for (const TSharedRef<FAngelscriptModuleDesc>& OldModule : DiscardedModules)
		{
			if (asCDefinitions* Set =
				AngelscriptEngineBuilderJoin_Private::ScriptSetFromHost(*OldModule))
			{
				RetiredSets.AddUnique(Set);
			}
		}
		if (RetiredSets.Num() > 0)
		{
			ScriptEngine->RetireDefinitionSets(RetiredSets);
		}
	}
}

void FAngelscriptEngine::CompileModules_CommitOrRollback(FCompileModulesSession& Session)
{
	const ECompileType CompileType = Session.CompileType;
	const auto& CompileOptions = Session.CompileOptions;
	const bool bStaticJITGeneration = Session.bStaticJITGeneration;
	const bool bCompiledThroughBuilder = Session.bCompiledThroughBuilder;
	auto& CompiledModules = Session.CompiledModules;
	auto& DiscardedModules = Session.DiscardedModules;
	auto& ModulesToUpdateReferences = Session.ModulesToUpdateReferences;
	auto& ScriptUpdateMap = Session.ScriptUpdateMap;
	auto& SuppressedActiveModules = Session.SuppressedActiveModules;
	auto& ValidatedCompileFunctionIdentities = Session.ValidatedCompileFunctionIdentities;
	auto& ValidatedCompileFunctionReferenceSets = Session.ValidatedCompileFunctionReferenceSets;
	bool& bHadCompileErrors = Session.bHadCompileErrors;
	bool& bShouldSwapInModules = Session.bShouldSwapInModules;

#if AS_CAN_GENERATE_JIT
	if (bStaticJITGeneration && !bHadCompileErrors && bShouldSwapInModules)
	{
		TMap<FString, TSharedRef<FAngelscriptModuleDesc>> CandidateByName;
		for (const TSharedRef<FAngelscriptModuleDesc>& Active :
			GetActiveModules())
		{
			CandidateByName.Add(Active->ModuleName, Active);
		}
		TArray<TSharedRef<FAngelscriptModuleDesc>> CaptureModules;
		CandidateByName.GenerateValueArray(CaptureModules);
		CaptureModules.Sort([](
			const TSharedRef<FAngelscriptModuleDesc>& Left,
			const TSharedRef<FAngelscriptModuleDesc>& Right)
		{
			return FAngelscriptArtifactCanonicalWriter::
				CompareCanonicalUtf8Strings(
					Left->ModuleName, Right->ModuleName) < 0;
		});

		FString SnapshotError;
		if (!BuildAngelscriptStaticJITGenerationSnapshot(
			*this,
			CaptureModules,
			FAngelscriptArtifactProfileKey{},
			StaticJITGenerationSnapshot,
			&SnapshotError))
		{
			bShouldSwapInModules = false;
			bHadCompileErrors = true;
			UE_LOG(Angelscript, Error,
				TEXT("[StaticJITGeneration] Snapshot freeze failed: %s"),
				*SnapshotError);
		}
		else
		{
			UE_LOG(Angelscript, Display,
				TEXT("[StaticJITGeneration] Frozen Modules=%d Functions=%d Types=%d Globals=%d Descriptors=%d"),
				StaticJITGenerationSnapshot->Modules.Num(),
				StaticJITGenerationSnapshot->Functions.Num(),
				StaticJITGenerationSnapshot->Types.Num(),
				StaticJITGenerationSnapshot->Globals.Num(),
				StaticJITGenerationSnapshot->Descriptors.Num());
		}
	}
#endif

	if (bShouldSwapInModules)
	{
		// Actually delete old modules
		{
			FAngelscriptScopeTimer PostTimer(TEXT("old module cleanup"));
			for (auto OldModule : DiscardedModules)
			{
				if (OldModule->ScriptModule != nullptr)
				{
					// Discard it from the engine as well
					OldModule->ScriptModule->Discard();
					OldModule->ScriptModule = nullptr;
				}
			}

			Engine->DeleteDiscardedModules();
		}
		
		// Remove all old template instances we are no longer using
		for (auto TemplateElem : ScriptUpdateMap.TemplateInstances)
		{
			// Key contains the old instance, which we discard
			Engine->DiscardTemplateInstance(TemplateElem.Key);
			// We've held a reference to the old instance just in case, which we drop now
			TemplateElem.Key->ReleaseInternal();
		}

		{
			FAngelscriptScopeTimer PostTimer(TEXT("update module cache"));
			for (auto Module : CompiledModules)
			{
				// Update the cache of script module to module desc
				if (Module->ScriptModule != nullptr)
				{
					ModulesByScriptModule.Add(Module->ScriptModule, Module);
				}

				// If the module has received any synthetic errors from the class generator,
				// make sure it gets recompiled until those go away
				if (Module->bModuleSwapInError)
				{
					for (auto& Section : Module->Code)
						PreviouslyFailedReloadFiles.Add(FFilenamePair{ Section.AbsoluteFilename, Section.RelativeFilename, Section.VirtualPath });
				}
			}
		}

		// Publish one immutable current-Engine StableFunctionKey route snapshot
		// only after the accepted modules and reverse module index agree.
		TArray<asIScriptModule*> RebuiltRouteModules;
		RebuiltRouteModules.Reserve(CompiledModules.Num());
		for (const TSharedRef<FAngelscriptModuleDesc>& Module : CompiledModules)
		{
			if (Module->ScriptModule != nullptr)
			{
				RebuiltRouteModules.AddUnique(Module->ScriptModule);
			}
		}
		TArray<asIScriptModule*> ArtifactInvalidatedRouteModules;
		ArtifactInvalidatedRouteModules.Reserve(
			ModulesToUpdateReferences.Num());
		for (const TSharedRef<FAngelscriptModuleDesc>& Module
			: ModulesToUpdateReferences)
		{
			if (Module->ScriptModule != nullptr)
			{
				ArtifactInvalidatedRouteModules.AddUnique(
					Module->ScriptModule);
			}
		}
		if (!bStaticJITGeneration)
		{
			RebuildFunctionRouteSnapshot(
				TConstArrayView<FAngelscriptFunctionRoute>(),
				ValidatedCompileFunctionIdentities,
				RebuiltRouteModules,
				ArtifactInvalidatedRouteModules,
				ValidatedCompileFunctionReferenceSets);
		}

		if (CompileType != ECompileType::Initial)
		{
			LastHotReloadCompiledModuleNames.Reset(CompiledModules.Num());
			for (const TSharedRef<FAngelscriptModuleDesc>& Module : CompiledModules)
			{
				LastHotReloadCompiledModuleNames.Add(Module->ModuleName);
			}
			LastHotReloadCompiledModuleNames.Sort();
		}
		if (!bRuntimeContext && !bStaticJITGeneration && bCompiledThroughBuilder)
		{
			UpdateModuleDependencyIndex(CompiledModules, CompileOptions.RemovedModuleNames.Array());
		}
	}
	else
	{
		// Any existing modules that we replaced references in,
		// well, we need to replace the references back again to the old ones, yay!
		if (ModulesToUpdateReferences.Num() != 0)
		{
			FAngelscriptScopeTimer PostTimer(TEXT("undo script reference update"));

			asModuleReferenceUpdateMap ReverseUpdateMap;
			ScriptUpdateMap.BuildReverseMap(OUT ReverseUpdateMap);

			for (auto Module : ModulesToUpdateReferences)
			{
				asCModule* ScriptModule = Module->ScriptModule;
				if (ScriptModule == nullptr)
					continue;

				ScriptModule->UpdateReferencesInReflectionDataOnly(ReverseUpdateMap);
				UpdateScriptReferencesInUnrealData(ReverseUpdateMap, Module);
				ScriptModule->UpdateReferencesInScriptBytecode(ReverseUpdateMap);
			}
		}

		// Remove all new template instances we won't actually be using
		for (auto TemplateElem : ScriptUpdateMap.TemplateInstances)
		{
			// Value contains the new instance, which we discard
			Engine->DiscardTemplateInstance(TemplateElem.Value);
			// We previously held a reference to the old instance (in Key), to make sure
			// it didn't get deleted. We drop that reference now, it's been replaced back into the old modules.
			TemplateElem.Key->ReleaseInternal();
		}

		// Discard script modules for stuff we haven't decided to swap in
		for (auto Module : CompiledModules)
		{
			if (Module->ScriptModule != nullptr)
			{
				auto* OldScriptModule = (asCModule*)Module->ScriptModule;
				OldScriptModule->RemoveTypesAndGlobalsFromEngineAvailability();
				OldScriptModule->InternalReset();
				OldScriptModule->Discard();

				Module->ScriptModule = nullptr;
			}
		}

		// Candidate reset must finish before the previous generation is made
		// visible again, otherwise old and new declarations can coexist in the
		// Engine lookup tables during rollback.
		for (asCModule* OldScriptModule : SuppressedActiveModules)
		{
			if (OldScriptModule != nullptr)
				OldScriptModule->RestoreTypesAndGlobalsToEngineAvailability();
		}
	}
}

ECompileResult FAngelscriptEngine::CompileModules_Finalize(
	FCompileModulesSession& Session,
	TArray<TSharedRef<FAngelscriptModuleDesc>>& OutCompiledModules)
{
	const ECompileType CompileType = Session.CompileType;
	const auto& InModules = Session.InModules;
	auto& CompilationContext = Session.CompilationContext;
	asCScriptEngine* ScriptEngine = Session.ScriptEngine;
	const bool bStaticJITGeneration = Session.bStaticJITGeneration;
	auto& ReloadObjectState = Session.ReloadObjectState;
	bool& bObjectStateCanRestore = Session.bObjectStateCanRestore;
	auto& SavedPublishedScriptSets = Session.SavedPublishedScriptSets;
	bool& bSdkReplacement = Session.bSdkReplacement;
	auto& CompiledModules = Session.CompiledModules;
	const bool bWasFullyHandled = Session.bWasFullyHandled;
	const bool bHadCompileErrors = Session.bHadCompileErrors;
	const bool bShouldSwapInModules = Session.bShouldSwapInModules;
	const bool bFullReloadRequired = Session.bFullReloadRequired;

	// Retire failed-only deferred template instances after candidate rollback.
	// Successful/shared instances have already been drained by Stage 4.
	ScriptEngine->EndTemplateInstanceBuildTracking();

	// If we have any new diagnostics, emit them again
	if (bDiagnosticsDirty)
		EmitDiagnostics();

	// Reset reload state on all modules
	for (int i = 0, Count = Engine->scriptModules.GetLength(); i < Count; ++i)
	{
		asCModule* ScriptModule = Engine->scriptModules[i];
		if (ScriptModule == nullptr)
			continue;

		ScriptModule->ReloadState = asCModule::EReloadState::None;
		ScriptModule->ReloadOldModule = nullptr;
		ScriptModule->ReloadNewModule = nullptr;
	}

	ECompileResult Result = ECompileResult::FullyHandled;
	if (!bShouldSwapInModules || bHadCompileErrors)
		Result = bFullReloadRequired ? ECompileResult::ErrorNeedFullReload : ECompileResult::Error;
	else if (!bWasFullyHandled)
		Result = ECompileResult::PartiallyHandled;

	if (bShouldSwapInModules && !bHadCompileErrors
		&& !bStaticJITGeneration)
	{
		FAngelscriptCompilationDelegate& PostCompileDelegate = GetPostCompile();
		if (PostCompileDelegate.IsBound())
			PostCompileDelegate.Broadcast();

	}

	if (CompileType != ECompileType::Initial
		&& Result != ECompileResult::FullyHandled)
	{
		TArray<FFilenamePair> AllCompiledFiles;
		for (auto Module : CompiledModules)
		{
			for (auto& Section : Module->Code)
				AllCompiledFiles.Add(FFilenamePair{ Section.AbsoluteFilename, Section.RelativeFilename, Section.VirtualPath });
		}

		if (Result == ECompileResult::ErrorNeedFullReload)
		{
			// An error was caused because we need a full reload, so queue that up
			for (const auto& RepeatFile : AllCompiledFiles)
				QueuedFullReloadFiles.Add(RepeatFile);

			PreviouslyFailedReloadFiles.Append(AllCompiledFiles);
		}
		else if (Result == ECompileResult::Error)
		{
			// Store failed files so we retry them next reload automatically
			PreviouslyFailedReloadFiles.Append(AllCompiledFiles);
		}
		else if (Result == ECompileResult::PartiallyHandled)
		{
			// If the compilation wasn't fully handled, queue up the files we soft reloaded
			// for a full reload later when it is possible.
			for (const auto& RepeatFile : AllCompiledFiles)
				QueuedFullReloadFiles.Add(RepeatFile);
		}
	}

	if(bSdkReplacement)
	{
		// A partial reload already activates compatible UE code and only defers
		// reflected additions. Keep the SDK on that same accepted generation.
		if (Result == ECompileResult::FullyHandled || Result == ECompileResult::PartiallyHandled)
		{
			// Snapshot value destruction still needs the retained previous SDK views.
			ReloadObjectState.Reset();
			ScriptEngine->CommitDefinitionReplacement();
		}
		else
		{
			PendingDependencyRequirements.Reset();
			AngelscriptEngineBuilderJoin_Private::RestorePublishedScriptSets(
				ScriptEngine, MoveTemp(SavedPublishedScriptSets));
			FString RestoreError;
			if (!ScriptEngine->RollbackDefinitionReplacement(&RestoreError))
				for (const auto& Module : InModules) ScriptCompileError(Module, 1, RestoreError);
			// Candidate cleanup may itself write existing object fields. Restore last.
			if (ReloadObjectState && bObjectStateCanRestore && !ReloadObjectState->RestoreUnreconstructedObjects(RestoreError))
				for (const auto& Module : InModules) ScriptCompileError(Module, 1, RestoreError);
			for (const TPair<FName, TSharedRef<FAngelscriptModuleDesc>>& ActivePair : ActiveModules)
			{
				if (asCModule* ActiveScriptMod = static_cast<asCModule*>(ActivePair.Value->ScriptModule))
				{
					ActiveScriptMod->SetName(TCHAR_TO_ANSI(*ActivePair.Value->ModuleName));
				}
			}
			ReloadObjectState.Reset();
		}
		bSdkReplacement=false;
	}

	CompilationContext.CaptureCompiledModules(CompiledModules);
	CompilationContext.SetResult(Result);
	OutCompiledModules = MoveTemp(CompiledModules);

	if (!bStaticJITGeneration
		&& FAngelscriptCompilationEvents::HasListeners())
	{
		FAngelscriptCompilationEvent EndEvent;
		EndEvent.Type = EAngelscriptCompilationEventType::CompileEnd;
		EndEvent.Phase = TEXT("Compile.End");
		CompilationContext.PopulateResult(EndEvent);
		CompilationContext.PopulateInputSummary(EndEvent);
		AngelscriptEngineCompilationEvents_Private::AddDiagnosticSummary(EndEvent, Diagnostics);

		FAngelscriptCompilationEvents::Broadcast(EndEvent);
	}

	return Result;
}

ECompileResult FAngelscriptEngine::CompileModules(
	ECompileType CompileType,
	const TArray<TSharedRef<struct FAngelscriptModuleDesc>>& InModules,
	TArray<TSharedRef<FAngelscriptModuleDesc>>& OutCompiledModules,
	FAngelscriptCompileOptions CompileOptions)
{
	AS_PERF_SCOPE_COMPILE_MODULES();
	LLM_SCOPE_BYTAG(Angelscript);
	const bool bStaticJITGeneration = RuntimeConfig.Purpose == EAngelscriptEnginePurpose::StaticJITGeneration;
#if AS_CAN_GENERATE_JIT
	if (bStaticJITGeneration)
	{
		++StaticJITGenerationCompilePassCount;
	}
#endif
	if (CompileOptions.IsForcedClean())
	{
		for (const TSharedRef<FAngelscriptModuleDesc>& Module : InModules)
		{
			Module->bLoadedPrecompiledCode = false;
			Module->bLoadedIncrementalCache = false;
		}
	}

	FAngelscriptCompilationContext CompilationContext(CompileType, CompileOptions, InModules);
	if (!bStaticJITGeneration && FAngelscriptCompilationEvents::HasListeners())
	{
		FAngelscriptCompilationEvent BeginEvent;
		BeginEvent.Type = EAngelscriptCompilationEventType::CompileBegin;
		BeginEvent.Phase = TEXT("Compile.Begin");
		BeginEvent.CompilationRunId = CompilationContext.GetRunId();
		BeginEvent.CompileType = CompilationContext.GetCompileType();
		CompilationContext.PopulateInputSummary(BeginEvent);
		FAngelscriptCompilationEvents::Broadcast(BeginEvent);
	}

	// We allocate from the memstack in the script compiler, so use a MemMark to deallocate everything at the end
	FMemMark MemoryMark(FMemStack::Get());

	if (!bStaticJITGeneration)
	{
		FAngelscriptCompilationDelegate& PreCompileDelegate = GetPreCompile();
		if (PreCompileDelegate.IsBound())
		{
			PreCompileDelegate.Broadcast();
		}
	}

	// Create progress indicator
	FScopedSlowTask SlowTask(3.f, FText::FromString(TEXT("Script Module Compilation")));
	if (CompileType == ECompileType::FullReload && bIsInitialCompileFinished)
	{
		SlowTask.MakeDialogDelayed(0.5f);
	}

	FCompileModulesSession Session{
		CompileType,
		InModules,
		CompileOptions,
		CompilationContext,
		SlowTask,
		static_cast<asCScriptEngine*>(Engine),
		bStaticJITGeneration,
		(GAngelscriptRecompileAvoidance != 0) && bIsInitialCompileFinished
	};

	if (CompileType != ECompileType::Initial)
	{
		Session.SavedPublishedScriptSets = AngelscriptEngineBuilderJoin_Private::SnapshotPublishedScriptSets(Session.ScriptEngine);
		FString ReplacementError;
		if (!Session.ScriptEngine->BeginDefinitionReplacement(ReplacementError))
		{
			for (const auto& Module : InModules)
			{
				ScriptCompileError(Module, 1, ReplacementError);
			}
			return ECompileResult::Error;
		}
		Session.bSdkReplacement = true;
	}

	ON_SCOPE_EXIT
	{
		if (Session.bSdkReplacement)
		{
			PendingDependencyRequirements.Reset();
			AngelscriptEngineBuilderJoin_Private::RestorePublishedScriptSets(
				Session.ScriptEngine, MoveTemp(Session.SavedPublishedScriptSets));
			FString RestoreError;
			if (!Session.ScriptEngine->RollbackDefinitionReplacement(&RestoreError))
			{
				for (const auto& Module : InModules)
				{
					ScriptCompileError(Module, 1, RestoreError);
				}
			}
			if (Session.ReloadObjectState && Session.bObjectStateCanRestore
				&& !Session.ReloadObjectState->RestoreUnreconstructedObjects(RestoreError))
			{
				for (const auto& Module : InModules)
				{
					ScriptCompileError(Module, 1, RestoreError);
				}
			}
			for (const TPair<FName, TSharedRef<FAngelscriptModuleDesc>>& ActivePair : ActiveModules)
			{
				if (asCModule* ActiveScriptMod = static_cast<asCModule*>(ActivePair.Value->ScriptModule))
				{
					ActiveScriptMod->SetName(TCHAR_TO_ANSI(*ActivePair.Value->ModuleName));
				}
			}
			Session.ReloadObjectState.Reset();
		}
	};

	if (Session.bSdkReplacement && !bStaticJITGeneration)
	{
		FString SnapshotError;
		Session.ReloadObjectState = FAngelscriptReloadObjectState::Capture(Engine, SnapshotError);
		if (!Session.ReloadObjectState)
		{
			for (const auto& Module : InModules)
			{
				ScriptCompileError(Module, 1, SnapshotError);
			}
			return ECompileResult::Error;
		}
	}

	Session.ScriptEngine->BeginTemplateInstanceBuildTracking();
	Session.ScriptEngine->deferValidationOfTemplateTypes = true;
	Session.ScriptEngine->deferCalculatingTemplateSize = true;
	Session.ScriptEngine->RequestBuild();
	Session.ScriptEngine->PrepareEngine();

	// Phase 1: Single-pass builder compilation (preferred path)
	CompileModules_RunSinglePassBuilder(Session);

	// Phase 2: Legacy stage compilation fallback (when builder path was not used)
	if (!Session.bCompiledThroughBuilder)
	{
		CompileModules_RunLegacyStages(Session);
	}

	Session.ScriptEngine->BuildCompleted();
	bIgnoreCompileErrorDiagnostics = false;

	// Decide whether to swap in the new modules or not
	if (Session.bHadCompileErrors)
	{
		UE_LOG(Angelscript, Error, TEXT("Hot reload failed due to script compile errors. Keeping all old script code."));
		Session.bShouldSwapInModules = false;
	}

#if WITH_EDITOR
	CheckUsageRestrictions(Session.CompiledModules);
#endif

	// Phase 3: Class generation, property verification, and reload planning
	if (Session.bShouldSwapInModules)
	{
		CompileModules_RunClassGeneration(Session);
	}

	// Phase 4: StaticJIT snapshot freeze, commit accepted modules, or roll back failed compilation
	CompileModules_CommitOrRollback(Session);

	// Phase 5: Emit diagnostics, reset reload state, finalize SDK replacement, and broadcast CompileEnd
	return CompileModules_Finalize(Session, OutCompiledModules);
}

void FAngelscriptEngine::UpdateScriptReferencesInUnrealData(struct asModuleReferenceUpdateMap& UpdateMap, TSharedRef<FAngelscriptModuleDesc> Module)
{
	auto UpdateTypeUsage = [&](FAngelscriptTypeUsage& Type)
	{
		if (Type.ScriptClass != nullptr)
		{
			auto* NewTypeInfo = UpdateMap.Types.FindRef((asCTypeInfo*)Type.ScriptClass);
			if (NewTypeInfo != nullptr)
				Type.ScriptClass = NewTypeInfo;
		}
	};

	auto UpdateFunctionDesc = [&](FAngelscriptFunctionDesc& Function)
	{
		UpdateTypeUsage(Function.ReturnType);

		for (auto& Argument : Function.Arguments)
		{
			UpdateTypeUsage(Argument.Type);
		}
	};

	auto UpdateUnrealFunction = [&](UASFunction* Function)
	{
		UpdateTypeUsage(Function->ReturnArgument.Type);
		for (auto& Argument : Function->Arguments)
			UpdateTypeUsage(Argument.Type);
		for (auto& Argument : Function->DestroyArguments)
			UpdateTypeUsage(Argument.Type);
	};

	for (auto Class : Module->Classes)
	{
		for (auto Property : Class->Properties)
		{
			UpdateTypeUsage(Property->PropertyType);
		}

		for (auto Method : Class->Methods)
		{
			UpdateFunctionDesc(*Method);
			if (Method->Function != nullptr)
				UpdateUnrealFunction((UASFunction*)Method->Function);
		}
	}

	for (auto Delegate : Module->Delegates)
	{
		UpdateFunctionDesc(*Delegate->Signature);
	}
}

void FAngelscriptEngine::CompileModule_Types_Stage1(
	ECompileType CompileType,
	TSharedRef<struct FAngelscriptModuleDesc> Module,
	const TArray<TSharedRef<struct FAngelscriptModuleDesc>>& ImportedModules,
	const FAngelscriptCompileOptions& CompileOptions)
{
	// The reconstruction pipeline takes frozen Builder inputs. The legacy
	// module compiler has no creation path or configuration reactivation.
	Module->bCompileError = true;
	ScriptCompileError(Module, 1, TEXT("Legacy module compilation is unavailable; use frozen Builder inputs."));
}

void FAngelscriptEngine::CompileModule_Functions_Stage2(ECompileType CompileType, TSharedRef<struct FAngelscriptModuleDesc> Module)
{
	auto* ScriptModule = (asCModule*)Module->ScriptModule;
	if (Module->bCompileError)
		return;
	if (ScriptModule == nullptr)
		return;

	Module->bCompileError = true;
}

void FAngelscriptEngine::CompileModule_Code_Stage3(ECompileType CompileType, TSharedRef<struct FAngelscriptModuleDesc> Module)
{
	auto* ScriptModule = (asCModule*)Module->ScriptModule;
	if (ScriptModule == nullptr)
		return;
	if (Module->bCompileError)
	{
		// Stage 2 owns declaration-shell construction. A rejected candidate must
		// retain those shells only until the batch transaction rolls them back;
		// it must not layout, seal, emit bytecode, or reach JIT. Release the
		// Builder here so the failed CompileCode milestone observes deterministic
		// Parser/Sema/AST ownership cleanup instead of deferring it to module GC.
		if (ScriptModule->builder != nullptr)
		{
			asDELETE(ScriptModule->builder, asCBuilder);
			ScriptModule->builder = nullptr;
		}
		return;
	}

	Module->bCompileError = true;
	if (ScriptModule->builder != nullptr)
	{
		asDELETE(ScriptModule->builder, asCBuilder);
		ScriptModule->builder = nullptr;
	}
}

void FAngelscriptEngine::CompileModule_Globals_Stage4(ECompileType CompileType, TSharedRef<struct FAngelscriptModuleDesc> Module)
{
	auto* ScriptModule = (asCModule*)Module->ScriptModule;
	if (ScriptModule == nullptr)
		return;

	check(!Module->bCompileError);
	ScriptModule->ResetGlobalVars(0);

#if WITH_AS_COVERAGE
	if (FAngelscriptCodeCoverage* CodeCoverage = FAngelscriptCodeCoverageExtension::GetForEngine(*this))
	{
		CodeCoverage->MapExecutableLines(*Module);
	}
#endif
}


#if WITH_EDITOR
void FAngelscriptEngine::CheckUsageRestrictions(const TArray<TSharedRef<struct FAngelscriptModuleDesc>>& Modules)
{
	// Figure out which modules have restrictions
	// We do this for both modules that are compiling right now, and modules that were previously compiled
	TMap<asCModule*, TSharedRef<FAngelscriptModuleDesc>> ModulesWithRestrictions;
	for (auto Module : Modules)
	{
		auto* ScriptModule = (asCModule*)Module->ScriptModule;
		if (ScriptModule == nullptr)
			return;
		if (Module->Code.Num() == 0)
			return;

		if (Module->UsageRestrictions.Num() != 0)
			ModulesWithRestrictions.Add(ScriptModule, Module);
	}

	for (auto ModuleElem : ActiveModules)
	{
		auto Module = ModuleElem.Value;
		auto* ScriptModule = (asCModule*)Module->ScriptModule;
		if (ScriptModule == nullptr)
			return;
		if (Module->Code.Num() == 0)
			return;

		if (Module->UsageRestrictions.Num() != 0)
			ModulesWithRestrictions.Add(ScriptModule, Module);
	}

	// Early out if we don't have any restrictions at all
	if (ModulesWithRestrictions.Num() == 0)
		return;

	// Check each module we're compiling if it violates any restrictions
	for (auto Module : Modules)
	{
		auto* ScriptModule = (asCModule*)Module->ScriptModule;
		if (ScriptModule == nullptr)
			return;
		if (Module->Code.Num() == 0)
			return;

		for (const auto& DependencyElement : ScriptModule->moduleDependencies)
		{
			const auto& DependencyInfo = DependencyElement.Value;
			asCModule* Dependency = DependencyElement.Key;

			auto* DependencyModuleDescPtr = ModulesWithRestrictions.Find(Dependency);
			if (DependencyModuleDescPtr == nullptr)
				continue;

			auto DependencyModuleDesc = *DependencyModuleDescPtr;
			bool bMatchesAllow = false;
			bool bMatchesDisallow = false;
			bool bHasAnyDisallow = false;

			for (auto& Restriction : DependencyModuleDesc->UsageRestrictions)
			{
				if (Restriction.bIsAllow)
				{
					if (Module->ModuleName.MatchesWildcard(Restriction.Pattern))
						bMatchesAllow = true;
				}
				else
				{
					bHasAnyDisallow = true;
					if (Module->ModuleName.MatchesWildcard(Restriction.Pattern))
						bMatchesDisallow = true;
				}
			}

			if (!bMatchesAllow && (bMatchesDisallow || !bHasAnyDisallow))
			{
				ScriptCompileError(
					Module, DependencyInfo.FirstLineNumber,
					FString::Printf(
						TEXT("Restricted usage of module %s within module %s is disallowed."),
						*DependencyModuleDesc->ModuleName,
						*Module->ModuleName
					)
				);
			}
		}
	}
}
#endif

