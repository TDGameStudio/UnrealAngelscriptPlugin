#include "ModuleCache/AngelscriptModuleCachePlanner.h"

#include "Core/AngelscriptThreadingPolicy.h"
#include "ModuleCache/AngelscriptModuleDescCodec.h"

#include "Async/ParallelFor.h"
#include "HAL/PlatformTime.h"

#include "StartAngelscriptHeaders.h"
#include "as_bytecode_image.h"
#include "as_bytecode_image_codec.h"
#include "as_bytecode_verifier.h"
#include "as_definitions.h"
#include "as_definitions_codec.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptfunction.h"
#include "as_typeinfo.h"
#include "EndAngelscriptHeaders.h"

namespace UE::Angelscript::ModuleCache
{
	namespace
	{
		FString ExtractShortSymbolName(const FString& RawName)
		{
			FString Work = RawName;
			// Strip parameter list if present (e.g. "Foo(int)" -> "Foo")
			int32 ParenIdx = INDEX_NONE;
			if (Work.FindChar(TEXT('('), ParenIdx))
			{
				Work.LeftInline(ParenIdx);
			}
			Work.TrimStartAndEndInline();
			// Take last token after whitespace (e.g. "int Foo" -> "Foo")
			int32 SpaceIdx = INDEX_NONE;
			if (Work.FindLastChar(TEXT(' '), SpaceIdx))
			{
				Work.RightChopInline(SpaceIdx + 1);
			}
			// Keep qualified name if namespace-qualified, also strip leading "::"
			while (Work.StartsWith(TEXT("::")))
			{
				Work.RightChopInline(2);
			}
			return Work;
		}

		void AddNameVariants(TSet<FString>& OutNames, const FString& Name)
		{
			const FString Cleaned = ExtractShortSymbolName(Name);
			if (Cleaned.IsEmpty())
			{
				return;
			}
			OutNames.Add(Cleaned);
			// Also add unqualified tail after last "::" to guard unqualified call sites.
			const int32 ScopeIdx = Cleaned.Find(TEXT("::"), ESearchCase::CaseSensitive, ESearchDir::FromEnd);
			if (ScopeIdx != INDEX_NONE && ScopeIdx + 2 < Cleaned.Len())
			{
				OutNames.Add(Cleaned.Mid(ScopeIdx + 2));
			}
		}

		void CollectTypeReference(
			const asCTypeInfo* TypeInfo,
			const asCDefinitions& SelfDefs,
			const TMap<const asCDefinitions*, FString>& DefsToModuleName,
			TSet<FString>& OutReferencedModules,
			TMap<asSStableKey, FString>& OutSymbolProviders,
			TSet<FString>& OutReferencedNames)
		{
			if (!TypeInfo)
			{
				return;
			}
			const asCDefinitions* OwnerDefs = TypeInfo->GetDefinitions();
			if (OwnerDefs && OwnerDefs != &SelfDefs)
			{
				if (const FString* ProviderName = DefsToModuleName.Find(OwnerDefs))
				{
					OutReferencedModules.Add(*ProviderName);
					const asSStableKey Key = TypeInfo->GetStableKey();
					if (!Key.IsZero())
					{
						OutSymbolProviders.Add(Key, *ProviderName);
					}
				}
			}
			if (TypeInfo->GetName() && TypeInfo->GetName()[0] != '\0')
			{
				const FString Ns = UTF8_TO_TCHAR(TypeInfo->GetNamespace());
				const FString Name = UTF8_TO_TCHAR(TypeInfo->GetName());
				AddNameVariants(OutReferencedNames, Ns.IsEmpty() ? Name : (Ns + TEXT("::") + Name));
			}
			if (const asCObjectType* Obj = CastToObjectType(const_cast<asCTypeInfo*>(TypeInfo)))
			{
				for (asUINT i = 0; i < Obj->templateSubTypes.GetLength(); ++i)
				{
					CollectTypeReference(
						Obj->templateSubTypes[i].GetTypeInfo(),
						SelfDefs,
						DefsToModuleName,
						OutReferencedModules,
						OutSymbolProviders,
						OutReferencedNames);
				}
			}
		}
	}

