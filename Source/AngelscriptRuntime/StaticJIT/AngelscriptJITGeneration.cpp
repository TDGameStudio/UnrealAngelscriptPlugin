#include "StaticJIT/AngelscriptJITGeneration.h"
#include "StaticJIT/AngelscriptJITLibraryDiagnostics.h"

#include "Async/ParallelFor.h"
#include "Core/AngelscriptThreadingPolicy.h"
#include "HAL/PlatformProperties.h"
#include "Misc/EngineVersion.h"

namespace AngelscriptJITGeneration_Private
{
	static constexpr TCHAR OwnershipPrefix[] =
		TEXT("// @angelscript-jit-owned revision=2 kind=");

	static void DigestVMEntry(FScriptExecution&, asDWORD*, asQWORD*)
	{
	}

	static void DigestRawEntry()
	{
	}

	static void DigestParmsEntry(FScriptExecution&, void*, void*)
	{
	}

	static bool HashLess(
		const FAngelscriptHash256& Left,
		const FAngelscriptHash256& Right)
	{
		return Left < Right;
	}

	static bool FunctionLess(
		const FAngelscriptJITGenerationFunction& Left,
		const FAngelscriptJITGenerationFunction& Right)
	{
		if (!(Left.ModuleKey == Right.ModuleKey))
		{
			return HashLess(Left.ModuleKey.Hash, Right.ModuleKey.Hash);
		}
		return HashLess(Left.FunctionKey.Hash, Right.FunctionKey.Hash);
	}

	static bool ModuleLess(
		const FAngelscriptJITGenerationModule& Left,
		const FAngelscriptJITGenerationModule& Right)
	{
		return HashLess(Left.ModuleKey.Hash, Right.ModuleKey.Hash);
	}

	static bool ReferenceLess(
		const FAngelscriptJITGenerationReference& Left,
		const FAngelscriptJITGenerationReference& Right)
	{
		if (Left.Reference != Right.Reference)
		{
			return Left.Reference < Right.Reference;
		}
		return static_cast<uint32>(Left.Flags)
			< static_cast<uint32>(Right.Flags);
	}

	static bool PathLess(const FString& Left, const FString& Right)
	{
		return FAngelscriptArtifactCanonicalWriter::CompareCanonicalUtf8Strings(
			Left, Right) < 0;
	}

	static bool FileLess(
		const FAngelscriptJITGeneratedFile& Left,
		const FAngelscriptJITGeneratedFile& Right)
	{
		return PathLess(Left.RelativePath, Right.RelativePath);
	}

	static FString EscapeJson(const FString& Value)
	{
		FString Result;
		Result.Reserve(Value.Len());
		for (const TCHAR Character : Value)
		{
			switch (Character)
			{
			case TEXT('\\'):
				Result += TEXT("\\\\");
				break;
			case TEXT('"'):
				Result += TEXT("\\\"");
				break;
			case TEXT('\n'):
				Result += TEXT("\\n");
				break;
			case TEXT('\r'):
				Result += TEXT("\\r");
				break;
			case TEXT('\t'):
				Result += TEXT("\\t");
				break;
			default:
				Result.AppendChar(Character);
				break;
			}
		}
		return Result;
	}

	static const TCHAR* ReferenceKindName(
		const EAngelscriptArtifactReferenceKind Kind)
	{
		switch (Kind)
		{
		case EAngelscriptArtifactReferenceKind::ScriptModule:
			return TEXT("ScriptModule");
		case EAngelscriptArtifactReferenceKind::ScriptType:
			return TEXT("ScriptType");
		case EAngelscriptArtifactReferenceKind::ScriptFunction:
			return TEXT("ScriptFunction");
		case EAngelscriptArtifactReferenceKind::ScriptGlobal:
			return TEXT("ScriptGlobal");
		case EAngelscriptArtifactReferenceKind::ScriptProperty:
			return TEXT("ScriptProperty");
		case EAngelscriptArtifactReferenceKind::ScriptImport:
			return TEXT("ScriptImport");
		case EAngelscriptArtifactReferenceKind::EnvironmentSymbol:
			return TEXT("EnvironmentSymbol");
		case EAngelscriptArtifactReferenceKind::CanonicalName:
			return TEXT("CanonicalName");
		case EAngelscriptArtifactReferenceKind::StringLiteral:
			return TEXT("StringLiteral");
		case EAngelscriptArtifactReferenceKind::RuntimeHelper:
			return TEXT("RuntimeHelper");
		default:
			return TEXT("Invalid");
		}
	}

	static const TCHAR* NativeCallSiteRouteName(
		const EAngelscriptJITNativeCallSiteRoute Route)
	{
		switch (Route)
		{
		case EAngelscriptJITNativeCallSiteRoute::DirectExported:
			return TEXT("DirectExported");
		case EAngelscriptJITNativeCallSiteRoute::DirectInline:
			return TEXT("DirectInline");
		case EAngelscriptJITNativeCallSiteRoute::RuntimeThunk:
			return TEXT("RuntimeThunk");
		case EAngelscriptJITNativeCallSiteRoute::Bridge:
			return TEXT("Bridge");
		case EAngelscriptJITNativeCallSiteRoute::CurrentNativeBinding:
			return TEXT("CurrentNativeBinding");
		default:
			return TEXT("Invalid");
		}
	}

	static FAngelscriptHash256 HashUtf8Content(const FString& Content)
	{
		FTCHARToUTF8 Converted(*Content, Content.Len());
		return FAngelscriptHash256{FBlake3::HashBuffer(
			reinterpret_cast<const uint8*>(Converted.Get()),
			static_cast<uint64>(Converted.Length()))};
	}

	static const TCHAR* ProfileGuard(
		const EAngelscriptJITTargetProfile Profile)
	{
		switch (Profile)
		{
		case EAngelscriptJITTargetProfile::EditorDevelopment:
			return TEXT("WITH_EDITOR && UE_BUILD_DEVELOPMENT");
		case EAngelscriptJITTargetProfile::GameDevelopment:
			return TEXT("!WITH_EDITOR && UE_BUILD_DEVELOPMENT");
		case EAngelscriptJITTargetProfile::GameShipping:
			return TEXT("!WITH_EDITOR && UE_BUILD_SHIPPING");
		default:
			return TEXT("0");
		}
	}

	static FString OneLineCommentValue(const FString& Value)
	{
		FString Result = Value;
		Result.ReplaceInline(TEXT("\r"), TEXT(" "));
		Result.ReplaceInline(TEXT("\n"), TEXT(" "));
		return Result.TrimStartAndEnd();
	}

	static FString BuildEntryComment(
		const FAngelscriptJITGenerationFunction& Function,
		const TCHAR* EntryKind)
	{
		return FString::Printf(
			TEXT("// AS Function : %s\n")
			TEXT("// AS Source   : %s:%u:%u\n")
			TEXT("// JIT Entry   : %s\n"),
			*OneLineCommentValue(Function.CanonicalDeclaration),
			*OneLineCommentValue(Function.SourceSection),
			Function.SourceLine,
			Function.SourceColumn,
			EntryKind);
	}

	static FString BuildFunctionMetadataBlock(
		const FAngelscriptJITGeneratedFunction& Function)
	{
		return FString::Printf(
			TEXT("/*\n")
			TEXT(" * AngelScript Static JIT Function\n")
			TEXT(" * Declaration       : %s\n")
			TEXT(" * Source             : %s:%u:%u\n")
			TEXT(" * StableFunctionKey  : %s\n")
			TEXT(" * ExecutionHash      : %s\n")
			TEXT(" * DebugHash          : %s\n")
			TEXT(" * EntryAbiHash       : %s\n")
			TEXT(" * ExecutionCaps      : %u\n")
			TEXT(" * RuntimeTriggers    : %u\n")
			TEXT(" * CapabilityHash     : %s\n")
			TEXT(" */\n"),
			*OneLineCommentValue(Function.CanonicalDeclaration),
			*OneLineCommentValue(Function.SourceSection),
			Function.SourceLine,
			Function.SourceColumn,
			*Function.FunctionKey.Hash.ToHexString(),
			*Function.ExecutionHash.ToHexString(),
			*Function.DebugHash.ToHexString(),
			*Function.EntryAbiHash.ToHexString(),
			static_cast<uint32>(Function.AvailableExecutionCapabilities),
			static_cast<uint32>(
				Function.RuntimeExecutionRequirementTriggers),
			*Function.ExecutionCapabilityProfileHash.ToHexString());
	}

	static FString BuildModuleMetadataBlock(
		const FAngelscriptJITGenerationRequest& Request,
		const FAngelscriptJITGeneratedModule& Module)
	{
		return FString::Printf(
			TEXT("/*\n")
			TEXT(" * AngelScript Static JIT Module\n")
			TEXT(" * VirtualSourcePath   : %s\n")
			TEXT(" * CanonicalModuleName : %s\n")
			TEXT(" * TargetProfile       : %s\n")
			TEXT(" * StableModuleKey     : %s\n")
			TEXT(" * ProviderId          : %s\n")
			TEXT(" * ArtifactProfile     : %s\n")
			TEXT(" * NativeEnvironment   : %s\n")
			TEXT(" * FunctionCount       : %u\n")
			TEXT(" */\n\n"),
			*OneLineCommentValue(Module.VirtualSourcePath),
			*OneLineCommentValue(Module.CanonicalModuleName),
			FAngelscriptJITTargetProfiles::ToString(Request.TargetProfile),
			*Module.ModuleKey.Hash.ToHexString(),
			*Request.ProviderId.Hash.ToHexString(),
			*Request.ArtifactProfile.Hash.ToHexString(),
			*Request.NativeEnvironmentFingerprint.ToHexString(),
			Module.FunctionCount);
	}

	static bool TryBuildReadableModulePathBase(
		const FString& VirtualSourcePath,
		FString& OutDirectory,
		FString& OutStem,
		FString& OutError)
	{
		FString Normalized = VirtualSourcePath;
		FPaths::NormalizeFilename(Normalized);
		if (Normalized.Contains(TEXT(".."))
			|| !Normalized.EndsWith(TEXT(".as"), ESearchCase::IgnoreCase))
		{
			OutError = FString::Printf(
				TEXT("JIT module virtual source path is invalid: %s."),
				*VirtualSourcePath);
			return false;
		}

		FString RelativeSource;
		static const FString GamePrefix = TEXT("/Angelscript/Game/");
		static const FString PluginPrefix = TEXT("/Angelscript/Plugin/");
		static const FString MemoryPrefix = TEXT("/Angelscript/Memory/");
		if (Normalized.StartsWith(GamePrefix, ESearchCase::CaseSensitive))
		{
			RelativeSource = Normalized.Mid(GamePrefix.Len());
		}
		else if (Normalized.StartsWith(PluginPrefix, ESearchCase::CaseSensitive)
			|| Normalized.StartsWith(MemoryPrefix, ESearchCase::CaseSensitive))
		{
			RelativeSource = Normalized.Mid(
				FStringView(TEXT("/Angelscript/")).Len());
		}
		else
		{
			OutError = FString::Printf(
				TEXT("JIT module virtual source path uses an unsupported mount: %s."),
				*VirtualSourcePath);
			return false;
		}

		if (RelativeSource.IsEmpty()
			|| !FPaths::IsRelative(RelativeSource)
			|| RelativeSource.StartsWith(TEXT("/"))
			|| RelativeSource.Contains(TEXT(":")))
		{
			OutError = FString::Printf(
				TEXT("JIT module virtual source path cannot map to a safe relative path: %s."),
				*VirtualSourcePath);
			return false;
		}

		OutDirectory = FPaths::GetPath(RelativeSource);
		OutStem = FPaths::GetBaseFilename(RelativeSource);
		if (OutStem.IsEmpty())
		{
			OutError = FString::Printf(
				TEXT("JIT module virtual source path has no source stem: %s."),
				*VirtualSourcePath);
			return false;
		}
		return true;
	}

	static bool BuildModuleSourceRelativePaths(
		const TArray<FAngelscriptJITGenerationModule>& Modules,
		const EAngelscriptJITTargetProfile TargetProfile,
		const FString& CppNamespace,
		TArray<FString>& OutPaths,
		FString& OutError)
	{
		const FString FilePrefix = CppNamespace.IsEmpty() ? FString() : (CppNamespace + TEXT("."));
		TArray<FString> Directories;
		TArray<FString> Stems;
		TArray<int32> PrefixLengths;
		Directories.SetNum(Modules.Num());
		Stems.SetNum(Modules.Num());
		PrefixLengths.Init(8, Modules.Num());
		for (int32 Index = 0; Index < Modules.Num(); ++Index)
		{
			if (!TryBuildReadableModulePathBase(
				Modules[Index].VirtualSourcePath,
				Directories[Index], Stems[Index], OutError))
			{
				return false;
			}
		}

		for (;;)
		{
			TMap<FString, TArray<int32>> BasenameGroups;
			for (int32 Index = 0; Index < Modules.Num(); ++Index)
			{
				const FString Basename = FString::Printf(TEXT("%s%s.%s.%s.jit.cpp"),
					*FilePrefix,
					*Stems[Index],
					*Modules[Index].ModuleKey.Hash.ToHexString().Left(
						PrefixLengths[Index]),
					FAngelscriptJITTargetProfiles::ToString(TargetProfile));
				BasenameGroups.FindOrAdd(Basename.ToLower()).Add(Index);
			}

			bool bExtended = false;
			for (const TPair<FString, TArray<int32>>& Group : BasenameGroups)
			{
				if (Group.Value.Num() < 2)
				{
					continue;
				}
				for (const int32 Index : Group.Value)
				{
					if (PrefixLengths[Index] >= 64)
					{
						OutError = FString::Printf(
							TEXT("JIT module output basename remains ambiguous for %s."),
							*Modules[Index].VirtualSourcePath);
						return false;
					}
					PrefixLengths[Index] = FMath::Min(64,
						PrefixLengths[Index] + 4);
				}
				bExtended = true;
			}
			if (!bExtended)
			{
				break;
			}
		}

		OutPaths.SetNum(Modules.Num());
		for (int32 Index = 0; Index < Modules.Num(); ++Index)
		{
			const FString Basename = FString::Printf(TEXT("%s%s.%s.%s.jit.cpp"),
				*FilePrefix,
				*Stems[Index],
				*Modules[Index].ModuleKey.Hash.ToHexString().Left(
					PrefixLengths[Index]),
				FAngelscriptJITTargetProfiles::ToString(TargetProfile));
			OutPaths[Index] = Directories[Index].IsEmpty()
				? Basename : FPaths::Combine(Directories[Index], Basename);
			FPaths::NormalizeFilename(OutPaths[Index]);
		}
		return true;
	}

