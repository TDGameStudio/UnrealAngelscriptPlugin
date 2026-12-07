#pragma once

#include "CoreMinimal.h"

#include "AngelscriptSource.h"
#include "Core/Artifacts/AngelscriptArtifactIdentity.h"

class IFileManager;

/** Strong identity of the exact TCHAR source text consumed by preprocessing. */
ANGELSCRIPTRUNTIME_API FAngelscriptHash256 BuildAngelscriptSourceTextHash(
	FStringView SourceText);

/** Strong identity of UTF-8 source text matching BuildAngelscriptSourceTextHash without UTF-16 conversion. */
ANGELSCRIPTRUNTIME_API FAngelscriptHash256 BuildAngelscriptSourceTextHashUtf8(
	FUtf8StringView SourceTextUtf8);

struct ANGELSCRIPTRUNTIME_API FAngelscriptSourceState
{
	FDateTime Timestamp;
	uint64 ContentHash = 0;
	bool bHasContentHash = false;
};

enum class EAngelscriptSourceProviderDescriptorKind : uint8
{
	Unknown = 0,
	BuiltInDisk = 1,
	Memory = 2,
	Generated = 3,
	External = 4,
};

/**
 * Stable, source-scoped provenance exposed by a source provider.
 *
 * Every string is a logical/configuration coordinate and must be independent of
 * process addresses, registration order and host absolute paths. Providers that
 * cannot make that guarantee should return false from QuerySourceDescriptor;
 * callers can still consume their sources while treating the affected scope as
 * unsuitable for an exact persisted fast path.
 */
struct ANGELSCRIPTRUNTIME_API FAngelscriptSourceProviderDescriptor
{
	EAngelscriptSourceProviderDescriptorKind Kind =
		EAngelscriptSourceProviderDescriptorKind::Unknown;
	FString CanonicalImplementationIdentity;
	TOptional<FString> StableInstanceIdentity;
	TOptional<FString> Version;
	TOptional<FString> Configuration;
	TOptional<FString> GeneratedSourceIdentity;
	TOptional<FString> GeneratedSourceConfiguration;
};

struct ANGELSCRIPTRUNTIME_API IAngelscriptSourceProvider
{
	virtual ~IAngelscriptSourceProvider() = default;

	virtual void FindSources(
		const TArray<FAngelscriptSourceRoot>& ScriptRoots,
		bool bSkipDevelopmentScripts,
		bool bSkipEditorScripts,
		TArray<FAngelscriptSource>& OutSources) = 0;

	virtual bool LoadSourceText(const FAngelscriptSource& Source, FString& OutSourceText) = 0;
	virtual bool QuerySourceState(const FAngelscriptSource& Source, FAngelscriptSourceState& OutState) = 0;

	/**
	 * Load the directly observable source-byte authority. The default preserves
	 * compatibility for text providers by encoding their authoritative FString as
	 * UTF-8. Disk providers should override this to return exact file bytes.
	 */
	virtual bool LoadSourceBytes(
		const FAngelscriptSource& Source,
		TArray<uint8>& OutSourceBytes);

	/** Load normalized UTF-8 source directly (avoids UTF-8 -> UTF-16 -> UTF-8 round-trips). */
	virtual bool LoadSourceUtf8(
		const FAngelscriptSource& Source,
		FUtf8String& OutSourceUtf8);

	/** Return stable source-scoped provenance, or false when unavailable. */
	virtual bool QuerySourceDescriptor(
		const FAngelscriptSource& Source,
		FAngelscriptSourceProviderDescriptor& OutDescriptor);

	/**
	 * Lightweight single-syscall file stat query (size in bytes + UTC modification ticks).
	 * Returns false for in-memory/virtual sources or providers without disk stat metadata.
	 */
	virtual bool QuerySourceFileStat(
		const FAngelscriptSource& Source,
		int64& OutFileSizeBytes,
		int64& OutMTimeTicks);
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptInMemorySource
{
	/**
	 * Virtual path for the in-memory script:
	 * - Canonical virtual path ("/Angelscript/Memory/..." or "/Angelscript/Game/..."), OR
	 * - Relative script path (e.g. "JITSuite_D1_Primitives.as"), mapped to "/Angelscript/Game/<RelativePath>".
	 */
	FString VirtualPath;
	/** Raw UTF-8 source bytes. */
	TArray<uint8> SourceBytes;
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptDiskSourceProvider final : IAngelscriptSourceProvider
{
	virtual void FindSources(
		const TArray<FAngelscriptSourceRoot>& ScriptRoots,
		bool bSkipDevelopmentScripts,
		bool bSkipEditorScripts,
		TArray<FAngelscriptSource>& OutSources) override;

	virtual bool LoadSourceText(const FAngelscriptSource& Source, FString& OutSourceText) override;
	virtual bool QuerySourceState(const FAngelscriptSource& Source, FAngelscriptSourceState& OutState) override;
	virtual bool LoadSourceBytes(
		const FAngelscriptSource& Source,
		TArray<uint8>& OutSourceBytes) override;
	virtual bool LoadSourceUtf8(
		const FAngelscriptSource& Source,
		FUtf8String& OutSourceUtf8) override;
	virtual bool QuerySourceDescriptor(
		const FAngelscriptSource& Source,
		FAngelscriptSourceProviderDescriptor& OutDescriptor) override;
	virtual bool QuerySourceFileStat(
		const FAngelscriptSource& Source,
		int64& OutFileSizeBytes,
		int64& OutMTimeTicks) override;

private:
	static void FindScriptFiles(
		IFileManager& FileManager,
		const FAngelscriptSourceRoot& Root,
		const FString& RelativeRoot,
		const FString& SearchDirectory,
		const TCHAR* Pattern,
		TArray<FAngelscriptSource>& OutSources,
		bool bSkipDevelopmentScripts,
		bool bSkipEditorScripts);
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptInMemorySourceProvider final : IAngelscriptSourceProvider
{
	FAngelscriptInMemorySourceProvider(
		TArray<FAngelscriptInMemorySource> InSources,
		TSharedPtr<IAngelscriptSourceProvider> InBaseProvider = nullptr);

	virtual void FindSources(
		const TArray<FAngelscriptSourceRoot>& ScriptRoots,
		bool bSkipDevelopmentScripts,
		bool bSkipEditorScripts,
		TArray<FAngelscriptSource>& OutSources) override;

	virtual bool LoadSourceText(const FAngelscriptSource& Source, FString& OutSourceText) override;
	virtual bool QuerySourceState(const FAngelscriptSource& Source, FAngelscriptSourceState& OutState) override;
	virtual bool LoadSourceBytes(
		const FAngelscriptSource& Source,
		TArray<uint8>& OutSourceBytes) override;
	virtual bool LoadSourceUtf8(
		const FAngelscriptSource& Source,
		FUtf8String& OutSourceUtf8) override;
	virtual bool QuerySourceDescriptor(
		const FAngelscriptSource& Source,
		FAngelscriptSourceProviderDescriptor& OutDescriptor) override;
	virtual bool QuerySourceFileStat(
		const FAngelscriptSource& Source,
		int64& OutFileSizeBytes,
		int64& OutMTimeTicks) override;

private:
	TArray<FAngelscriptInMemorySource> MemorySources;
	TSharedPtr<IAngelscriptSourceProvider> BaseProvider;
};