	TMap<FString, FModuleSourceGroup> FModuleCachePlanner::GroupSourcesByModule(
		const TArray<FAngelscriptSource>& Sources,
		const TMap<FString, FAngelscriptHash256>& SourceHashes,
		const TMap<FString, TPair<int64, int64>>* SourceFileStats)
	{
		TMap<FString, FModuleSourceGroup> Groups;
		for (int32 SrcIdx = 0; SrcIdx < Sources.Num(); ++SrcIdx)
		{
			const FAngelscriptSource& Source = Sources[SrcIdx];
			const FString ModuleName = !Source.ModuleName.IsEmpty()
				? Source.ModuleName
				: Source.VirtualPath.ToModuleName();
			FModuleSourceGroup& Group = Groups.FindOrAdd(ModuleName);
			Group.ModuleName = ModuleName;
			Group.SourceIndices.Add(SrcIdx);

			const FString HashKey = Source.AbsoluteFilename.IsEmpty()
				? Source.VirtualPath.ToString()
				: Source.AbsoluteFilename;
			FSourceFileHashEntry Entry;
			Entry.RelativePath = !Source.RelativeFilename.IsEmpty() ? Source.RelativeFilename : Source.Path;
			if (const FAngelscriptHash256* FoundHash = SourceHashes.Find(HashKey))
			{
				Entry.ContentHash = *FoundHash;
			}
			if (SourceFileStats != nullptr)
			{
				if (const TPair<int64, int64>* FoundStat = SourceFileStats->Find(HashKey))
				{
					Entry.FileSizeBytes = FoundStat->Key;
					Entry.MTimeTicks = FoundStat->Value;
				}
			}
			Group.SourceFileHashes.Add(MoveTemp(Entry));
		}

		for (TPair<FString, FModuleSourceGroup>& Pair : Groups)
		{
			Pair.Value.SourceIndices.Sort([&Sources](int32 A, int32 B)
			{
				return Sources[A].Path.Compare(Sources[B].Path, ESearchCase::CaseSensitive) < 0;
			});
			Pair.Value.SourceFileHashes.Sort([](const FSourceFileHashEntry& A, const FSourceFileHashEntry& B)
			{
				return A.RelativePath.Compare(B.RelativePath, ESearchCase::CaseSensitive) < 0;
			});
		}

		return Groups;
	}

	bool FModuleCachePlanner::DoesSourceMatchHeader(
		const FModuleSourceGroup& Group,
		const FModuleCacheHeader& Header)
	{
		if (Group.ModuleName != Header.ModuleName)
		{
			return false;
		}
		if (Group.SourceFileHashes.Num() != Header.SourceFileHashes.Num())
		{
			return false;
		}
		for (int32 i = 0; i < Group.SourceFileHashes.Num(); ++i)
		{
			if (Group.SourceFileHashes[i].RelativePath != Header.SourceFileHashes[i].RelativePath)
			{
				return false;
			}
			if (Group.SourceFileHashes[i].ContentHash != Header.SourceFileHashes[i].ContentHash)
			{
				return false;
			}
		}
		return true;
	}

	TSet<FString> FModuleCachePlanner::ComputeDeltaTopLevelNames(
		const TArray<FString>& OldNames,
		const TArray<FString>& NewNames)
	{
		TMap<FString, int32> OldCounts;
		for (const FString& N : OldNames)
		{
			OldCounts.FindOrAdd(N)++;
		}
		TMap<FString, int32> NewCounts;
		for (const FString& N : NewNames)
		{
			NewCounts.FindOrAdd(N)++;
		}

		TSet<FString> Delta;
		for (const TPair<FString, int32>& Pair : OldCounts)
		{
			const int32* NewCnt = NewCounts.Find(Pair.Key);
			if (!NewCnt || *NewCnt != Pair.Value)
			{
				AddNameVariants(Delta, Pair.Key);
			}
		}
		for (const TPair<FString, int32>& Pair : NewCounts)
		{
			if (!OldCounts.Contains(Pair.Key))
			{
				AddNameVariants(Delta, Pair.Key);
			}
		}
		return Delta;
	}