	static FString BuildManifestJson(
		const FAngelscriptJITGenerationRequest& Request,
		const FAngelscriptJITGenerationOutput& Output)
	{
		FString Json;
		Json += TEXT("{\n");
		Json += FString::Printf(TEXT("  \"ownershipRevision\": %u,\n"),
			FAngelscriptJITGeneration::OwnershipRevision);
		Json += FString::Printf(TEXT("  \"schemaRevision\": %u,\n"),
			FAngelscriptJITGeneration::SchemaRevision);
		Json += FString::Printf(TEXT("  \"providerAbiRevision\": %u,\n"),
			FAngelscriptJITLibraryAbi::Revision);
		Json += FString::Printf(TEXT("  \"targetProfile\": \"%s\",\n"),
			FAngelscriptJITTargetProfiles::ToString(Output.TargetProfile));
		Json += FString::Printf(TEXT("  \"providerId\": \"%s\",\n"),
			*Output.ProviderId.Hash.ToHexString());
		Json += FString::Printf(TEXT("  \"providerGeneration\": \"%s\",\n"),
			*Output.ProviderGeneration.Hash.ToHexString());
		Json += FString::Printf(TEXT("  \"artifactSetDigest\": \"%s\",\n"),
			*Output.ArtifactSetDigest.ToHexString());
		Json += FString::Printf(TEXT("  \"artifactProfile\": \"%s\",\n"),
			*Output.ArtifactProfile.Hash.ToHexString());
		Json += FString::Printf(TEXT("  \"nativeEnvironment\": \"%s\",\n"),
			*Output.NativeEnvironmentFingerprint.ToHexString());
		Json += FString::Printf(TEXT("  \"providerName\": \"%s\",\n"),
			*EscapeJson(Request.ProviderName));
		Json += FString::Printf(TEXT("  \"ownerModuleName\": \"%s\",\n"),
			*EscapeJson(Request.OwnerModuleName));
		Json += TEXT("  \"modules\": [\n");
		for (int32 ModuleIndex = 0;
			ModuleIndex < Output.Modules.Num();
			++ModuleIndex)
		{
			const FAngelscriptJITGeneratedModule& Module =
				Output.Modules[ModuleIndex];
			Json += FString::Printf(
				TEXT("    {\"moduleKey\": \"%s\", \"canonicalName\": \"%s\", \"virtualSourcePath\": \"%s\", \"source\": \"%s\", \"contentHash\": \"%s\", \"functionCount\": %u}%s\n"),
				*Module.ModuleKey.Hash.ToHexString(),
				*EscapeJson(Module.CanonicalModuleName),
				*EscapeJson(Module.VirtualSourcePath),
				*EscapeJson(Module.SourceRelativePath),
				*Module.ContentHash.ToHexString(),
				Module.FunctionCount,
				ModuleIndex + 1 < Output.Modules.Num()
					? TEXT(",") : TEXT(""));
		}
		Json += TEXT("  ],\n");
		Json += TEXT("  \"functions\": [\n");
		for (int32 FunctionIndex = 0;
			FunctionIndex < Output.Functions.Num();
			++FunctionIndex)
		{
			const FAngelscriptJITGeneratedFunction& Function =
				Output.Functions[FunctionIndex];
			Json += TEXT("    {\n");
			Json += FString::Printf(TEXT("      \"moduleKey\": \"%s\",\n"),
				*Function.ModuleKey.Hash.ToHexString());
			Json += FString::Printf(TEXT("      \"functionKey\": \"%s\",\n"),
				*Function.FunctionKey.Hash.ToHexString());
			Json += FString::Printf(TEXT("      \"executionHash\": \"%s\",\n"),
				*Function.ExecutionHash.ToHexString());
			Json += FString::Printf(TEXT("      \"debugHash\": \"%s\",\n"),
				*Function.DebugHash.ToHexString());
			Json += FString::Printf(TEXT("      \"entryAbiHash\": \"%s\",\n"),
				*Function.EntryAbiHash.ToHexString());
			Json += FString::Printf(
				TEXT("      \"canonicalDeclaration\": \"%s\",\n"),
				*EscapeJson(Function.CanonicalDeclaration));
			Json += FString::Printf(
				TEXT("      \"sourceSection\": \"%s\",\n"),
				*EscapeJson(Function.SourceSection));
			Json += FString::Printf(TEXT("      \"sourceLine\": %u,\n"),
				Function.SourceLine);
			Json += FString::Printf(TEXT("      \"sourceColumn\": %u,\n"),
				Function.SourceColumn);
			Json += FString::Printf(TEXT("      \"flags\": %u,\n"),
				static_cast<uint32>(Function.Flags));
			Json += FString::Printf(
				TEXT("      \"moduleSource\": \"%s\",\n"),
				*Function.ModuleSourceRelativePath);
			Json += FString::Printf(TEXT("      \"symbol\": \"%s\",\n"),
				*Function.SymbolPrefix);
			Json += FString::Printf(
				TEXT("      \"entryPoints\": {\"vm\": %s, \"raw\": %s, \"parms\": %s},\n"),
				Function.bHasVMEntry ? TEXT("true") : TEXT("false"),
				Function.bHasRawEntry ? TEXT("true") : TEXT("false"),
				Function.bHasParmsEntry ? TEXT("true") : TEXT("false"));
			Json += TEXT("      \"nativeCallSites\": [\n");
			for (int32 CallSiteIndex = 0;
				CallSiteIndex < Function.NativeCallSites.Num();
				++CallSiteIndex)
			{
				const FAngelscriptJITGenerationNativeCallSite& CallSite =
					Function.NativeCallSites[CallSiteIndex];
				Json += FString::Printf(TEXT(
					"        {\"callSiteIndex\": %d, \"route\": \"%s\", \"canonicalDeclaration\": \"%s\", \"emittedCppCallee\": \"%s\", \"runtimeDllCore\": \"%s\", \"metadataRowSymbol\": \"%s\", \"registeredTarget\": \"%s\", \"stableTargetKey\": \"%s\", \"expectedAbi\": \"%s\", \"referenceSlotIndex\": %d}%s\n"),
					CallSiteIndex,
					NativeCallSiteRouteName(CallSite.Route),
					*EscapeJson(CallSite.CanonicalDeclaration),
					*EscapeJson(CallSite.EmittedCppCallee),
					*EscapeJson(CallSite.RuntimeDllCore),
					*EscapeJson(CallSite.MetadataRowSymbol),
					*EscapeJson(CallSite.RegisteredTarget),
					*CallSite.StableTargetKey.ToHexString(),
					*CallSite.ExpectedAbi.ToHexString(),
					CallSite.ReferenceSlotIndex,
					CallSiteIndex + 1 < Function.NativeCallSites.Num()
						? TEXT(",") : TEXT(""));
			}
			Json += TEXT("      ],\n");
			Json += TEXT("      \"references\": [\n");
			for (int32 ReferenceIndex = 0;
				ReferenceIndex < Function.ReferenceSlots.Num();
				++ReferenceIndex)
			{
				const FAngelscriptJITReferenceSlot& Slot =
					Function.ReferenceSlots[ReferenceIndex];
				Json += FString::Printf(
					TEXT("        {\"slot\": %u, \"flags\": %u, \"kind\": \"%s\", \"stableKey\": \"%s\", \"expectedAbi\": \"%s\"}%s\n"),
					Slot.SlotIndex,
					static_cast<uint32>(Slot.Flags),
					ReferenceKindName(Slot.Reference.Kind),
					*Slot.Reference.StableKey.ToHexString(),
					*Slot.Reference.ExpectedAbi.ToHexString(),
					ReferenceIndex + 1 < Function.ReferenceSlots.Num()
						? TEXT(",") : TEXT(""));
			}
			Json += TEXT("      ],\n");
			Json += TEXT("      \"semanticDependencies\": [\n");
			for (int32 DependencyIndex = 0;
				DependencyIndex < Function.SemanticDependencies.Num();
				++DependencyIndex)
			{
				const FAngelscriptArtifactSemanticDependency& Dependency =
					Function.SemanticDependencies[DependencyIndex];
				const FString Expected =
					Dependency.ExpectedContentOrValue.IsSet()
						? Dependency.ExpectedContentOrValue.GetValue().
							ToHexString()
						: FString();
				Json += FString::Printf(
					TEXT("        {\"kind\": %u, \"targetKind\": %u, \"stableKey\": \"%s\", \"expectedAbi\": \"%s\", \"expectedContentOrValue\": \"%s\"}%s\n"),
					static_cast<uint32>(Dependency.Kind),
					static_cast<uint32>(Dependency.Target.Kind),
					*Dependency.Target.StableKey.ToHexString(),
					*Dependency.Target.ExpectedAbi.ToHexString(),
					*Expected,
					DependencyIndex + 1 < Function.SemanticDependencies.Num()
						? TEXT(",") : TEXT(""));
			}
			Json += TEXT("      ]\n");
			Json += FunctionIndex + 1 < Output.Functions.Num()
				? TEXT("    },\n") : TEXT("    }\n");
		}
		Json += TEXT("  ]\n");
		Json += TEXT("}\n");
		return Json;
	}

	static FString BuildProviderHeader(const FString& CppNamespace)
	{
		FString Header = FString(OwnershipPrefix)
			+ TEXT("provider-header\n")
			+ TEXT("#pragma once\n\n")
			+ TEXT("#include \"StaticJIT/AngelscriptJITLibrary.h\"\n\n");
		if (!CppNamespace.IsEmpty())
		{
			Header += FString::Printf(TEXT("namespace %s\n{\n"), *CppNamespace);
		}
		Header += TEXT("FAngelscriptJITLibraryView GetGeneratedAngelscriptJITLibraryView();\n");
		if (!CppNamespace.IsEmpty())
		{
			Header += FString::Printf(TEXT("} // namespace %s\n"), *CppNamespace);
		}
		return Header;
	}

	struct FProviderDiagnosticFlatView
	{
		TArray<const TCHAR*> FallbackChain;
		TArray<FAngelscriptJITLibraryFunctionDiagnostic> Functions;
		TArray<FAngelscriptJITLibraryBackendAttemptDiagnostic> BackendAttempts;
		TArray<FAngelscriptJITLibraryCanonicalFunctionDiagnostic>
			SemanticFunctions;
		TArray<FAngelscriptJITLibraryTypedCallDiagnostic> Calls;
		FAngelscriptJITLibraryDiagnostics View;
	};

	static FAngelscriptJITLibraryDiagnosticSource MakeDiagnosticSource(
		const FAngelscriptJITGenerationDiagnosticSource& Source)
	{
		FAngelscriptJITLibraryDiagnosticSource Result;
		Result.Section = *Source.Section;
		Result.Row = Source.Row;
		Result.Column = Source.Column;
		return Result;
	}

	static bool NormalizeProviderDiagnostics(
		const TConstArrayView<FAngelscriptJITGeneratedFunction> Functions,
		const FAngelscriptJITGenerationDiagnostics& Source,
		FAngelscriptJITGenerationDiagnostics& OutDiagnostics,
		FString& OutError)
	{
		if (Source.Functions.Num() != Functions.Num())
		{
			OutError = FString::Printf(TEXT(
				"Provider diagnostics contain %d function rows for %d emitted entries."),
				Source.Functions.Num(), Functions.Num());
			return false;
		}

		OutDiagnostics = Source;
		OutDiagnostics.Functions.Reset();
		OutDiagnostics.Functions.Reserve(Functions.Num());
		TArray<uint8> Used;
		Used.SetNumZeroed(Source.Functions.Num());
		for (const FAngelscriptJITGeneratedFunction& Function : Functions)
		{
			int32 MatchIndex = INDEX_NONE;
			for (int32 CandidateIndex = 0;
				CandidateIndex < Source.Functions.Num(); ++CandidateIndex)
			{
				if (Source.Functions[CandidateIndex].FunctionKey
					== Function.FunctionKey)
				{
					if (MatchIndex != INDEX_NONE)
					{
						OutError = FString::Printf(TEXT(
							"Provider diagnostics contain duplicate function key %s."),
							*Function.FunctionKey.Hash.ToHexString());
						return false;
					}
					MatchIndex = CandidateIndex;
				}
			}
			if (MatchIndex == INDEX_NONE)
			{
				OutError = FString::Printf(TEXT(
					"Provider diagnostics are missing emitted function key %s."),
					*Function.FunctionKey.Hash.ToHexString());
				return false;
			}
			Used[MatchIndex] = 1;
			OutDiagnostics.Functions.Add(Source.Functions[MatchIndex]);
		}
		for (int32 Index = 0; Index < Used.Num(); ++Index)
		{
			if (Used[Index] == 0)
			{
				OutError = FString::Printf(TEXT(
					"Provider diagnostics contain non-emitted function key %s."),
					*Source.Functions[Index].FunctionKey.Hash.ToHexString());
				return false;
			}
		}
		return true;
	}