	bool FModuleCachePlanner::HasNameShadowingRisk(
		const FModuleCacheHeader& ConsumerHeader,
		const TSet<FString>& DeltaTopLevelNames)
	{
		if (DeltaTopLevelNames.IsEmpty())
		{
			return false;
		}
		for (const FString& RefName : ConsumerHeader.ReferencedSymbolNames)
		{
			if (DeltaTopLevelNames.Contains(RefName))
			{
				return true;
			}
		}
		for (const FString& OwnName : ConsumerHeader.TopLevelSymbolNames)
		{
			if (DeltaTopLevelNames.Contains(OwnName))
			{
				return true;
			}
			const int32 ScopeIdx = OwnName.Find(TEXT("::"), ESearchCase::CaseSensitive, ESearchDir::FromEnd);
			if (ScopeIdx != INDEX_NONE && ScopeIdx + 2 < OwnName.Len()
				&& DeltaTopLevelNames.Contains(OwnName.Mid(ScopeIdx + 2)))
			{
				return true;
			}
		}
		return false;
	}

	FStaticCachePlan FModuleCachePlanner::PlanStatic(
		const TMap<FString, FModuleSourceGroup>& CurrentModules,
		const FModuleCacheIndex& CachedIndex)
	{
		FStaticCachePlan Plan;

		// 1. Detect deleted modules and their removed top-level symbol names.
		for (const TPair<FString, FModuleCacheHeader>& Pair : CachedIndex.Modules)
		{
			if (!CurrentModules.Contains(Pair.Key))
			{
				Plan.DeletedModules.Add(Pair.Key);
				for (const FString& Sym : Pair.Value.TopLevelSymbolNames)
				{
					AddNameVariants(Plan.DeletedTopLevelNames, Sym);
				}
			}
		}

		// 2. Detect added modules and direct source-hash misses.
		TArray<FString> SortedCurrentNames;
		CurrentModules.GetKeys(SortedCurrentNames);
		SortedCurrentNames.Sort([](const FString& A, const FString& B)
		{
			return A.Compare(B, ESearchCase::CaseSensitive) < 0;
		});

		for (const FString& ModuleName : SortedCurrentNames)
		{
			const FModuleSourceGroup& Group = CurrentModules[ModuleName];
			const FModuleCacheHeader* CachedHeader = CachedIndex.Modules.Find(ModuleName);
			if (!CachedHeader)
			{
				Plan.AddedModules.Add(ModuleName);
				Plan.DirectMissModules.Add(ModuleName);
				continue;
			}
			if (CachedHeader->Compat != CachedIndex.Compat
				|| CachedHeader->FormatVersion != CurrentFormatVersion
				|| !DoesSourceMatchHeader(Group, *CachedHeader))
			{
				Plan.DirectMissModules.Add(ModuleName);
			}
		}

		// 3. Build cached dependency graph over CurrentModules for Kahn topological waves.
		TMap<FString, TSet<FString>> Deps;
		for (const FString& ModuleName : SortedCurrentNames)
		{
			TSet<FString>& ModDeps = Deps.Add(ModuleName);
			if (const FModuleCacheHeader* CachedHeader = CachedIndex.Modules.Find(ModuleName))
			{
				for (const FModuleDependencyRef& Dep : CachedHeader->ResolvedDependencies)
				{
					if (Dep.ModuleName != ModuleName && CurrentModules.Contains(Dep.ModuleName))
					{
						ModDeps.Add(Dep.ModuleName);
					}
				}
				for (const FString& Imp : CachedHeader->ExplicitImportedModules)
				{
					if (Imp != ModuleName && CurrentModules.Contains(Imp))
					{
						ModDeps.Add(Imp);
					}
				}
			}
		}

		TSet<FString> Placed;
		while (Placed.Num() < SortedCurrentNames.Num())
		{
			TArray<FString> Wave;
			for (const FString& ModuleName : SortedCurrentNames)
			{
				if (Placed.Contains(ModuleName))
				{
					continue;
				}
				bool bReady = true;
				for (const FString& DepName : Deps[ModuleName])
				{
					if (!Placed.Contains(DepName))
					{
						bReady = false;
						break;
					}
				}
				if (bReady)
				{
					Wave.Add(ModuleName);
				}
			}
			if (Wave.IsEmpty())
			{
				// Cycle in cached metadata: conservatively mark remaining modules as DirectMiss.
				for (const FString& ModuleName : SortedCurrentNames)
				{
					if (!Placed.Contains(ModuleName))
					{
						Plan.DirectMissModules.Add(ModuleName);
						Wave.Add(ModuleName);
					}
				}
			}
			for (const FString& ModuleName : Wave)
			{
				Placed.Add(ModuleName);
			}
			Plan.TopologicalWaves.Add(MoveTemp(Wave));
		}

		// 4. Classify non-DirectMiss modules into CleanCandidateHits vs EarlyCutoffCandidates
		//    in topological order.
		TSet<FString> AffectedOrMiss = Plan.DirectMissModules;
		for (const TArray<FString>& Wave : Plan.TopologicalWaves)
		{
			for (const FString& ModuleName : Wave)
			{
				if (Plan.DirectMissModules.Contains(ModuleName))
				{
					continue;
				}

				const FModuleCacheHeader* CachedHeader = CachedIndex.Modules.Find(ModuleName);
				if (!CachedHeader)
				{
					Plan.DirectMissModules.Add(ModuleName);
					AffectedOrMiss.Add(ModuleName);
					continue;
				}

				bool bDependsOnDeleted = false;
				bool bDependsOnAffected = false;
				for (const FModuleDependencyRef& Dep : CachedHeader->ResolvedDependencies)
				{
					if (Plan.DeletedModules.Contains(Dep.ModuleName))
					{
						bDependsOnDeleted = true;
						break;
					}
					if (AffectedOrMiss.Contains(Dep.ModuleName))
					{
						bDependsOnAffected = true;
					}
				}
				if (!bDependsOnDeleted)
				{
					for (const FString& Imp : CachedHeader->ExplicitImportedModules)
					{
						if (Plan.DeletedModules.Contains(Imp))
						{
							bDependsOnDeleted = true;
							break;
						}
						if (AffectedOrMiss.Contains(Imp))
						{
							bDependsOnAffected = true;
						}
					}
				}

				if (bDependsOnDeleted
					|| HasNameShadowingRisk(*CachedHeader, Plan.DeletedTopLevelNames))
				{
					Plan.DirectMissModules.Add(ModuleName);
					AffectedOrMiss.Add(ModuleName);
				}
				else if (bDependsOnAffected)
				{
					Plan.EarlyCutoffCandidates.Add(ModuleName);
					AffectedOrMiss.Add(ModuleName);
				}
				else
				{
					Plan.CleanCandidateHits.Add(ModuleName);
				}
			}
		}

		return Plan;
	}

	bool FModuleCachePlanner::CanModuleEarlyCutoff(
		const FModuleCacheHeader& ConsumerHeader,
		const TMap<FString, FModuleCacheHeader>& RecompiledHeaders,
		const TSet<FString>& DeletedModules,
		const TSet<FString>& AccumulatedDeltaTopLevelNames)
	{
		// 1. Deleted dependency check.
		for (const FModuleDependencyRef& Dep : ConsumerHeader.ResolvedDependencies)
		{
			if (DeletedModules.Contains(Dep.ModuleName))
			{
				return false;
			}
		}
		for (const FString& Imp : ConsumerHeader.ExplicitImportedModules)
		{
			if (DeletedModules.Contains(Imp))
			{
				return false;
			}
		}

		// 2. Negative-dependency guard for automatic cross-module visibility.
		if (HasNameShadowingRisk(ConsumerHeader, AccumulatedDeltaTopLevelNames))
		{
			return false;
		}

		// 3. Check every resolved upstream dependency that was actually recompiled.
		for (const FModuleDependencyRef& Dep : ConsumerHeader.ResolvedDependencies)
		{
			const FModuleCacheHeader* NewUpstream = RecompiledHeaders.Find(Dep.ModuleName);
			if (!NewUpstream)
			{
				continue;
			}

			// Fast path: upstream's canonical exported interface hash is completely unchanged.
			if (NewUpstream->ExportedInterfaceHash == Dep.ExportedInterfaceHash
				&& !Dep.ExportedInterfaceHash.IsZero())
			{
				continue;
			}

			// Fine-grained path: verify every consumed symbol from this upstream still exists
			// with the exact same ContractDigest.
			int32 CheckedSymbolsFromDep = 0;
			for (const FSymbolRequirementRef& Req : ConsumerHeader.SymbolRequirements)
			{
				if (Req.ProviderModuleName != Dep.ModuleName)
				{
					continue;
				}
				++CheckedSymbolsFromDep;
				const AS_NAMESPACE_QUALIFIER asSFingerprintDigest* NewContract =
					NewUpstream->ExportedSymbolContracts.Find(Req.SymbolKey);
				if (!NewContract || *NewContract != Req.ContractDigest)
				{
					return false;
				}
			}

			// If we had a dependency edge on Dep.ModuleName without any recorded symbol contracts,
			// stay 100% sound and recompile since ExportedInterfaceHash changed.
			if (CheckedSymbolsFromDep == 0)
			{
				return false;
			}
		}

		return true;
	}