	static bool BuildProviderDiagnosticFlatView(
		const FAngelscriptJITGenerationDiagnostics& Diagnostics,
		FProviderDiagnosticFlatView& OutFlat,
		FString& OutError)
	{
		OutFlat = {};
		OutFlat.FallbackChain.Reserve(Diagnostics.FallbackChain.Num());
		for (const FString& BackendId : Diagnostics.FallbackChain)
		{
			OutFlat.FallbackChain.Add(*BackendId);
		}

		OutFlat.Functions.Reserve(Diagnostics.Functions.Num());
		for (const FAngelscriptJITGenerationFunctionDiagnostic& Function
			: Diagnostics.Functions)
		{
			FAngelscriptJITLibraryFunctionDiagnostic& FlatFunction =
				OutFlat.Functions.AddDefaulted_GetRef();
			FlatFunction.FunctionKey = Function.FunctionKey;
			FlatFunction.ActualBackendId = *Function.ActualBackendId;
			FlatFunction.Disposition = *Function.Disposition;
			FlatFunction.Detail = *Function.Detail;
			FlatFunction.BackendAttemptStart =
				static_cast<uint32>(OutFlat.BackendAttempts.Num());
			FlatFunction.BackendAttemptCount =
				static_cast<uint32>(Function.BackendAttempts.Num());

			for (const FAngelscriptJITGenerationBackendAttemptDiagnostic& Attempt
				: Function.BackendAttempts)
			{
				FAngelscriptJITLibraryBackendAttemptDiagnostic& FlatAttempt =
					OutFlat.BackendAttempts.AddDefaulted_GetRef();
				FlatAttempt.BackendId = *Attempt.BackendId;
				FlatAttempt.Disposition = *Attempt.Disposition;
				FlatAttempt.Detail = *Attempt.Detail;
				if (Attempt.bHasTypedDiagnostic)
				{
					FlatAttempt.Flags |=
						EAngelscriptJITLibraryDiagnosticAttemptFlags::
							HasTypedDiagnostic;
				}
				if (!Attempt.SemanticFunctions.IsEmpty())
				{
					FlatAttempt.Flags |=
						EAngelscriptJITLibraryDiagnosticAttemptFlags::
							HasSemanticFunction;
				}
				if (!Attempt.Calls.IsEmpty())
				{
					FlatAttempt.Flags |=
						EAngelscriptJITLibraryDiagnosticAttemptFlags::
							HasCallClosure;
				}
				FlatAttempt.FallbackReason = *Attempt.FallbackReason;
				FlatAttempt.TypedDetail = *Attempt.TypedDetail;
				FlatAttempt.ProcessedSource =
					MakeDiagnosticSource(Attempt.ProcessedSource);
				FlatAttempt.SemanticFunctionStart =
					static_cast<uint32>(OutFlat.SemanticFunctions.Num());
				FlatAttempt.SemanticFunctionCount =
					static_cast<uint32>(Attempt.SemanticFunctions.Num());
				if (Attempt.PrimarySemanticFunctionIndex != INDEX_NONE)
				{
					if (!Attempt.SemanticFunctions.IsValidIndex(
						Attempt.PrimarySemanticFunctionIndex))
					{
						OutError = FString::Printf(TEXT(
							"Diagnostic backend %s has invalid primary semantic index %d."),
							*Attempt.BackendId,
							Attempt.PrimarySemanticFunctionIndex);
						return false;
					}
					FlatAttempt.PrimarySemanticFunctionIndex =
						static_cast<int32>(FlatAttempt.SemanticFunctionStart)
						+ Attempt.PrimarySemanticFunctionIndex;
				}
				FlatAttempt.CallStart =
					static_cast<uint32>(OutFlat.Calls.Num());
				FlatAttempt.CallCount =
					static_cast<uint32>(Attempt.Calls.Num());
				FlatAttempt.RequiredCapabilities =
					Attempt.RequiredCapabilities;
				FlatAttempt.AvailableCapabilities =
					Attempt.AvailableCapabilities;
				FlatAttempt.ExecutionRequirementsIdentity =
					Attempt.ExecutionRequirementsIdentity;
				FlatAttempt.AvailableCapabilityProfileIdentity =
					Attempt.AvailableCapabilityProfileIdentity;
				FlatAttempt.ProfileKind = *Attempt.ProfileKind;
				FlatAttempt.ExceptionControlState =
					*Attempt.ExceptionControlState;
				FlatAttempt.ExceptionPayloadState =
					*Attempt.ExceptionPayloadState;
				FlatAttempt.bRecursionGuardAvailable =
					Attempt.bRecursionGuardAvailable ? 1u : 0u;

				for (const auto& Semantic : Attempt.SemanticFunctions)
				{
					FAngelscriptJITLibraryCanonicalFunctionDiagnostic&
						FlatSemantic =
							OutFlat.SemanticFunctions.AddDefaulted_GetRef();
					FlatSemantic.FunctionKey = Semantic.FunctionKey;
					FlatSemantic.Role = *Semantic.Role;
					FlatSemantic.RawTraitBits = Semantic.RawTraitBits;
					FlatSemantic.UnknownTraitBits = Semantic.UnknownTraitBits;
					FlatSemantic.InvocationKind = *Semantic.InvocationKind;
					FlatSemantic.ReceiverKind = *Semantic.ReceiverKind;
					FlatSemantic.ReceiverParameterIndex =
						Semantic.ReceiverParameterIndex;
					FlatSemantic.CanonicalASTState =
						*Semantic.CanonicalASTState;
					FlatSemantic.CleanupPlanState = *Semantic.CleanupPlanState;
					FlatSemantic.LifetimeProtocolRevision =
						Semantic.LifetimeProtocolRevision;
					FlatSemantic.LifetimeStableKey =
						Semantic.LifetimeStableKey;
					FlatSemantic.LifetimeABIKey = Semantic.LifetimeABIKey;
					FlatSemantic.LifetimeActionFlags =
						Semantic.LifetimeActionFlags;
					FlatSemantic.LifetimeExitPlanFlags =
						Semantic.LifetimeExitPlanFlags;
					FlatSemantic.LifetimeSupportedExitMask =
						Semantic.LifetimeSupportedExitMask;
					FlatSemantic.LifetimeRecordCount =
						Semantic.LifetimeRecordCount;
					FlatSemantic.LifetimeExitPlanCount =
						Semantic.LifetimeExitPlanCount;
					FlatSemantic.bNativeObjectFrameABIAvailable =
						Semantic.bNativeObjectFrameABIAvailable ? 1u : 0u;
					FlatSemantic.bHasSuspendState =
						Semantic.bHasSuspendState ? 1u : 0u;
					FlatSemantic.bHasExceptionCleanup =
						Semantic.bHasExceptionCleanup ? 1u : 0u;
					FlatSemantic.bCleanupPlanCoversAllTransfers =
						Semantic.bCleanupPlanCoversAllTransfers ? 1u : 0u;
					FlatSemantic.ComponentIndex = Semantic.ComponentIndex;
					FlatSemantic.bRecursiveComponent =
						Semantic.bRecursiveComponent ? 1u : 0u;
					FlatSemantic.EligibilityReason =
						*Semantic.EligibilityReason;
					FlatSemantic.EligibilityDetail =
						*Semantic.EligibilityDetail;
					FlatSemantic.EligibilitySource =
						MakeDiagnosticSource(Semantic.EligibilitySource);
				}

				for (const auto& Call : Attempt.Calls)
				{
					FAngelscriptJITLibraryTypedCallDiagnostic& FlatCall =
						OutFlat.Calls.AddDefaulted_GetRef();
					FlatCall.CallerFunctionKey = Call.CallerFunctionKey;
					FlatCall.CalleeFunctionKey = Call.CalleeFunctionKey;
					FlatCall.ExpressionIndex = Call.ExpressionIndex;
					FlatCall.ProcessedSource =
						MakeDiagnosticSource(Call.ProcessedSource);
					if (Call.AuthoredSource.IsSet())
					{
						FlatCall.SourceFlags |=
							EAngelscriptJITLibraryDiagnosticSourceFlags::
								HasAuthoredSource;
						FlatCall.AuthoredSource = MakeDiagnosticSource(
							Call.AuthoredSource.GetValue());
					}
					if (Call.GeneratedSource.IsSet())
					{
						FlatCall.SourceFlags |=
							EAngelscriptJITLibraryDiagnosticSourceFlags::
								HasGeneratedSource;
						FlatCall.GeneratedSource = MakeDiagnosticSource(
							Call.GeneratedSource.GetValue());
					}
					FlatCall.TargetKind = *Call.TargetKind;
					FlatCall.Disposition = *Call.Disposition;
					FlatCall.CalleeEligibilityReason =
						*Call.CalleeEligibilityReason;
					FlatCall.CalleeEligibilityDetail =
						*Call.CalleeEligibilityDetail;
					FlatCall.CalleeEligibilitySource =
						MakeDiagnosticSource(Call.CalleeEligibilitySource);
					FlatCall.bHasNativeLinkageValidation =
						Call.bHasNativeLinkageValidation ? 1u : 0u;
					FlatCall.NativeLinkageValidation =
						*Call.NativeLinkageValidation;
					FlatCall.NativeLinkageValidationDetail =
						*Call.NativeLinkageValidationDetail;
					FlatCall.CanonicalDeclaration =
						*Call.CanonicalDeclaration;
					FlatCall.EmittedRoute = Call.EmittedRoute;
					FlatCall.EmittedCppCallee = *Call.EmittedCppCallee;
					FlatCall.RuntimeDllCore = *Call.RuntimeDllCore;
					FlatCall.MetadataRowSymbol = *Call.MetadataRowSymbol;
					FlatCall.RegisteredTarget = *Call.RegisteredTarget;
					FlatCall.DirectCppSymbol = *Call.DirectCppSymbol;
					FlatCall.StableTargetKey = Call.StableTargetKey;
					FlatCall.ExpectedAbi = Call.ExpectedAbi;
					FlatCall.ReferenceSlotIndex = Call.ReferenceSlotIndex;
				}
			}
		}

		OutFlat.View.RequestKind = *Diagnostics.RequestKind;
		OutFlat.View.RequestedBackendId = *Diagnostics.RequestedBackendId;
		OutFlat.View.CaptureState = *Diagnostics.CaptureState;
		OutFlat.View.FallbackChain = OutFlat.FallbackChain.GetData();
		OutFlat.View.FallbackChainCount =
			static_cast<uint32>(OutFlat.FallbackChain.Num());
		OutFlat.View.SourceCompilePassCount =
			Diagnostics.SourceCompilePassCount;
		OutFlat.View.CompiledModuleCount = Diagnostics.CompiledModuleCount;
		OutFlat.View.CompiledFunctionCount = Diagnostics.CompiledFunctionCount;
		OutFlat.View.CompiledTypeCount = Diagnostics.CompiledTypeCount;
		OutFlat.View.CompiledGlobalCount = Diagnostics.CompiledGlobalCount;
		OutFlat.View.CompiledDescriptorCount =
			Diagnostics.CompiledDescriptorCount;
		OutFlat.View.CompiledDependencyCount =
			Diagnostics.CompiledDependencyCount;
		OutFlat.View.CompiledExternalNativeCallCount =
			Diagnostics.CompiledExternalNativeCallCount;
		OutFlat.View.EmitModuleCount = Diagnostics.EmitModuleCount;
		OutFlat.View.bHasVerifiedCanonicalAST =
			Diagnostics.bHasVerifiedCanonicalAST ? 1u : 0u;
		OutFlat.View.TaskError = *Diagnostics.TaskError;
		OutFlat.View.Functions = OutFlat.Functions.GetData();
		OutFlat.View.FunctionCount =
			static_cast<uint32>(OutFlat.Functions.Num());
		OutFlat.View.BackendAttempts = OutFlat.BackendAttempts.GetData();
		OutFlat.View.BackendAttemptCount =
			static_cast<uint32>(OutFlat.BackendAttempts.Num());
		OutFlat.View.SemanticFunctions = OutFlat.SemanticFunctions.GetData();
		OutFlat.View.SemanticFunctionCount =
			static_cast<uint32>(OutFlat.SemanticFunctions.Num());
		OutFlat.View.Calls = OutFlat.Calls.GetData();
		OutFlat.View.CallCount = static_cast<uint32>(OutFlat.Calls.Num());
		OutFlat.View.DiagnosticDigest =
			FAngelscriptJITLibraryManifest::BuildDiagnosticsDigest(OutFlat.View);
		return true;
	}

	struct FProviderHashPool
	{
		TArray<FAngelscriptHash256> Hashes;
		TMap<FAngelscriptHash256, uint32> IndexByHash;

		FProviderHashPool()
		{
			FAngelscriptHash256 Zero;
			Hashes.Add(Zero);
			IndexByHash.Add(Zero, 0u);
		}

		uint32 Intern(const FAngelscriptHash256& Hash)
		{
			if (Hash.IsZero())
			{
				return 0u;
			}
			if (const uint32* Found = IndexByHash.Find(Hash))
			{
				return *Found;
			}
			const uint32 NewIndex = static_cast<uint32>(Hashes.Num());
			Hashes.Add(Hash);
			IndexByHash.Add(Hash, NewIndex);
			return NewIndex;
		}

		void AppendPoolDefinition(FString& Out) const
		{
			Out += FString::Printf(TEXT("static constexpr uint8 GHashPool[%d][32] = {\n"), Hashes.Num());
			for (int32 i = 0; i < Hashes.Num(); ++i)
			{
				if (i == 0)
				{
					Out += TEXT("\t{0},\n");
					continue;
				}
				const uint8* const B = Hashes[i].Value.GetBytes();
				Out += TEXT("\t{");
				for (int32 j = 0; j < 32; ++j)
				{
					if (j > 0) Out += TEXT(",");
					Out += FString::Printf(TEXT("0x%02x"), B[j]);
				}
				Out += TEXT("},\n");
			}
			Out += TEXT("};\n\n");
		}
	};

	static FString DiagnosticSourceExpression(
		const FAngelscriptJITLibraryDiagnosticSource& Value)
	{
		return FString::Printf(
			TEXT("{sizeof(FAngelscriptJITLibraryDiagnosticSource), TEXT(\"%s\"), %u, %u}"),
			*EscapeJson(Value.Section != nullptr ? Value.Section : TEXT("")),
			Value.Row,
			Value.Column);
	}

	static void AppendProviderDiagnosticsTables(
		FString& TablesOut,
		FString& UnpackOut,
		const FAngelscriptJITGenerationOutput& Output,
		FProviderHashPool& HashPool)
	{
		if (!Output.Diagnostics.IsSet())
		{
			return;
		}

		FProviderDiagnosticFlatView Flat;
		FString Error;
		const bool bBuilt = BuildProviderDiagnosticFlatView(
			Output.Diagnostics.GetValue(), Flat, Error);
		checkf(bBuilt, TEXT("Validated Provider diagnostics failed to flatten: %s"),
			*Error);
		check(Flat.View.DiagnosticDigest == Output.DiagnosticDigest);

		if (!Flat.FallbackChain.IsEmpty())
		{
			TablesOut += FString::Printf(TEXT(
				"static constexpr const TCHAR* GDiagnosticFallbackChain[%d] = {\n"),
				Flat.FallbackChain.Num());
			for (int32 Index = 0; Index < Flat.FallbackChain.Num(); ++Index)
			{
				TablesOut += FString::Printf(TEXT("\tTEXT(\"%s\"),\n"),
					*EscapeJson(Flat.FallbackChain[Index]));
			}
			TablesOut += TEXT("};\n");
		}

		if (!Flat.SemanticFunctions.IsEmpty())
		{
			TablesOut += TEXT(
				"struct FRawDiagSemFn {\n"
				"\tuint32 FnKeyIdx; const TCHAR* Role; uint32 RawTraitBits; uint32 UnknownTraitBits;\n"
				"\tconst TCHAR* InvKind; const TCHAR* RecvKind; int32 RecvParamIdx;\n"
				"\tconst TCHAR* AstState; const TCHAR* CleanupState; uint32 LtProtoRev;\n"
				"\tuint32 LtStableIdx; uint32 LtAbiIdx; uint32 LtActFlags; uint32 LtExitFlags;\n"
				"\tuint32 LtExitMask; uint32 LtRecCount; uint32 LtExitCount;\n"
				"\tuint32 bNativeFrame; uint32 bSuspend; uint32 bExCleanup; uint32 bCoversAll;\n"
				"\tint32 CompIdx; uint32 bRecComp; const TCHAR* EligReason; const TCHAR* EligDetail;\n"
				"\tFAngelscriptJITLibraryDiagnosticSource EligSrc;\n"
				"};\n");
			TablesOut += FString::Printf(TEXT(
				"static constexpr FRawDiagSemFn GRawDiagSemFns[%d] = {\n"),
				Flat.SemanticFunctions.Num());
			for (int32 Index = 0; Index < Flat.SemanticFunctions.Num(); ++Index)
			{
				const auto& S = Flat.SemanticFunctions[Index];
				TablesOut += FString::Printf(TEXT(
					"\t{%u, TEXT(\"%s\"), %u, %u, TEXT(\"%s\"), TEXT(\"%s\"), %d, TEXT(\"%s\"), TEXT(\"%s\"), %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %d, %u, TEXT(\"%s\"), TEXT(\"%s\"), %s},\n"),
					HashPool.Intern(S.FunctionKey.Hash),
					*EscapeJson(S.Role),
					S.RawTraitBits,
					S.UnknownTraitBits,
					*EscapeJson(S.InvocationKind),
					*EscapeJson(S.ReceiverKind),
					S.ReceiverParameterIndex,
					*EscapeJson(S.CanonicalASTState),
					*EscapeJson(S.CleanupPlanState),
					S.LifetimeProtocolRevision,
					HashPool.Intern(S.LifetimeStableKey),
					HashPool.Intern(S.LifetimeABIKey),
					S.LifetimeActionFlags,
					S.LifetimeExitPlanFlags,
					S.LifetimeSupportedExitMask,
					S.LifetimeRecordCount,
					S.LifetimeExitPlanCount,
					S.bNativeObjectFrameABIAvailable,
					S.bHasSuspendState,
					S.bHasExceptionCleanup,
					S.bCleanupPlanCoversAllTransfers,
					S.ComponentIndex,
					S.bRecursiveComponent,
					*EscapeJson(S.EligibilityReason),
					*EscapeJson(S.EligibilityDetail),
					*DiagnosticSourceExpression(S.EligibilitySource));
			}
			TablesOut += TEXT("};\n");
			UnpackOut += FString::Printf(TEXT(
				"\tstatic FAngelscriptJITLibraryCanonicalFunctionDiagnostic GDiagnosticSemanticFunctions[%d];\n"
				"\tfor (uint32 i = 0; i < %u; ++i)\n\t{\n"
				"\t\tconst FRawDiagSemFn& R = GRawDiagSemFns[i];\n"
				"\t\tGDiagnosticSemanticFunctions[i] = {sizeof(FAngelscriptJITLibraryCanonicalFunctionDiagnostic), {ASJIT_H(R.FnKeyIdx)}, R.Role, R.RawTraitBits, R.UnknownTraitBits, R.InvKind, R.RecvKind, R.RecvParamIdx, R.AstState, R.CleanupState, R.LtProtoRev, ASJIT_H(R.LtStableIdx), ASJIT_H(R.LtAbiIdx), R.LtActFlags, R.LtExitFlags, R.LtExitMask, R.LtRecCount, R.LtExitCount, R.bNativeFrame, R.bSuspend, R.bExCleanup, R.bCoversAll, R.CompIdx, R.bRecComp, R.EligReason, R.EligDetail, R.EligSrc};\n"
				"\t}\n"),
				Flat.SemanticFunctions.Num(),
				static_cast<uint32>(Flat.SemanticFunctions.Num()));
		}

		if (!Flat.Calls.IsEmpty())
		{
			TablesOut += TEXT(
				"struct FRawDiagCall {\n"
				"\tuint32 CallerIdx; uint32 CalleeIdx; uint32 ExprIdx; uint32 SrcFlags;\n"
				"\tFAngelscriptJITLibraryDiagnosticSource ProcSrc; FAngelscriptJITLibraryDiagnosticSource AuthSrc; FAngelscriptJITLibraryDiagnosticSource GenSrc;\n"
				"\tconst TCHAR* TargetKind; const TCHAR* Disposition; const TCHAR* CalleeReason; const TCHAR* CalleeDetail;\n"
				"\tFAngelscriptJITLibraryDiagnosticSource CalleeSrc; uint32 bLinkVal; const TCHAR* LinkVal; const TCHAR* LinkValDetail;\n"
				"\tconst TCHAR* CanonDecl; uint32 EmittedRoute; const TCHAR* EmittedCallee; const TCHAR* DllCore;\n"
				"\tconst TCHAR* MetaSym; const TCHAR* RegTarget; const TCHAR* DirectSym; uint32 TargetKeyIdx; uint32 AbiIdx; int32 RefSlotIdx;\n"
				"};\n");
			TablesOut += FString::Printf(TEXT(
				"static constexpr FRawDiagCall GRawDiagCalls[%d] = {\n"),
				Flat.Calls.Num());
			for (int32 Index = 0; Index < Flat.Calls.Num(); ++Index)
			{
				const auto& C = Flat.Calls[Index];
				TablesOut += FString::Printf(TEXT(
					"\t{%u, %u, %u, %u, %s, %s, %s, TEXT(\"%s\"), TEXT(\"%s\"), TEXT(\"%s\"), TEXT(\"%s\"), %s, %u, TEXT(\"%s\"), TEXT(\"%s\"), TEXT(\"%s\"), %u, TEXT(\"%s\"), TEXT(\"%s\"), TEXT(\"%s\"), TEXT(\"%s\"), TEXT(\"%s\"), %u, %u, %d},\n"),
					HashPool.Intern(C.CallerFunctionKey.Hash),
					HashPool.Intern(C.CalleeFunctionKey.Hash),
					C.ExpressionIndex,
					static_cast<uint32>(C.SourceFlags),
					*DiagnosticSourceExpression(C.ProcessedSource),
					*DiagnosticSourceExpression(C.AuthoredSource),
					*DiagnosticSourceExpression(C.GeneratedSource),
					*EscapeJson(C.TargetKind),
					*EscapeJson(C.Disposition),
					*EscapeJson(C.CalleeEligibilityReason),
					*EscapeJson(C.CalleeEligibilityDetail),
					*DiagnosticSourceExpression(C.CalleeEligibilitySource),
					C.bHasNativeLinkageValidation,
					*EscapeJson(C.NativeLinkageValidation),
					*EscapeJson(C.NativeLinkageValidationDetail),
					*EscapeJson(C.CanonicalDeclaration),
					static_cast<uint32>(C.EmittedRoute),
					*EscapeJson(C.EmittedCppCallee),
					*EscapeJson(C.RuntimeDllCore),
					*EscapeJson(C.MetadataRowSymbol),
					*EscapeJson(C.RegisteredTarget),
					*EscapeJson(C.DirectCppSymbol),
					HashPool.Intern(C.StableTargetKey),
					HashPool.Intern(C.ExpectedAbi),
					C.ReferenceSlotIndex);
			}
			TablesOut += TEXT("};\n");
			UnpackOut += FString::Printf(TEXT(
				"\tstatic FAngelscriptJITLibraryTypedCallDiagnostic GDiagnosticCalls[%d];\n"
				"\tfor (uint32 i = 0; i < %u; ++i)\n\t{\n"
				"\t\tconst FRawDiagCall& R = GRawDiagCalls[i];\n"
				"\t\tGDiagnosticCalls[i] = {sizeof(FAngelscriptJITLibraryTypedCallDiagnostic), {ASJIT_H(R.CallerIdx)}, {ASJIT_H(R.CalleeIdx)}, R.ExprIdx, static_cast<EAngelscriptJITLibraryDiagnosticSourceFlags>(R.SrcFlags), R.ProcSrc, R.AuthSrc, R.GenSrc, R.TargetKind, R.Disposition, R.CalleeReason, R.CalleeDetail, R.CalleeSrc, R.bLinkVal, R.LinkVal, R.LinkValDetail, R.CanonDecl, static_cast<EAngelscriptJITNativeCallSiteRoute>(R.EmittedRoute), R.EmittedCallee, R.DllCore, R.MetaSym, R.RegTarget, R.DirectSym, ASJIT_H(R.TargetKeyIdx), ASJIT_H(R.AbiIdx), R.RefSlotIdx};\n"
				"\t}\n"),
				Flat.Calls.Num(),
				static_cast<uint32>(Flat.Calls.Num()));
		}

		if (!Flat.BackendAttempts.IsEmpty())
		{
			TablesOut += TEXT(
				"struct FRawDiagAttempt {\n"
				"\tconst TCHAR* BackendId; const TCHAR* Disposition; const TCHAR* Detail; uint32 Flags;\n"
				"\tconst TCHAR* FallbackReason; const TCHAR* TypedDetail; FAngelscriptJITLibraryDiagnosticSource ProcSrc;\n"
				"\tint32 PrimarySemIdx; uint32 SemStart; uint32 SemCount; uint32 CallStart; uint32 CallCount;\n"
				"\tuint32 ReqCaps; uint32 AvailCaps; uint32 ReqIdIdx; uint32 AvailIdIdx;\n"
				"\tconst TCHAR* ProfileKind; const TCHAR* ExCtrl; const TCHAR* ExPayload; uint32 bRecGuard;\n"
				"};\n");
			TablesOut += FString::Printf(TEXT(
				"static constexpr FRawDiagAttempt GRawDiagAttempts[%d] = {\n"),
				Flat.BackendAttempts.Num());
			for (int32 Index = 0; Index < Flat.BackendAttempts.Num(); ++Index)
			{
				const auto& A = Flat.BackendAttempts[Index];
				TablesOut += FString::Printf(TEXT(
					"\t{TEXT(\"%s\"), TEXT(\"%s\"), TEXT(\"%s\"), %u, TEXT(\"%s\"), TEXT(\"%s\"), %s, %d, %u, %u, %u, %u, %u, %u, %u, %u, TEXT(\"%s\"), TEXT(\"%s\"), TEXT(\"%s\"), %u},\n"),
					*EscapeJson(A.BackendId),
					*EscapeJson(A.Disposition),
					*EscapeJson(A.Detail),
					static_cast<uint32>(A.Flags),
					*EscapeJson(A.FallbackReason),
					*EscapeJson(A.TypedDetail),
					*DiagnosticSourceExpression(A.ProcessedSource),
					A.PrimarySemanticFunctionIndex,
					A.SemanticFunctionStart,
					A.SemanticFunctionCount,
					A.CallStart,
					A.CallCount,
					static_cast<uint32>(A.RequiredCapabilities),
					static_cast<uint32>(A.AvailableCapabilities),
					HashPool.Intern(A.ExecutionRequirementsIdentity),
					HashPool.Intern(A.AvailableCapabilityProfileIdentity),
					*EscapeJson(A.ProfileKind),
					*EscapeJson(A.ExceptionControlState),
					*EscapeJson(A.ExceptionPayloadState),
					A.bRecursionGuardAvailable);
			}
			TablesOut += TEXT("};\n");
			UnpackOut += FString::Printf(TEXT(
				"\tstatic FAngelscriptJITLibraryBackendAttemptDiagnostic GDiagnosticBackendAttempts[%d];\n"
				"\tfor (uint32 i = 0; i < %u; ++i)\n\t{\n"
				"\t\tconst FRawDiagAttempt& R = GRawDiagAttempts[i];\n"
				"\t\tGDiagnosticBackendAttempts[i] = {sizeof(FAngelscriptJITLibraryBackendAttemptDiagnostic), R.BackendId, R.Disposition, R.Detail, static_cast<EAngelscriptJITLibraryDiagnosticAttemptFlags>(R.Flags), R.FallbackReason, R.TypedDetail, R.ProcSrc, R.PrimarySemIdx, R.SemStart, R.SemCount, R.CallStart, R.CallCount, static_cast<EAngelscriptJITExecutionCapability>(R.ReqCaps), static_cast<EAngelscriptJITExecutionCapability>(R.AvailCaps), ASJIT_H(R.ReqIdIdx), ASJIT_H(R.AvailIdIdx), R.ProfileKind, R.ExCtrl, R.ExPayload, R.bRecGuard};\n"
				"\t}\n"),
				Flat.BackendAttempts.Num(),
				static_cast<uint32>(Flat.BackendAttempts.Num()));
		}

		if (!Flat.Functions.IsEmpty())
		{
			TablesOut += TEXT(
				"struct FRawDiagFn {\n"
				"\tuint32 FnKeyIdx; const TCHAR* ActualBackendId; const TCHAR* Disposition; const TCHAR* Detail; uint32 AttemptStart; uint32 AttemptCount;\n"
				"};\n");
			TablesOut += FString::Printf(TEXT(
				"static constexpr FRawDiagFn GRawDiagFns[%d] = {\n"),
				Flat.Functions.Num());
			for (int32 Index = 0; Index < Flat.Functions.Num(); ++Index)
			{
				const auto& F = Flat.Functions[Index];
				TablesOut += FString::Printf(TEXT(
					"\t{%u, TEXT(\"%s\"), TEXT(\"%s\"), TEXT(\"%s\"), %u, %u},\n"),
					HashPool.Intern(F.FunctionKey.Hash),
					*EscapeJson(F.ActualBackendId),
					*EscapeJson(F.Disposition),
					*EscapeJson(F.Detail),
					F.BackendAttemptStart,
					F.BackendAttemptCount);
			}
			TablesOut += TEXT("};\n");
			UnpackOut += FString::Printf(TEXT(
				"\tstatic FAngelscriptJITLibraryFunctionDiagnostic GDiagnosticFunctions[%d];\n"
				"\tfor (uint32 i = 0; i < %u; ++i)\n\t{\n"
				"\t\tconst FRawDiagFn& R = GRawDiagFns[i];\n"
				"\t\tGDiagnosticFunctions[i] = {sizeof(FAngelscriptJITLibraryFunctionDiagnostic), {ASJIT_H(R.FnKeyIdx)}, R.ActualBackendId, R.Disposition, R.Detail, R.AttemptStart, R.AttemptCount};\n"
				"\t}\n"),
				Flat.Functions.Num(),
				static_cast<uint32>(Flat.Functions.Num()));
		}

		const FAngelscriptJITLibraryDiagnostics& D = Flat.View;
		UnpackOut += FString::Printf(TEXT(
			"\tstatic const FAngelscriptJITLibraryDiagnostics GProviderDiagnostics = {sizeof(FAngelscriptJITLibraryDiagnostics), %u, ASJIT_H(%u), TEXT(\"%s\"), TEXT(\"%s\"), TEXT(\"%s\"), %s, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, TEXT(\"%s\"), %s, %u, %s, %u, %s, %u, %s, %u};\n"),
			D.SchemaRevision,
			HashPool.Intern(D.DiagnosticDigest),
			*EscapeJson(D.RequestKind),
			*EscapeJson(D.RequestedBackendId),
			*EscapeJson(D.CaptureState),
			Flat.FallbackChain.IsEmpty() ? TEXT("nullptr") : TEXT("GDiagnosticFallbackChain"),
			D.FallbackChainCount,
			D.SourceCompilePassCount,
			D.CompiledModuleCount,
			D.CompiledFunctionCount,
			D.CompiledTypeCount,
			D.CompiledGlobalCount,
			D.CompiledDescriptorCount,
			D.CompiledDependencyCount,
			D.CompiledExternalNativeCallCount,
			D.EmitModuleCount,
			D.bHasVerifiedCanonicalAST,
			*EscapeJson(D.TaskError),
			Flat.Functions.IsEmpty() ? TEXT("nullptr") : TEXT("GDiagnosticFunctions"),
			D.FunctionCount,
			Flat.BackendAttempts.IsEmpty() ? TEXT("nullptr") : TEXT("GDiagnosticBackendAttempts"),
			D.BackendAttemptCount,
			Flat.SemanticFunctions.IsEmpty() ? TEXT("nullptr") : TEXT("GDiagnosticSemanticFunctions"),
			D.SemanticFunctionCount,
			Flat.Calls.IsEmpty() ? TEXT("nullptr") : TEXT("GDiagnosticCalls"),
			D.CallCount);
	}