	void FModuleCachePlanner::PreDecodeAndVerifyParallel(
		const FModuleCacheStore& Store,
		const TArray<FString>& ModuleNames,
		TMap<FString, FPreDecodedModuleArtifact>& OutDecoded,
		double& OutElapsedMs)
	{
		const double StartTime = FPlatformTime::Seconds();
		OutDecoded.Empty(ModuleNames.Num());
		if (ModuleNames.IsEmpty())
		{
			OutElapsedMs = 0.0;
			return;
		}

		TArray<FPreDecodedModuleArtifact> Results;
		Results.SetNum(ModuleNames.Num());

		auto DecodeOne = [&](int32 Index)
		{
			FPreDecodedModuleArtifact& Item = Results[Index];
			Item.ModuleName = ModuleNames[Index];
			Item.bValid = false;

			if (!Store.ReadArtifact(Item.ModuleName, Item.Artifact, &Item.bFromOverlay))
			{
				return;
			}
			if (!FModuleDescCodec::Decode(Item.Artifact.ModuleDescBytes, Item.ModuleDesc) || !Item.ModuleDesc.IsValid())
			{
				return;
			}
			if (AS_NAMESPACE_QUALIFIER asCByteCodeImageCodec::Decode(Item.Artifact.ByteCodeImageBytes, Item.ByteCode)
				!= AS_NAMESPACE_QUALIFIER asEByteCodeImageStatus::Succeeded
				|| !Item.ByteCode.IsValid())
			{
				return;
			}
			if (AS_NAMESPACE_QUALIFIER asCByteCodeVerifier::Verify(*Item.ByteCode)
				!= AS_NAMESPACE_QUALIFIER asEByteCodeVerifyStatus::Succeeded)
			{
				return;
			}
			Item.bValid = true;
		};

		const int32 Workers = FAngelscriptThreadingPolicy::ResolveCompilerWorkerCount();
		if (Workers > 1 && ModuleNames.Num() > 1)
		{
			ParallelFor(ModuleNames.Num(), DecodeOne, EParallelForFlags::Unbalanced);
		}
		else
		{
			for (int32 i = 0; i < ModuleNames.Num(); ++i)
			{
				DecodeOne(i);
			}
		}

		for (FPreDecodedModuleArtifact& Item : Results)
		{
			FString Name = Item.ModuleName;
			OutDecoded.Add(MoveTemp(Name), MoveTemp(Item));
		}

		OutElapsedMs = (FPlatformTime::Seconds() - StartTime) * 1000.0;
	}

	bool FModuleCachePlanner::BuildModuleCacheArtifact(
		const FCompatFingerprint& Compat,
		const FModuleSourceGroup& SourceGroup,
		const FAngelscriptModuleDesc& ModuleDesc,
		const asCDefinitions& Definitions,
		const asCByteCodeImage& ByteCode,
		const TMap<FString, const asCDefinitions*>& AllScriptDefsByModuleName,
		const TMap<FString, FModuleCacheHeader>& UpstreamHeadersByModuleName,
		FModuleCacheArtifact& OutArtifact)
	{
		TArray<uint8> ByteCodeBytes;
		if (AS_NAMESPACE_QUALIFIER asCByteCodeImageCodec::Encode(ByteCode, ByteCodeBytes)
			!= AS_NAMESPACE_QUALIFIER asEByteCodeImageStatus::Succeeded)
		{
			return false;
		}
		return BuildModuleCacheArtifactFromCapturedByteCode(
			Compat,
			SourceGroup,
			ModuleDesc,
			Definitions,
			MoveTemp(ByteCodeBytes),
			ByteCode.Requirements,
			AllScriptDefsByModuleName,
			UpstreamHeadersByModuleName,
			OutArtifact);
	}