	static FString BuildProviderSource(
		const FAngelscriptJITGenerationRequest& Request,
		const FAngelscriptJITGenerationOutput& Output)
	{
		FString Source = FString(OwnershipPrefix)
			+ TEXT("provider-source\n")
			+ TEXT("#include \"Library.generated.h\"\n\n");
		if (Output.Diagnostics.IsSet())
		{
			Source += TEXT(
				"#include \"StaticJIT/AngelscriptJITLibraryDiagnostics.h\"\n\n");
		}
		Source += Request.ProviderSourcePreamble;
		if (!Request.ProviderSourcePreamble.IsEmpty()
			&& !Request.ProviderSourcePreamble.EndsWith(TEXT("\n")))
		{
			Source += TEXT("\n");
		}
		if (!Request.CppNamespace.IsEmpty())
		{
			Source += FString::Printf(TEXT("namespace %s\n{\n"), *Request.CppNamespace);
		}
		for (const FAngelscriptJITGeneratedFunction& Function : Output.Functions)
		{
			if (Function.bHasVMEntry)
			{
				Source += FString::Printf(
					TEXT("extern void %s(FScriptExecution&, asDWORD*, asQWORD*);\n"),
					*Function.VMEntrySymbol);
			}
			if (Function.bHasRawEntry)
			{
				if (!Function.RawEntryDeclaration.IsEmpty())
				{
					Source += TEXT("extern ") + Function.RawEntryDeclaration;
					if (!Source.EndsWith(TEXT(";")))
					{
						Source += TEXT(";");
					}
					Source += TEXT("\n");
				}
				else
				{
					Source += FString::Printf(TEXT("extern void %s();\n"),
						*Function.RawEntrySymbol);
				}
			}
			if (Function.bHasParmsEntry)
			{
				Source += FString::Printf(
					TEXT("extern void %s(FScriptExecution&, void*, void*);\n"),
					*Function.ParmsEntrySymbol);
			}
		}
		FProviderHashPool HashPool;
		FString Tables;
		FString Unpack;

		// Flatten all ReferenceSlots into one static constexpr table
		int32 TotalRefSlots = 0;
		for (const FAngelscriptJITGeneratedFunction& Function : Output.Functions)
		{
			TotalRefSlots += Function.ReferenceSlots.Num();
		}
		if (TotalRefSlots > 0)
		{
			Tables += TEXT(
				"struct FRawRefSlot { uint32 SlotIdx; uint32 Flags; uint8 Kind; uint32 KeyIdx; uint32 AbiIdx; };\n");
			Tables += FString::Printf(
				TEXT("static constexpr FRawRefSlot GRawRefSlots[%d] = {\n"), TotalRefSlots);
			for (const FAngelscriptJITGeneratedFunction& Function : Output.Functions)
			{
				for (const FAngelscriptJITReferenceSlot& Slot : Function.ReferenceSlots)
				{
					Tables += FString::Printf(
						TEXT("\t{%u, %u, %u, %u, %u},\n"),
						Slot.SlotIndex,
						static_cast<uint32>(Slot.Flags),
						static_cast<uint8>(Slot.Reference.Kind),
						HashPool.Intern(Slot.Reference.StableKey),
						HashPool.Intern(Slot.Reference.ExpectedAbi));
				}
			}
			Tables += TEXT("};\n");
			Unpack += FString::Printf(TEXT(
				"\tstatic FAngelscriptJITReferenceSlot GRefSlots[%d];\n"
				"\tfor (uint32 i = 0; i < %u; ++i)\n\t{\n"
				"\t\tconst FRawRefSlot& R = GRawRefSlots[i];\n"
				"\t\tGRefSlots[i] = {sizeof(FAngelscriptJITReferenceSlot), R.SlotIdx, static_cast<EAngelscriptJITReferenceSlotFlags>(R.Flags), 0, {static_cast<EAngelscriptArtifactReferenceKind>(R.Kind), ASJIT_H(R.KeyIdx), ASJIT_H(R.AbiIdx)}};\n"
				"\t}\n"),
				TotalRefSlots, static_cast<uint32>(TotalRefSlots));
		}

		// Flatten all NativeCallSites into one static constexpr table
		int32 TotalCallSites = 0;
		for (const FAngelscriptJITGeneratedFunction& Function : Output.Functions)
		{
			TotalCallSites += Function.NativeCallSites.Num();
		}
		if (TotalCallSites > 0)
		{
			Tables += TEXT(
				"struct FRawCallSite {\n"
				"\tint32 SiteIdx; uint32 Route; const TCHAR* CanonDecl; const TCHAR* Callee; const TCHAR* DllCore;\n"
				"\tconst TCHAR* MetaSym; const TCHAR* RegTarget; uint32 KeyIdx; uint32 AbiIdx; int32 RefSlotIdx;\n"
				"};\n");
			Tables += FString::Printf(
				TEXT("static constexpr FRawCallSite GRawCallSites[%d] = {\n"), TotalCallSites);
			for (const FAngelscriptJITGeneratedFunction& Function : Output.Functions)
			{
				for (int32 CallSiteIndex = 0; CallSiteIndex < Function.NativeCallSites.Num(); ++CallSiteIndex)
				{
					const FAngelscriptJITGenerationNativeCallSite& CallSite = Function.NativeCallSites[CallSiteIndex];
					const FString RuntimeCoreExpression =
						CallSite.RuntimeDllCore.IsEmpty()
							? TEXT("nullptr")
							: FString::Printf(TEXT("TEXT(\"%s\")"), *EscapeJson(CallSite.RuntimeDllCore));
					const FString MetadataRowExpression =
						CallSite.MetadataRowSymbol.IsEmpty()
							? TEXT("nullptr")
							: FString::Printf(TEXT("TEXT(\"%s\")"), *EscapeJson(CallSite.MetadataRowSymbol));
					Tables += FString::Printf(TEXT(
						"\t{%d, %u, TEXT(\"%s\"), TEXT(\"%s\"), %s, %s, TEXT(\"%s\"), %u, %u, %d},\n"),
						CallSiteIndex,
						static_cast<uint32>(CallSite.Route),
						*EscapeJson(CallSite.CanonicalDeclaration),
						*EscapeJson(CallSite.EmittedCppCallee),
						*RuntimeCoreExpression,
						*MetadataRowExpression,
						*EscapeJson(CallSite.RegisteredTarget),
						HashPool.Intern(CallSite.StableTargetKey),
						HashPool.Intern(CallSite.ExpectedAbi),
						CallSite.ReferenceSlotIndex);
				}
			}
			Tables += TEXT("};\n");
			Unpack += FString::Printf(TEXT(
				"\tstatic FAngelscriptJITNativeCallSite GCallSites[%d];\n"
				"\tfor (uint32 i = 0; i < %u; ++i)\n\t{\n"
				"\t\tconst FRawCallSite& R = GRawCallSites[i];\n"
				"\t\tGCallSites[i] = {sizeof(FAngelscriptJITNativeCallSite), R.SiteIdx, static_cast<EAngelscriptJITNativeCallSiteRoute>(R.Route), R.CanonDecl, R.Callee, R.DllCore, R.MetaSym, R.RegTarget, ASJIT_H(R.KeyIdx), ASJIT_H(R.AbiIdx), R.RefSlotIdx, 0};\n"
				"\t}\n"),
				TotalCallSites, static_cast<uint32>(TotalCallSites));
		}

		AppendProviderDiagnosticsTables(Tables, Unpack, Output, HashPool);

		int32 SemanticDependencyCount = 0;
		for (const FAngelscriptJITGeneratedFunction& Function : Output.Functions)
		{
			SemanticDependencyCount += Function.SemanticDependencies.Num();
		}
		if (SemanticDependencyCount > 0)
		{
			Tables += TEXT(
				"struct FRawSemDep { uint32 RowIdx; uint32 Kind; uint32 TargetKind; uint32 Flags; uint32 KeyIdx; uint32 AbiIdx; uint32 ContentIdx; };\n");
			Tables += FString::Printf(
				TEXT("static constexpr FRawSemDep GRawSemDeps[%d] = {\n"), SemanticDependencyCount);
			int32 EmittedDependencyIndex = 0;
			for (const FAngelscriptJITGeneratedFunction& Function : Output.Functions)
			{
				for (const FAngelscriptArtifactSemanticDependency& Dependency : Function.SemanticDependencies)
				{
					FAngelscriptJITSemanticDependencyRow Row;
					FAngelscriptJITLibraryManifest::FillSemanticDependencyRow(
						Dependency,
						static_cast<uint32>(EmittedDependencyIndex),
						Row);
					Tables += FString::Printf(
						TEXT("\t{%u, %u, %u, %u, %u, %u, %u},\n"),
						Row.RowIndex,
						static_cast<uint32>(Row.Kind),
						static_cast<uint32>(Row.TargetKind),
						static_cast<uint32>(Row.Flags),
						HashPool.Intern(Row.TargetStableKey),
						HashPool.Intern(Row.ExpectedAbi),
						HashPool.Intern(Row.ExpectedContentOrValue));
					++EmittedDependencyIndex;
				}
			}
			Tables += TEXT("};\n");
			Unpack += FString::Printf(TEXT(
				"\tstatic FAngelscriptJITSemanticDependencyRow GSemanticDependencies[%d];\n"
				"\tfor (uint32 i = 0; i < %u; ++i)\n\t{\n"
				"\t\tconst FRawSemDep& R = GRawSemDeps[i];\n"
				"\t\tGSemanticDependencies[i] = {sizeof(FAngelscriptJITSemanticDependencyRow), R.RowIdx, static_cast<EAngelscriptArtifactSemanticDependencyKind>(R.Kind), static_cast<EAngelscriptArtifactReferenceKind>(R.TargetKind), static_cast<EAngelscriptJITSemanticDependencyFlags>(R.Flags), 0, ASJIT_H(R.KeyIdx), ASJIT_H(R.AbiIdx), ASJIT_H(R.ContentIdx)};\n"
				"\t}\n"),
				SemanticDependencyCount, static_cast<uint32>(SemanticDependencyCount));
		}

		const uint32 ProfileHashIdx = HashPool.Intern(Output.ArtifactProfile.Hash);
		const uint32 EnvHashIdx = HashPool.Intern(Output.NativeEnvironmentFingerprint);
		const uint32 ProviderIdIdx = HashPool.Intern(Output.ProviderId.Hash);
		const uint32 ProviderGenIdx = HashPool.Intern(Output.ProviderGeneration.Hash);
		const uint32 ArtifactDigestIdx = HashPool.Intern(Output.ArtifactSetDigest);

		if (!Output.Functions.IsEmpty())
		{
			Tables += TEXT(
				"struct FRawEntry {\n"
				"\tuint32 Flags; uint32 ModIdx; uint32 FnIdx; uint32 ExecIdx; uint32 DebugIdx; uint32 EntryAbiIdx;\n"
				"\tasJITFunction VM; asJITFunction_Raw Raw; asJITFunction_ParmsEntry Parms;\n"
				"\tuint32 RefStart; uint32 RefCount; uint32 CallStart; uint32 CallCount;\n"
				"\tuint32 AvailCaps; uint32 CapProfIdx; uint32 ReqTrig; uint32 SemStart; uint32 SemCount;\n"
				"};\n");
			Tables += FString::Printf(
				TEXT("static const FRawEntry GRawEntries[%d] = {\n"), Output.Functions.Num());
			uint32 RefCursor = 0;
			uint32 CallCursor = 0;
			for (int32 FunctionIndex = 0; FunctionIndex < Output.Functions.Num(); ++FunctionIndex)
			{
				const FAngelscriptJITGeneratedFunction& Function = Output.Functions[FunctionIndex];
				const FString VMExpression = Function.bHasVMEntry
					? TEXT("&") + Function.VMEntrySymbol : TEXT("nullptr");
				const FString RawExpression = Function.bHasRawEntry
					? TEXT("(asJITFunction_Raw)(void*)&") + Function.RawEntrySymbol : TEXT("nullptr");
				const FString ParmsExpression = Function.bHasParmsEntry
					? TEXT("&") + Function.ParmsEntrySymbol : TEXT("nullptr");
				const uint32 RefCount = static_cast<uint32>(Function.ReferenceSlots.Num());
				const uint32 CallCount = static_cast<uint32>(Function.NativeCallSites.Num());
				Tables += FString::Printf(
					TEXT("\t{%u, %u, %u, %u, %u, %u, %s, %s, %s, %u, %u, %u, %u, %u, %u, %u, %u, %u},\n"),
					static_cast<uint32>(Function.Flags),
					HashPool.Intern(Function.ModuleKey.Hash),
					HashPool.Intern(Function.FunctionKey.Hash),
					HashPool.Intern(Function.ExecutionHash),
					HashPool.Intern(Function.DebugHash),
					HashPool.Intern(Function.EntryAbiHash),
					*VMExpression,
					*RawExpression,
					*ParmsExpression,
					RefCursor,
					RefCount,
					CallCursor,
					CallCount,
					static_cast<uint32>(Function.AvailableExecutionCapabilities),
					HashPool.Intern(Function.ExecutionCapabilityProfileHash),
					static_cast<uint32>(Function.RuntimeExecutionRequirementTriggers),
					Function.SemanticDependencyStartIndex,
					Function.SemanticDependencyCount);
				RefCursor += RefCount;
				CallCursor += CallCount;
			}
			Tables += TEXT("};\n");
			Unpack += FString::Printf(TEXT(
				"\tstatic FAngelscriptJITArtifactEntry GEntries[%d];\n"
				"\tconst FAngelscriptHash256 ProfileHash = ASJIT_H(%u);\n"
				"\tconst FAngelscriptHash256 EnvHash = ASJIT_H(%u);\n"
				"\tfor (uint32 i = 0; i < %u; ++i)\n\t{\n"
				"\t\tconst FRawEntry& R = GRawEntries[i];\n"
				"\t\tGEntries[i] = {sizeof(FAngelscriptJITArtifactEntry), static_cast<EAngelscriptJITArtifactEntryFlags>(R.Flags), {ASJIT_H(R.ModIdx)}, {ASJIT_H(R.FnIdx)}, ASJIT_H(R.ExecIdx), ASJIT_H(R.DebugIdx), {ProfileHash}, ASJIT_H(R.EntryAbiIdx), EnvHash, {R.VM, R.Raw, R.Parms}, %s, R.RefCount, %s, R.CallCount, 0, static_cast<EAngelscriptJITExecutionCapability>(R.AvailCaps), ASJIT_H(R.CapProfIdx), static_cast<EAngelscriptJITExecutionCapability>(R.ReqTrig), R.SemStart, R.SemCount};\n"
				"\t}\n"),
				Output.Functions.Num(),
				ProfileHashIdx,
				EnvHashIdx,
				static_cast<uint32>(Output.Functions.Num()),
				TotalRefSlots > 0 ? TEXT("R.RefCount > 0 ? &GRefSlots[R.RefStart] : nullptr") : TEXT("nullptr"),
				TotalCallSites > 0 ? TEXT("R.CallCount > 0 ? &GCallSites[R.CallStart] : nullptr") : TEXT("nullptr"));
		}

		Source += TEXT("\n");
		HashPool.AppendPoolDefinition(Source);
		Source += TEXT("static inline FAngelscriptHash256 ASJIT_H(uint32 Idx)\n{\n\treturn Idx == 0 ? FAngelscriptHash256{} : FAngelscriptHash256{FBlake3Hash(GHashPool[Idx])};\n}\n\n");
		Source += Tables;
		Source += TEXT("\nstatic FAngelscriptJITLibraryView BuildGeneratedAngelscriptJITLibraryView()\n{\n");
		Source += Unpack;
		Source += TEXT("\treturn\n\t{\n");
		Source += TEXT("\t\tsizeof(FAngelscriptJITLibraryView),\n");
		Source += FString::Printf(TEXT("\t\t%u,\n"), FAngelscriptJITLibraryAbi::Revision);
		Source += FString::Printf(TEXT("\t\t{ASJIT_H(%u)},\n"), ProviderIdIdx);
		Source += FString::Printf(TEXT("\t\t{ASJIT_H(%u)},\n"), ProviderGenIdx);
		Source += FString::Printf(TEXT("\t\tASJIT_H(%u),\n"), ArtifactDigestIdx);
		Source += FString::Printf(TEXT("\t\t{ASJIT_H(%u)},\n"), ProfileHashIdx);
		Source += FString::Printf(TEXT("\t\tASJIT_H(%u),\n"), EnvHashIdx);
		Source += FString::Printf(TEXT("\t\tTEXT(\"%s\"),\n"), *EscapeJson(Request.ProviderName));
		Source += FString::Printf(TEXT("\t\tTEXT(\"%s\"),\n"), *EscapeJson(Request.OwnerModuleName));
		Source += Output.Functions.IsEmpty() ? TEXT("\t\tnullptr,\n") : TEXT("\t\tGEntries,\n");
		Source += FString::Printf(TEXT("\t\t%u,\n"), Output.Functions.Num());
		Source += Output.Diagnostics.IsSet() ? TEXT("\t\t&GProviderDiagnostics,\n") : TEXT("\t\tnullptr,\n");
		Source += SemanticDependencyCount > 0 ? TEXT("\t\tGSemanticDependencies,\n") : TEXT("\t\tnullptr,\n");
		Source += FString::Printf(TEXT("\t\t%u\n"), static_cast<uint32>(SemanticDependencyCount));
		Source += TEXT("\t};\n}\n\n");
		Source += TEXT("FAngelscriptJITLibraryView GetGeneratedAngelscriptJITLibraryView()\n{\n");
		Source += TEXT("\tstatic const FAngelscriptJITLibraryView GView = BuildGeneratedAngelscriptJITLibraryView();\n");
		Source += TEXT("\treturn GView;\n}\n");
		if (!Request.CppNamespace.IsEmpty())
		{
			Source += FString::Printf(TEXT("} // namespace %s\n"), *Request.CppNamespace);
		}
		return Source;
	}

	static FString BuildOwnedFileInventory(
		const FAngelscriptJITGenerationOutput& Output)
	{
		FString Json = TEXT("{\n");
		Json += FString::Printf(TEXT("  \"ownershipRevision\": %u,\n"),
			FAngelscriptJITGeneration::OwnershipRevision);
		Json += FString::Printf(TEXT("  \"targetProfile\": \"%s\",\n"),
			FAngelscriptJITTargetProfiles::ToString(Output.TargetProfile));
		Json += FString::Printf(TEXT("  \"providerId\": \"%s\",\n"),
			*Output.ProviderId.Hash.ToHexString());
		Json += FString::Printf(TEXT("  \"providerGeneration\": \"%s\",\n"),
			*Output.ProviderGeneration.Hash.ToHexString());
		Json += TEXT("  \"files\": [\n");
		for (int32 Index = 0; Index < Output.OwnedFiles.Num(); ++Index)
		{
			Json += FString::Printf(TEXT("    \"%s\"%s\n"),
				*EscapeJson(Output.OwnedFiles[Index]),
				Index + 1 < Output.OwnedFiles.Num() ? TEXT(",") : TEXT(""));
		}
		Json += TEXT("  ]\n}\n");
		return Json;
	}
}

const TCHAR* FAngelscriptJITTargetProfiles::ToString(
	const EAngelscriptJITTargetProfile Profile)
{
	switch (Profile)
	{
	case EAngelscriptJITTargetProfile::EditorDevelopment:
		return TEXT("EditorDevelopment");
	case EAngelscriptJITTargetProfile::GameDevelopment:
		return TEXT("GameDevelopment");
	case EAngelscriptJITTargetProfile::GameShipping:
		return TEXT("GameShipping");
	case EAngelscriptJITTargetProfile::All:
		return TEXT("All");
	default:
		return TEXT("Invalid");
	}
}

bool FAngelscriptJITTargetProfiles::TryParse(
	const FStringView Value,
	EAngelscriptJITTargetProfile& OutProfile)
{
	OutProfile = EAngelscriptJITTargetProfile::Invalid;
	if (Value.Equals(TEXT("EditorDevelopment"), ESearchCase::IgnoreCase))
	{
		OutProfile = EAngelscriptJITTargetProfile::EditorDevelopment;
	}
	else if (Value.Equals(TEXT("GameDevelopment"), ESearchCase::IgnoreCase))
	{
		OutProfile = EAngelscriptJITTargetProfile::GameDevelopment;
	}
	else if (Value.Equals(TEXT("GameShipping"), ESearchCase::IgnoreCase))
	{
		OutProfile = EAngelscriptJITTargetProfile::GameShipping;
	}
	else if (Value.Equals(TEXT("All"), ESearchCase::IgnoreCase))
	{
		OutProfile = EAngelscriptJITTargetProfile::All;
	}
	return OutProfile != EAngelscriptJITTargetProfile::Invalid;
}

TOptional<FAngelscriptJITTargetProfileTraits>
FAngelscriptJITTargetProfiles::GetTraits(
	const EAngelscriptJITTargetProfile Profile)
{
	FAngelscriptJITTargetProfileTraits Traits;
	switch (Profile)
	{
	case EAngelscriptJITTargetProfile::EditorDevelopment:
		Traits.bEditor = true;
		Traits.bEditorOnlyData = true;
		Traits.bTest = true;
		Traits.bIncludeDevelopmentScripts = true;
		Traits.bIncludeEditorScripts = true;
		return Traits;
	case EAngelscriptJITTargetProfile::GameDevelopment:
		Traits.bTest = true;
		Traits.bUseCookedBindings = true;
		return Traits;
	case EAngelscriptJITTargetProfile::GameShipping:
		Traits.bRelease = true;
		Traits.bUseCookedBindings = true;
		return Traits;
	default:
		return {};
	}
}

FAngelscriptHash256
FAngelscriptJITTargetProfiles::BuildNativeEnvironmentFingerprint(
	const EAngelscriptJITTargetProfile Profile,
	const TConstArrayView<FString> CanonicalInputs)
{
	const TOptional<FAngelscriptJITTargetProfileTraits> Traits =
		GetTraits(Profile);
	if (!Traits.IsSet())
	{
		return {};
	}

	TArray<FString> SortedInputs(CanonicalInputs);
	SortedInputs.Sort([](const FString& Left, const FString& Right)
	{
		return FAngelscriptArtifactCanonicalWriter::
			CompareCanonicalUtf8Strings(Left, Right) < 0;
	});
	TArray<FString> UniqueInputs;
	UniqueInputs.Reserve(SortedInputs.Num());
	for (FString& Input : SortedInputs)
	{
		if (UniqueInputs.IsEmpty() || UniqueInputs.Last() != Input)
		{
			UniqueInputs.Add(MoveTemp(Input));
		}
	}

	FAngelscriptArtifactCanonicalWriter Writer(
		TEXT("jit-native-environment-v1"));
	Writer.WriteUInt32(FAngelscriptJITGeneration::SchemaRevision);
	Writer.WriteUInt32(FAngelscriptJITLibraryAbi::Revision);
	Writer.WriteString(ToString(Profile));
	Writer.WriteBool(Traits->bEditor);
	Writer.WriteBool(Traits->bEditorOnlyData);
	Writer.WriteBool(Traits->bRelease);
	Writer.WriteBool(Traits->bTest);
	Writer.WriteBool(Traits->bUseCookedBindings);
	Writer.WriteBool(Traits->bIncludeDevelopmentScripts);
	Writer.WriteBool(Traits->bIncludeEditorScripts);
	Writer.WriteUInt32(static_cast<uint32>(UniqueInputs.Num()));
	for (const FString& Input : UniqueInputs)
	{
		Writer.WriteString(Input);
	}
	return Writer.FinalizeHash();
}

FAngelscriptHash256
FAngelscriptJITTargetProfiles::BuildCurrentNativeEnvironmentFingerprint(
	const EAngelscriptJITTargetProfile Profile)
{
	const TOptional<FAngelscriptJITTargetProfileTraits> Traits =
		GetTraits(Profile);
	if (!Traits.IsSet())
	{
		return {};
	}

	// The commandlet generates all profiles inside an Editor process. Game
	// providers must therefore name the target platform family ("Windows"),
	// not the host executable flavor ("WindowsEditor"), so the generated
	// identity is identical to the one recomputed by the packaged process.
	const ANSICHAR* TargetPlatformName = Traits->bEditor
		? FPlatformProperties::PlatformName()
		: FPlatformProperties::IniPlatformName();
	const TArray<FString> NativeInputs = {
		FString::Printf(TEXT("Platform=%hs"),
			TargetPlatformName),
		FString::Printf(TEXT("PointerBits=%u"),
			static_cast<uint32>(sizeof(void*) * 8)),
		TEXT("Engine=") + FEngineVersion::Current().ToString(),
		Traits->bUseCookedBindings
			? TEXT("Bindings=Cooked") : TEXT("Bindings=Editor"),
	};
	return BuildNativeEnvironmentFingerprint(Profile, NativeInputs);
}

FString FAngelscriptJITGeneration::BuildSymbolPrefix(
	const FAngelscriptStableFunctionKey& FunctionKey,
	const FAngelscriptHash256& ExecutionHash)
{
	return FString::Printf(TEXT("ASJIT_%s_%s"),
		*FunctionKey.Hash.ToHexString(), *ExecutionHash.ToHexString());
}

FString FAngelscriptJITGeneration::BuildModuleSourceRelativePath(
	const FAngelscriptStableModuleKey& ModuleKey,
	const EAngelscriptJITTargetProfile TargetProfile)
{
	// Provider catalogs do not carry source paths. Keep this diagnostic-only
	// fallback readable and outside every emitted mount-derived directory.
	return FString::Printf(TEXT("Unmapped/Module.%s.%s.jit.cpp"),
		*ModuleKey.Hash.ToHexString().Left(8),
		FAngelscriptJITTargetProfiles::ToString(TargetProfile));
}

FAngelscriptHash256 FAngelscriptJITGeneration::BuildEntryAbiHash(
	const FStringView CanonicalDeclaration,
	const bool bHasVMEntry,
	const bool bHasRawEntry,
	const bool bHasParmsEntry)
{
	FAngelscriptArtifactCanonicalWriter Writer(TEXT("jit-entry-abi-v1"));
	Writer.WriteUInt32(FAngelscriptJITLibraryAbi::Revision);
	Writer.WriteString(CanonicalDeclaration);
	Writer.WriteBool(bHasVMEntry);
	Writer.WriteBool(bHasRawEntry);
	Writer.WriteBool(bHasParmsEntry);
	return Writer.FinalizeHash();
}