	namespace
	{
		void PopulateModuleHeaderFromExportSummary(
			const FCompatFingerprint& Compat,
			const FModuleSourceGroup& SourceGroup,
			const FAngelscriptModuleDesc& ModuleDesc,
			const asCDefinitions& Definitions,
			AS_NAMESPACE_QUALIFIER asSDefinitionsExportSummary&& ExportSummary,
			TConstArrayView<asSByteCodeRequirement> ByteCodeRequirements,
			const TMap<FString, const asCDefinitions*>& AllScriptDefsByModuleName,
			const TMap<FString, FModuleCacheHeader>& UpstreamHeadersByModuleName,
			FModuleCacheHeader& Header)
		{
			// Build reverse lookup maps for script dependency attribution.
			TMap<const asCDefinitions*, FString> DefsToModuleName;
			TMap<AS_NAMESPACE_QUALIFIER asSStableKey, FString> KeyToProviderModule;
			for (const TPair<FString, const asCDefinitions*>& Pair : AllScriptDefsByModuleName)
			{
				if (!Pair.Value || Pair.Value == &Definitions)
				{
					continue;
				}
				DefsToModuleName.Add(Pair.Value, Pair.Key);
				if (const FModuleCacheHeader* UpHeader = UpstreamHeadersByModuleName.Find(Pair.Key))
				{
					for (const auto& SymPair : UpHeader->ExportedSymbolContracts)
					{
						KeyToProviderModule.Add(SymPair.Key, Pair.Key);
					}
				}
				else
				{
					for (asCTypeInfo* Type : Pair.Value->GetTypes())
					{
						if (Type && !Type->GetStableKey().IsZero())
						{
							KeyToProviderModule.Add(Type->GetStableKey(), Pair.Key);
						}
					}
					for (asCScriptFunction* Fn : Pair.Value->GetFunctions())
					{
						if (Fn && !Fn->GetStableKey().IsZero())
						{
							KeyToProviderModule.Add(Fn->GetStableKey(), Pair.Key);
						}
					}
					for (asCGlobalProperty* Global : Pair.Value->GetGlobals())
					{
						if (Global && !Global->GetStableKey().IsZero())
						{
							KeyToProviderModule.Add(Global->GetStableKey(), Pair.Key);
						}
					}
				}
			}

			// Collect real resolved dependencies, consumed symbol requirements, and referenced symbol names.
			TSet<FString> ReferencedModules;
			TMap<AS_NAMESPACE_QUALIFIER asSStableKey, FString> ConsumedSymbolProviders;
			TSet<FString> ReferencedNames;

			// From Definitions external type references (base classes, interfaces, properties, template subtypes, function signatures, globals).
			for (asCTypeInfo* Type : Definitions.GetTypes())
			{
				if (const asCObjectType* Obj = CastToObjectType(Type))
				{
					CollectTypeReference(Obj->derivedFrom, Definitions, DefsToModuleName, ReferencedModules, ConsumedSymbolProviders, ReferencedNames);
					for (asUINT i = 0; i < Obj->interfaces.GetLength(); ++i)
					{
						CollectTypeReference(Obj->interfaces[i], Definitions, DefsToModuleName, ReferencedModules, ConsumedSymbolProviders, ReferencedNames);
					}
					for (asUINT i = 0; i < Obj->properties.GetLength(); ++i)
					{
						if (Obj->properties[i])
						{
							CollectTypeReference(Obj->properties[i]->type.GetTypeInfo(), Definitions, DefsToModuleName, ReferencedModules, ConsumedSymbolProviders, ReferencedNames);
						}
					}
					for (asUINT i = 0; i < Obj->templateSubTypes.GetLength(); ++i)
					{
						CollectTypeReference(Obj->templateSubTypes[i].GetTypeInfo(), Definitions, DefsToModuleName, ReferencedModules, ConsumedSymbolProviders, ReferencedNames);
					}
				}
			}
			for (const asCScriptFunction* Fn : Definitions.GetFunctions())
			{
				if (!Fn) continue;
				CollectTypeReference(Fn->returnType.GetTypeInfo(), Definitions, DefsToModuleName, ReferencedModules, ConsumedSymbolProviders, ReferencedNames);
				for (asUINT i = 0; i < Fn->parameterTypes.GetLength(); ++i)
				{
					CollectTypeReference(Fn->parameterTypes[i].GetTypeInfo(), Definitions, DefsToModuleName, ReferencedModules, ConsumedSymbolProviders, ReferencedNames);
				}
			}
			for (const asCGlobalProperty* Global : Definitions.GetGlobals())
			{
				if (!Global) continue;
				CollectTypeReference(Global->type.GetTypeInfo(), Definitions, DefsToModuleName, ReferencedModules, ConsumedSymbolProviders, ReferencedNames);
			}

			// From ByteCodeImage::Requirements (every external type/function/global/property referenced by bytecode).
			for (const AS_NAMESPACE_QUALIFIER asSByteCodeRequirement& Req : ByteCodeRequirements)
			{
				if (Req.Role == AS_NAMESPACE_QUALIFIER asEByteCodeRequirementRole::String)
				{
					continue;
				}
				if (!Req.Name.IsEmpty())
				{
					AddNameVariants(ReferencedNames, Req.Name);
				}
				auto AttributeKey = [&](const AS_NAMESPACE_QUALIFIER asSStableKey& Key)
				{
					if (Key.IsZero()) return;
					if (const FString* Provider = KeyToProviderModule.Find(Key))
					{
						ReferencedModules.Add(*Provider);
						ConsumedSymbolProviders.Add(Key, *Provider);
					}
				};
				AttributeKey(Req.Key);
				AttributeKey(Req.OwnerKey);
				for (const AS_NAMESPACE_QUALIFIER asSStableKey& RefKey : Req.ReferencedKeys)
				{
					AttributeKey(RefKey);
				}
			}

			// Populate FModuleCacheHeader deterministically.
			Header = FModuleCacheHeader();
			Header.FormatVersion = CurrentFormatVersion;
			Header.Compression = ECompressionKind::None;
			Header.Compat = Compat;
			Header.ModuleName = SourceGroup.ModuleName;
			Header.SourceFileHashes = SourceGroup.SourceFileHashes;
			Header.ExportedInterfaceHash = ExportSummary.InterfaceHash;
			Header.TopLevelSymbolNames = MoveTemp(ExportSummary.TopLevelSymbolNames);
			Header.ExportedSymbolContracts = MoveTemp(ExportSummary.SymbolContractDigests);
			Header.ExplicitImportedModules = ModuleDesc.ImportedModules;
			Header.ExplicitImportedModules.Sort();

			Header.ReferencedSymbolNames = ReferencedNames.Array();
			Header.ReferencedSymbolNames.Sort();

			TArray<FString> SortedDepModules = ReferencedModules.Array();
			SortedDepModules.Sort();
			Header.ResolvedDependencies.Reserve(SortedDepModules.Num());
			for (const FString& DepMod : SortedDepModules)
			{
				FModuleDependencyRef Ref;
				Ref.ModuleName = DepMod;
				if (const FModuleCacheHeader* UpHeader = UpstreamHeadersByModuleName.Find(DepMod))
				{
					Ref.ExportedInterfaceHash = UpHeader->ExportedInterfaceHash;
				}
				Header.ResolvedDependencies.Add(MoveTemp(Ref));
			}

			Header.SymbolRequirements.Reserve(ConsumedSymbolProviders.Num());
			for (const TPair<AS_NAMESPACE_QUALIFIER asSStableKey, FString>& Pair : ConsumedSymbolProviders)
			{
				FSymbolRequirementRef ReqRef;
				ReqRef.ProviderModuleName = Pair.Value;
				ReqRef.SymbolKey = Pair.Key;
				if (const FModuleCacheHeader* UpHeader = UpstreamHeadersByModuleName.Find(Pair.Value))
				{
					if (const AS_NAMESPACE_QUALIFIER asSFingerprintDigest* Digest = UpHeader->ExportedSymbolContracts.Find(Pair.Key))
					{
						ReqRef.ContractDigest = *Digest;
					}
				}
				Header.SymbolRequirements.Add(MoveTemp(ReqRef));
			}
			Header.SymbolRequirements.Sort([](const FSymbolRequirementRef& A, const FSymbolRequirementRef& B)
			{
				const int32 ModCmp = A.ProviderModuleName.Compare(B.ProviderModuleName, ESearchCase::CaseSensitive);
				if (ModCmp != 0) return ModCmp < 0;
				return FMemory::Memcmp(A.SymbolKey.GetBytes().GetData(), B.SymbolKey.GetBytes().GetData(),
					AS_NAMESPACE_QUALIFIER asSStableKey::ByteCount) < 0;
			});
		}
	}