bool FAngelscriptJITGeneration::Generate(
	const FAngelscriptJITGenerationRequest& Request,
	FAngelscriptJITGenerationOutput& OutOutput,
	FString* OutError)
{
	using namespace AngelscriptJITGeneration_Private;
	OutOutput = {};
	auto Fail = [OutError](const FString& Error)
	{
		if (OutError != nullptr)
		{
			*OutError = Error;
		}
		return false;
	};
	if (!Request.ProviderId.IsValid())
	{
		return Fail(TEXT("JIT generation requires a non-zero ProviderId."));
	}
	if (!FAngelscriptJITTargetProfiles::GetTraits(
		Request.TargetProfile).IsSet())
	{
		return Fail(TEXT("JIT generation requires one concrete target profile."));
	}
	if (Request.ProviderName.IsEmpty() || Request.OwnerModuleName.IsEmpty())
	{
		return Fail(TEXT("JIT generation requires provider and owner module names."));
	}
	if (Request.ArtifactProfile.Hash.IsZero()
		|| Request.NativeEnvironmentFingerprint.IsZero())
	{
		return Fail(TEXT("JIT generation requires non-zero profile and environment identities."));
	}
	if (Request.Functions.IsEmpty())
	{
		return Fail(TEXT("JIT generation requires at least one function."));
	}
	if (Request.Modules.IsEmpty())
	{
		return Fail(TEXT("JIT generation requires at least one script module."));
	}

	TArray<FAngelscriptJITGenerationModule> Modules = Request.Modules;
	Modules.Sort(ModuleLess);
	for (int32 ModuleIndex = 0; ModuleIndex < Modules.Num(); ++ModuleIndex)
	{
		const FAngelscriptJITGenerationModule& Module = Modules[ModuleIndex];
		if (Module.ModuleKey.Hash.IsZero()
			|| Module.CanonicalModuleName.TrimStartAndEnd().IsEmpty()
			|| Module.VirtualSourcePath.TrimStartAndEnd().IsEmpty())
		{
			return Fail(FString::Printf(
				TEXT("Generated module %d has an incomplete stable identity."),
				ModuleIndex));
		}
		if (ModuleIndex > 0
			&& Module.ModuleKey == Modules[ModuleIndex - 1].ModuleKey)
		{
			return Fail(FString::Printf(
				TEXT("Duplicate generated module identity %s."),
				*Module.ModuleKey.Hash.ToHexString()));
		}
	}
	TArray<FString> ModuleSourceRelativePaths;
	FString ModulePathError;
	if (!BuildModuleSourceRelativePaths(
		Modules, Request.TargetProfile, Request.CppNamespace,
		ModuleSourceRelativePaths, ModulePathError))
	{
		return Fail(ModulePathError);
	}

	TArray<FAngelscriptJITGenerationFunction> Functions = Request.Functions;
	Functions.Sort(FunctionLess);
	OutOutput.TargetProfile = Request.TargetProfile;
	OutOutput.ProviderId = Request.ProviderId;
	OutOutput.ArtifactProfile = Request.ArtifactProfile;
	OutOutput.NativeEnvironmentFingerprint =
		Request.NativeEnvironmentFingerprint;

	TArray<TArray<FAngelscriptJITReferenceSlot>> DigestReferences;
	TArray<TArray<FAngelscriptJITNativeCallSite>> DigestNativeCallSites;
	TArray<FAngelscriptJITSemanticDependencyRow> DigestSemanticDependencies;
	TArray<FAngelscriptJITArtifactEntry> DigestEntries;
	TArray<FString> Implementations;
	TArray<uint32> ModuleFunctionCounts;
	DigestReferences.SetNum(Functions.Num());
	DigestNativeCallSites.SetNum(Functions.Num());
	DigestEntries.SetNum(Functions.Num());
	Implementations.SetNum(Functions.Num());
	ModuleFunctionCounts.SetNumZeroed(Modules.Num());
	for (int32 FunctionIndex = 0;
		FunctionIndex < Functions.Num();
		++FunctionIndex)
	{
		const FAngelscriptJITGenerationFunction& Function =
			Functions[FunctionIndex];
		if (FunctionIndex > 0
			&& Function.ModuleKey == Functions[FunctionIndex - 1].ModuleKey
			&& Function.FunctionKey == Functions[FunctionIndex - 1].FunctionKey)
		{
			return Fail(FString::Printf(
				TEXT("Duplicate generated function identity %s."),
				*Function.FunctionKey.Hash.ToHexString()));
		}
		if (Function.ModuleKey.Hash.IsZero()
			|| Function.FunctionKey.Hash.IsZero()
			|| Function.ExecutionHash.IsZero()
			|| Function.DebugHash.IsZero()
			|| Function.EntryAbiHash.IsZero()
			|| Function.CanonicalDeclaration.TrimStartAndEnd().IsEmpty()
			|| Function.SourceSection.TrimStartAndEnd().IsEmpty()
			|| Function.SourceLine == 0)
		{
			return Fail(FString::Printf(
				TEXT("Generated function %d has an incomplete stable identity: FunctionKey=%s Declaration='%s' Source='%s' Line=%u Column=%u."),
				FunctionIndex,
				*Function.FunctionKey.Hash.ToHexString(),
				*OneLineCommentValue(Function.CanonicalDeclaration),
				*OneLineCommentValue(Function.SourceSection),
				Function.SourceLine,
				Function.SourceColumn));
		}
		const bool bHasExecutionCapabilityProfile = EnumHasAnyFlags(
			Function.Flags,
			EAngelscriptJITArtifactEntryFlags::HasExecutionCapabilityProfile);
		const uint32 AvailableExecutionCapabilities = static_cast<uint32>(
			Function.AvailableExecutionCapabilities);
		const uint32 RuntimeExecutionRequirementTriggers =
			static_cast<uint32>(
				Function.RuntimeExecutionRequirementTriggers);
		if ((AvailableExecutionCapabilities
				& ~FAngelscriptJITExecutionCapabilityMask::All) != 0
			|| (RuntimeExecutionRequirementTriggers
				& ~FAngelscriptJITExecutionCapabilityMask::All) != 0
			|| (!bHasExecutionCapabilityProfile
				&& (AvailableExecutionCapabilities != 0
					|| RuntimeExecutionRequirementTriggers != 0))
			|| (bHasExecutionCapabilityProfile
				== Function.ExecutionCapabilityProfileHash.IsZero()))
		{
			return Fail(FString::Printf(TEXT(
				"Generated function %s has an invalid execution capability profile."),
				*Function.FunctionKey.Hash.ToHexString()));
		}
		const int32 ModuleIndex = Modules.IndexOfByPredicate(
			[ModuleKey = Function.ModuleKey](
				const FAngelscriptJITGenerationModule& Candidate)
			{
				return Candidate.ModuleKey == ModuleKey;
			});
		if (ModuleIndex == INDEX_NONE)
		{
			return Fail(FString::Printf(
				TEXT("Generated function %s names undeclared module %s."),
				*Function.FunctionKey.Hash.ToHexString(),
				*Function.ModuleKey.Hash.ToHexString()));
		}
		++ModuleFunctionCounts[ModuleIndex];
		if (!Function.bHasVMEntry && !Function.bHasRawEntry
			&& !Function.bHasParmsEntry)
		{
			return Fail(FString::Printf(
				TEXT("Generated function %s has no entry points."),
				*Function.FunctionKey.Hash.ToHexString()));
		}
		if ((Function.bHasVMEntry
				&& !Function.ImplementationTemplate.Contains(
					TEXT("{VM_ENTRY_COMMENT}")))
			|| (Function.bHasRawEntry
				&& !Function.ImplementationTemplate.Contains(
					TEXT("{RAW_ENTRY_COMMENT}")))
			|| (Function.bHasParmsEntry
				&& !Function.ImplementationTemplate.Contains(
					TEXT("{PARMS_ENTRY_COMMENT}"))))
		{
			return Fail(FString::Printf(
				TEXT("Generated function %s is missing an entry-point source comment placeholder."),
				*Function.FunctionKey.Hash.ToHexString()));
		}

		FAngelscriptJITGeneratedFunction& Generated =
			OutOutput.Functions.Emplace_GetRef();
		Generated.Flags = Function.Flags;
		Generated.ModuleKey = Function.ModuleKey;
		Generated.FunctionKey = Function.FunctionKey;
		Generated.ExecutionHash = Function.ExecutionHash;
		Generated.DebugHash = Function.DebugHash;
		Generated.EntryAbiHash = Function.EntryAbiHash;
		Generated.AvailableExecutionCapabilities =
			Function.AvailableExecutionCapabilities;
		Generated.ExecutionCapabilityProfileHash =
			Function.ExecutionCapabilityProfileHash;
		Generated.RuntimeExecutionRequirementTriggers =
			Function.RuntimeExecutionRequirementTriggers;
		Generated.bHasVMEntry = Function.bHasVMEntry;
		Generated.bHasRawEntry = Function.bHasRawEntry;
		Generated.bHasParmsEntry = Function.bHasParmsEntry;
		Generated.SymbolPrefix = BuildSymbolPrefix(
			Function.FunctionKey, Function.ExecutionHash);
		Generated.VMEntrySymbol = Function.VMEntrySymbol.IsEmpty()
			? Generated.SymbolPrefix + TEXT("_VM") : Function.VMEntrySymbol;
		Generated.RawEntrySymbol = Function.RawEntrySymbol.IsEmpty()
			? Generated.SymbolPrefix + TEXT("_Raw") : Function.RawEntrySymbol;
		Generated.ParmsEntrySymbol = Function.ParmsEntrySymbol.IsEmpty()
			? Generated.SymbolPrefix + TEXT("_Parms") : Function.ParmsEntrySymbol;
		Generated.RawEntryDeclaration = Function.RawEntryDeclaration;
		Generated.ModuleSourceRelativePath =
			ModuleSourceRelativePaths[ModuleIndex];
		Generated.CanonicalDeclaration = Function.CanonicalDeclaration;
		Generated.SourceSection = Function.SourceSection;
		Generated.SourceLine = Function.SourceLine;
		Generated.SourceColumn = Function.SourceColumn;

		TArray<FAngelscriptJITGenerationReference> References =
			Function.References;
		References.Sort(ReferenceLess);
		for (int32 ReferenceIndex = 0;
			ReferenceIndex < References.Num();
			++ReferenceIndex)
		{
			const FAngelscriptJITGenerationReference& Reference =
				References[ReferenceIndex];
			if (!Reference.Reference.IsValid()
				|| Reference.Reference.ExpectedAbi.IsZero())
			{
				return Fail(FString::Printf(
					TEXT("Generated function %s has invalid reference %d."),
					*Function.FunctionKey.Hash.ToHexString(),
					ReferenceIndex));
			}
			FAngelscriptJITReferenceSlot& Slot =
				Generated.ReferenceSlots.Emplace_GetRef();
			Slot.SlotIndex = static_cast<uint32>(ReferenceIndex);
			Slot.Flags = Reference.Flags;
			Slot.Reference = Reference.Reference;
		}
		DigestReferences[FunctionIndex] = Generated.ReferenceSlots;
		Generated.NativeCallSites = Function.NativeCallSites;
		DigestNativeCallSites[FunctionIndex].Reserve(
			Generated.NativeCallSites.Num());
		for (int32 CallSiteIndex = 0;
			CallSiteIndex < Generated.NativeCallSites.Num();
			++CallSiteIndex)
		{
			const FAngelscriptJITGenerationNativeCallSite& SourceCallSite =
				Generated.NativeCallSites[CallSiteIndex];
			FAngelscriptJITNativeCallSite& DigestCallSite =
				DigestNativeCallSites[FunctionIndex].Emplace_GetRef();
			DigestCallSite.CallSiteIndex =
				static_cast<uint32>(CallSiteIndex);
			DigestCallSite.Route = SourceCallSite.Route;
			DigestCallSite.CanonicalDeclaration =
				*SourceCallSite.CanonicalDeclaration;
			DigestCallSite.EmittedCppCallee =
				*SourceCallSite.EmittedCppCallee;
			DigestCallSite.RuntimeDllCore =
				SourceCallSite.RuntimeDllCore.IsEmpty()
					? nullptr : *SourceCallSite.RuntimeDllCore;
			DigestCallSite.MetadataRowSymbol =
				SourceCallSite.MetadataRowSymbol.IsEmpty()
					? nullptr : *SourceCallSite.MetadataRowSymbol;
			DigestCallSite.RegisteredTarget =
				*SourceCallSite.RegisteredTarget;
			DigestCallSite.StableTargetKey =
				SourceCallSite.StableTargetKey;
			DigestCallSite.ExpectedAbi = SourceCallSite.ExpectedAbi;
			DigestCallSite.ReferenceSlotIndex =
				SourceCallSite.ReferenceSlotIndex;
		}

		FAngelscriptJITArtifactEntry& DigestEntry =
			DigestEntries[FunctionIndex];
		DigestEntry.Flags = Generated.Flags;
		DigestEntry.ModuleKey = Generated.ModuleKey;
		DigestEntry.FunctionKey = Generated.FunctionKey;
		DigestEntry.ExecutionHash = Generated.ExecutionHash;
		DigestEntry.DebugHash = Generated.DebugHash;
		DigestEntry.ArtifactProfile = Request.ArtifactProfile;
		DigestEntry.EntryAbiHash = Generated.EntryAbiHash;
		DigestEntry.AvailableExecutionCapabilities =
			Generated.AvailableExecutionCapabilities;
		DigestEntry.ExecutionCapabilityProfileHash =
			Generated.ExecutionCapabilityProfileHash;
		DigestEntry.RuntimeExecutionRequirementTriggers =
			Generated.RuntimeExecutionRequirementTriggers;
		DigestEntry.NativeEnvironmentFingerprint =
			Request.NativeEnvironmentFingerprint;
		DigestEntry.EntryPoints.VMEntry = Generated.bHasVMEntry
			? &DigestVMEntry : nullptr;
		DigestEntry.EntryPoints.RawEntry = Generated.bHasRawEntry
			? &DigestRawEntry : nullptr;
		DigestEntry.EntryPoints.ParmsEntry = Generated.bHasParmsEntry
			? &DigestParmsEntry : nullptr;
		DigestEntry.ReferenceSlots = DigestReferences[FunctionIndex].GetData();
		DigestEntry.ReferenceSlotCount =
			DigestReferences[FunctionIndex].Num();
		DigestEntry.NativeCallSites =
			DigestNativeCallSites[FunctionIndex].GetData();
		DigestEntry.NativeCallSiteCount =
			DigestNativeCallSites[FunctionIndex].Num();

		const FAngelscriptJITSemanticDependencyCanonicalResult Canonical =
			FAngelscriptJITLibraryManifest::CanonicalizeSemanticDependencies(
				Function.SemanticDependencies);
		if (!Canonical.IsValid())
		{
			return Fail(FString::Printf(TEXT(
				"Generated function %s has invalid semantic dependencies (%u)."),
				*Function.FunctionKey.Hash.ToHexString(),
				static_cast<uint32>(Canonical.Code)));
		}
		Generated.SemanticDependencies = Canonical.Rows;
		Generated.SemanticDependencyStartIndex =
			static_cast<uint32>(DigestSemanticDependencies.Num());
		Generated.SemanticDependencyCount =
			static_cast<uint32>(Canonical.Rows.Num());
		for (int32 DependencyIndex = 0;
			DependencyIndex < Canonical.Rows.Num();
			++DependencyIndex)
		{
			FAngelscriptJITSemanticDependencyRow& Row =
				DigestSemanticDependencies.Emplace_GetRef();
			FAngelscriptJITLibraryManifest::FillSemanticDependencyRow(
				Canonical.Rows[DependencyIndex],
				static_cast<uint32>(DigestSemanticDependencies.Num() - 1),
				Row);
		}
		DigestEntry.SemanticDependencyStartIndex =
			Generated.SemanticDependencyStartIndex;
		DigestEntry.SemanticDependencyCount =
			Generated.SemanticDependencyCount;

		FString Implementation = Function.ImplementationTemplate;
		Implementation.ReplaceInline(TEXT("{SYMBOL_PREFIX}"),
			*Generated.SymbolPrefix, ESearchCase::CaseSensitive);
		Implementation.ReplaceInline(TEXT("{VM_SYMBOL}"),
			*Generated.VMEntrySymbol,
			ESearchCase::CaseSensitive);
		Implementation.ReplaceInline(TEXT("{RAW_SYMBOL}"),
			*Generated.RawEntrySymbol,
			ESearchCase::CaseSensitive);
		Implementation.ReplaceInline(TEXT("{PARMS_SYMBOL}"),
			*Generated.ParmsEntrySymbol,
			ESearchCase::CaseSensitive);
		Implementation.ReplaceInline(TEXT("{VM_ENTRY_COMMENT}"),
			*BuildEntryComment(Function, TEXT("VM")),
			ESearchCase::CaseSensitive);
		Implementation.ReplaceInline(TEXT("{RAW_ENTRY_COMMENT}"),
			*BuildEntryComment(Function, TEXT("Raw")),
			ESearchCase::CaseSensitive);
		Implementation.ReplaceInline(TEXT("{PARMS_ENTRY_COMMENT}"),
			*BuildEntryComment(Function, TEXT("Parms")),
			ESearchCase::CaseSensitive);
		Implementation = BuildFunctionMetadataBlock(Generated)
			+ Implementation;
		if (!Implementation.EndsWith(TEXT("\n")))
		{
			Implementation += TEXT("\n");
		}
		Implementations[FunctionIndex] = MoveTemp(Implementation);
	}

	TMap<FAngelscriptStableModuleKey, TArray<int32>> ModuleFunctionIndices;
	ModuleFunctionIndices.Reserve(Modules.Num());
	for (int32 FunctionIndex = 0; FunctionIndex < OutOutput.Functions.Num(); ++FunctionIndex)
	{
		ModuleFunctionIndices.FindOrAdd(OutOutput.Functions[FunctionIndex].ModuleKey).Add(FunctionIndex);
	}

	const TCHAR* const Guard = ProfileGuard(Request.TargetProfile);
	FString PreambleWithNamespace = Request.ModuleSourcePreamble;
	if (!Request.CppNamespace.IsEmpty())
	{
		const FString OpenNs = FString::Printf(TEXT("\nnamespace %s\n{\n"), *Request.CppNamespace);
		const int32 LastIncludeIdx = PreambleWithNamespace.Find(TEXT("#include"), ESearchCase::CaseSensitive, ESearchDir::FromEnd);
		if (LastIncludeIdx != INDEX_NONE)
		{
			const int32 LineEndIdx = PreambleWithNamespace.Find(TEXT("\n"), ESearchCase::CaseSensitive, ESearchDir::FromStart, LastIncludeIdx);
			if (LineEndIdx != INDEX_NONE)
			{
				PreambleWithNamespace.InsertAt(LineEndIdx + 1, OpenNs);
			}
			else
			{
				PreambleWithNamespace += OpenNs;
			}
		}
		else
		{
			PreambleWithNamespace += OpenNs;
		}
	}

	for (int32 ModuleIndex = 0; ModuleIndex < Modules.Num(); ++ModuleIndex)
	{
		if (ModuleFunctionCounts[ModuleIndex] == 0)
		{
			return Fail(FString::Printf(
				TEXT("Generated module %s owns no generated functions."),
				*Modules[ModuleIndex].ModuleKey.Hash.ToHexString()));
		}
	}

	OutOutput.Modules.SetNum(Modules.Num());
	TArray<FAngelscriptJITGeneratedFile> BuiltModuleFiles;
	BuiltModuleFiles.SetNum(Modules.Num());

	const bool bRunParallelModules = FAngelscriptThreadingPolicy::IsThreadingEnabled() && Modules.Num() >= 8;
	const EParallelForFlags ModuleParallelFlags = bRunParallelModules
		? EParallelForFlags::Unbalanced
		: EParallelForFlags::ForceSingleThread;

	ParallelFor(Modules.Num(), [&](int32 ModuleIndex)
	{
		FAngelscriptJITGeneratedModule& GeneratedModule = OutOutput.Modules[ModuleIndex];
		GeneratedModule.ModuleKey = Modules[ModuleIndex].ModuleKey;
		GeneratedModule.CanonicalModuleName = Modules[ModuleIndex].CanonicalModuleName;
		GeneratedModule.VirtualSourcePath = Modules[ModuleIndex].VirtualSourcePath;
		GeneratedModule.SourceRelativePath = ModuleSourceRelativePaths[ModuleIndex];
		GeneratedModule.FunctionCount = ModuleFunctionCounts[ModuleIndex];

		FAngelscriptJITGeneratedFile& ModuleSource = BuiltModuleFiles[ModuleIndex];
		ModuleSource.RelativePath = GeneratedModule.SourceRelativePath;
		ModuleSource.Kind = EAngelscriptJITGeneratedFileKind::ModuleSource;

		FString Content;
		const TArray<int32>* FnIndices = ModuleFunctionIndices.Find(GeneratedModule.ModuleKey);
		int32 EstimatedBytes = PreambleWithNamespace.Len() + Request.ModuleSourceFooter.Len() + 1024;
		if (FnIndices != nullptr)
		{
			for (int32 FunctionIndex : *FnIndices)
			{
				EstimatedBytes += Implementations[FunctionIndex].Len();
			}
		}
		Content.Reserve(EstimatedBytes);
		Content += OwnershipPrefix;
		Content += TEXT("module-source\n");
		Content += BuildModuleMetadataBlock(Request, GeneratedModule);
		Content += FString::Printf(TEXT("#if %s\n"), Guard);
		Content += PreambleWithNamespace;
		if (!PreambleWithNamespace.IsEmpty() && !PreambleWithNamespace.EndsWith(TEXT("\n")))
		{
			Content += TEXT("\n");
		}
		if (FnIndices != nullptr)
		{
			for (int32 FunctionIndex : *FnIndices)
			{
				Content += Implementations[FunctionIndex];
			}
		}
		if (!Request.CppNamespace.IsEmpty())
		{
			Content += TEXT("\n#ifdef SCRIPT_DEBUG_FILENAME\n#undef SCRIPT_DEBUG_FILENAME\n#endif\n");
			Content += FString::Printf(TEXT("} // namespace %s\n"), *Request.CppNamespace);
		}
		Content += Request.ModuleSourceFooter;
		if (!Request.ModuleSourceFooter.IsEmpty() && !Request.ModuleSourceFooter.EndsWith(TEXT("\n")))
		{
			Content += TEXT("\n");
		}
		Content += FString::Printf(TEXT("#endif // %s\n"), Guard);
		GeneratedModule.ContentHash = HashUtf8Content(Content);
		ModuleSource.Content = MoveTemp(Content);
	}, ModuleParallelFlags);

	OutOutput.Files.Reserve(OutOutput.Files.Num() + BuiltModuleFiles.Num());
	for (FAngelscriptJITGeneratedFile& BuiltFile : BuiltModuleFiles)
	{
		OutOutput.Files.Add(MoveTemp(BuiltFile));
	}

	OutOutput.ArtifactSetDigest =
		FAngelscriptJITLibraryManifest::BuildArtifactSetDigest(
			DigestEntries,
			DigestSemanticDependencies);
	FAngelscriptJITLibraryView DigestView;
	DigestView.ProviderId = Request.ProviderId;
	DigestView.ArtifactSetDigest = OutOutput.ArtifactSetDigest;
	DigestView.ArtifactProfile = Request.ArtifactProfile;
	DigestView.NativeEnvironmentFingerprint =
		Request.NativeEnvironmentFingerprint;
	DigestView.ProviderName = *Request.ProviderName;
	DigestView.OwnerModuleName = *Request.OwnerModuleName;
	DigestView.Entries = DigestEntries.GetData();
	DigestView.EntryCount = DigestEntries.Num();
	DigestView.SemanticDependencies = DigestSemanticDependencies.Num() > 0
		? DigestSemanticDependencies.GetData() : nullptr;
	DigestView.SemanticDependencyCount =
		static_cast<uint32>(DigestSemanticDependencies.Num());
	OutOutput.ProviderGeneration =
		FAngelscriptJITLibraryManifest::BuildProviderGeneration(DigestView);
	DigestView.ProviderGeneration = OutOutput.ProviderGeneration;
	FProviderDiagnosticFlatView DiagnosticFlatView;
	if (Request.TargetProfile != EAngelscriptJITTargetProfile::GameShipping
		&& Request.Diagnostics.IsSet())
	{
		FAngelscriptJITGenerationDiagnostics NormalizedDiagnostics;
		FString DiagnosticError;
		if (!NormalizeProviderDiagnostics(
			OutOutput.Functions,
			Request.Diagnostics.GetValue(),
			NormalizedDiagnostics,
			DiagnosticError))
		{
			return Fail(DiagnosticError);
		}
		OutOutput.Diagnostics = MoveTemp(NormalizedDiagnostics);
		if (!BuildProviderDiagnosticFlatView(
			OutOutput.Diagnostics.GetValue(),
			DiagnosticFlatView,
			DiagnosticError))
		{
			return Fail(DiagnosticError);
		}
		OutOutput.DiagnosticDigest =
			DiagnosticFlatView.View.DiagnosticDigest;
		DigestView.Diagnostics = &DiagnosticFlatView.View;
	}
	const FAngelscriptJITLibraryValidationResult DigestValidation =
		FAngelscriptJITLibraryManifest::Validate(DigestView);
	if (!DigestValidation.IsValid())
	{
		return Fail(FString::Printf(TEXT(
			"Generated Provider view failed validation: Code=%u Entry=%d Reference=%d NativeCallSite=%d DiagnosticFunction=%d DiagnosticAttempt=%d DiagnosticSemantic=%d DiagnosticCall=%d."),
			static_cast<uint32>(DigestValidation.Code),
			DigestValidation.EntryIndex,
			DigestValidation.ReferenceIndex,
			DigestValidation.NativeCallSiteIndex,
			DigestValidation.DiagnosticFunctionIndex,
			DigestValidation.DiagnosticAttemptIndex,
			DigestValidation.DiagnosticSemanticIndex,
			DigestValidation.DiagnosticCallIndex));
	}

	const FString ProviderCppFilename = Request.CppNamespace.IsEmpty()
		? TEXT("Library.generated.cpp")
		: FString::Printf(TEXT("%s.Library.generated.cpp"), *Request.CppNamespace);
	OutOutput.Files.Add({TEXT("Library.generated.h"),
		BuildProviderHeader(Request.CppNamespace),
		EAngelscriptJITGeneratedFileKind::ProviderHeader});
	OutOutput.Files.Add({ProviderCppFilename,
		BuildProviderSource(Request, OutOutput),
		EAngelscriptJITGeneratedFileKind::ProviderSource});
	OutOutput.Files.Add({TEXT("LibraryManifest.generated.json"),
		BuildManifestJson(Request, OutOutput),
		EAngelscriptJITGeneratedFileKind::ProviderManifest});
	OutOutput.Files.Add({TEXT("OwnedFiles.generated.json"), TEXT(""),
		EAngelscriptJITGeneratedFileKind::OwnedFileInventory});

	OutOutput.Files.Sort(FileLess);
	OutOutput.OwnedFiles.Reserve(OutOutput.Files.Num());
	for (const FAngelscriptJITGeneratedFile& File : OutOutput.Files)
	{
		OutOutput.OwnedFiles.Add(File.RelativePath);
	}
	FAngelscriptJITGeneratedFile* Inventory =
		OutOutput.Files.FindByPredicate([](const FAngelscriptJITGeneratedFile& File)
		{
			return File.Kind
				== EAngelscriptJITGeneratedFileKind::OwnedFileInventory;
		});
	check(Inventory != nullptr);
	Inventory->Content = BuildOwnedFileInventory(OutOutput);
	return true;
}