	bool FModuleCachePlanner::BuildModuleHeader(
		const FCompatFingerprint& Compat,
		const FModuleSourceGroup& SourceGroup,
		const FAngelscriptModuleDesc& ModuleDesc,
		const asCDefinitions& Definitions,
		TConstArrayView<asSByteCodeRequirement> ByteCodeRequirements,
		const TMap<FString, const asCDefinitions*>& AllScriptDefsByModuleName,
		const TMap<FString, FModuleCacheHeader>& UpstreamHeadersByModuleName,
		FModuleCacheHeader& OutHeader)
	{
		AS_NAMESPACE_QUALIFIER asSDefinitionsExportSummary ExportSummary;
		if (AS_NAMESPACE_QUALIFIER asCDefinitionsCodec::ComputeExportSummary(Definitions, ExportSummary)
			!= AS_NAMESPACE_QUALIFIER asEDefinitionsCodecStatus::Succeeded)
		{
			return false;
		}
		PopulateModuleHeaderFromExportSummary(
			Compat,
			SourceGroup,
			ModuleDesc,
			Definitions,
			MoveTemp(ExportSummary),
			ByteCodeRequirements,
			AllScriptDefsByModuleName,
			UpstreamHeadersByModuleName,
			OutHeader);
		return true;
	}