bool FAngelscriptJITGeneration::RefreshOwnedFileInventory(
	FAngelscriptJITGenerationOutput& InOutOutput,
	FString* OutError)
{
	auto Fail = [OutError](const FString& Message)
	{
		if (OutError != nullptr)
		{
			*OutError = Message;
		}
		return false;
	};

	FAngelscriptJITGeneratedFile* Inventory = nullptr;
	TSet<FString> SeenPaths;
	InOutOutput.OwnedFiles.Reset();
	for (FAngelscriptJITGeneratedFile& File : InOutOutput.Files)
	{
		FPaths::NormalizeFilename(File.RelativePath);
		if (File.RelativePath.IsEmpty()
			|| !FPaths::IsRelative(File.RelativePath)
			|| File.RelativePath == TEXT("..")
			|| File.RelativePath.StartsWith(TEXT("../"))
			|| File.RelativePath.Contains(TEXT("/../"))
			|| SeenPaths.Contains(File.RelativePath))
		{
			return Fail(
				TEXT("JIT owned-file inventory refresh found an invalid or duplicate path."));
		}
		SeenPaths.Add(File.RelativePath);
		InOutOutput.OwnedFiles.Add(File.RelativePath);
		if (File.Kind == EAngelscriptJITGeneratedFileKind::OwnedFileInventory)
		{
			if (Inventory != nullptr)
			{
				return Fail(
					TEXT("JIT owned-file inventory refresh found several inventory files."));
			}
			Inventory = &File;
		}
	}
	if (Inventory == nullptr)
	{
		return Fail(
			TEXT("JIT owned-file inventory refresh found no inventory file."));
	}
	InOutOutput.OwnedFiles.Sort(AngelscriptJITGeneration_Private::PathLess);
	Inventory->Content = AngelscriptJITGeneration_Private::
		BuildOwnedFileInventory(InOutOutput);
	if (OutError != nullptr)
	{
		OutError->Reset();
	}
	return true;
}

TArray<FString> FAngelscriptJITGeneration::FindRemovedOwnedFiles(
	const FAngelscriptJITGenerationOutput& Previous,
	const FAngelscriptJITGenerationOutput& Current)
{
	using namespace AngelscriptJITGeneration_Private;
	TSet<FString> CurrentFiles(Current.OwnedFiles);
	TArray<FString> Removed;
	for (const FString& PreviousFile : Previous.OwnedFiles)
	{
		if (!CurrentFiles.Contains(PreviousFile))
		{
			Removed.Add(PreviousFile);
		}
	}
	Removed.Sort(PathLess);
	return Removed;
}