	bool FModuleCachePlanner::BuildModuleCacheArtifactFromCapturedByteCode(
		const FCompatFingerprint& Compat,
		const FModuleSourceGroup& SourceGroup,
		const FAngelscriptModuleDesc& ModuleDesc,
		const asCDefinitions& Definitions,
		TArray<uint8>&& CapturedByteCodeBytes,
		TConstArrayView<asSByteCodeRequirement> ByteCodeRequirements,
		const TMap<FString, const asCDefinitions*>& AllScriptDefsByModuleName,
		const TMap<FString, FModuleCacheHeader>& UpstreamHeadersByModuleName,
		FModuleCacheArtifact& OutArtifact)
	{
		OutArtifact = FModuleCacheArtifact();

		// 1. Encode payload components.
		if (!FModuleDescCodec::Encode(ModuleDesc, OutArtifact.ModuleDescBytes))
		{
			return false;
		}
		AS_NAMESPACE_QUALIFIER asSDefinitionsExportSummary ExportSummary;
		if (AS_NAMESPACE_QUALIFIER asCDefinitionsCodec::Encode(Definitions, OutArtifact.DefinitionsBytes, &ExportSummary)
			!= AS_NAMESPACE_QUALIFIER asEDefinitionsCodecStatus::Succeeded)
		{
			return false;
		}
		OutArtifact.ByteCodeImageBytes = MoveTemp(CapturedByteCodeBytes);

		// 2. Populate header from the same export summary.
		PopulateModuleHeaderFromExportSummary(
			Compat,
			SourceGroup,
			ModuleDesc,
			Definitions,
			MoveTemp(ExportSummary),
			ByteCodeRequirements,
			AllScriptDefsByModuleName,
			UpstreamHeadersByModuleName,
			OutArtifact.Header);

		return true;
	}
}
