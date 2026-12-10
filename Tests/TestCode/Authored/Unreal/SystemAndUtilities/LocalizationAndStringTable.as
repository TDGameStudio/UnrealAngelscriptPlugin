/**
 * @summary Verify UKismetStringTableLibrary read-only queries and UKismetInternationalizationLibrary culture inspection without disk I/O or global culture mutation.
 * @topic Unreal, SystemAndUtilities, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin string-table-library-queries
 * @summary Verify UKismetStringTableLibrary registered table enumeration and missing-table/entry lookup behavior.
 */
int VerifyGroup()
{
	TArray<FName> RegisteredTables = UKismetStringTableLibrary::GetRegisteredStringTables();
	FName MissingTableId = FName("NonExistentAuthoredStringTable");
	if (RegisteredTables.Contains(MissingTableId))
	{
		return 1;
	}

	if (UKismetStringTableLibrary::IsRegisteredTableId(MissingTableId))
	{
		return 2;
	}

	if (UKismetStringTableLibrary::IsRegisteredTableEntry(MissingTableId, "MissingKey"))
	{
		return 3;
	}

	FString MissingNamespace = UKismetStringTableLibrary::GetTableNamespace(MissingTableId);
	FString MissingSource = UKismetStringTableLibrary::GetTableEntrySourceString(MissingTableId, "MissingKey");
	TArray<FString> MissingKeys = UKismetStringTableLibrary::GetKeysFromStringTable(MissingTableId);
	if (!MissingNamespace.IsEmpty() || !MissingSource.IsEmpty() || MissingKeys.Num() != 0)
	{
		return 4;
	}

	if (RegisteredTables.Num() > 0)
	{
		FName FirstId = RegisteredTables[0];
		if (!UKismetStringTableLibrary::IsRegisteredTableId(FirstId))
		{
			return 5;
		}
		TArray<FString> Keys = UKismetStringTableLibrary::GetKeysFromStringTable(FirstId);
		if (Keys.Num() > 0 && !UKismetStringTableLibrary::IsRegisteredTableEntry(FirstId, Keys[0]))
		{
			return 6;
		}
	}

	return 0;
}
/** @end */

/**
 * @begin internationalization-library-read-only-queries
 * @summary Verify UKismetInternationalizationLibrary read-only culture, language, locale, native culture, and display name queries.
 */
int VerifyGroup()
{
	FString CurrentCulture = UKismetInternationalizationLibrary::GetCurrentCulture();
	FString CurrentLanguage = UKismetInternationalizationLibrary::GetCurrentLanguage();
	FString CurrentLocale = UKismetInternationalizationLibrary::GetCurrentLocale();
	if (CurrentCulture.IsEmpty() || CurrentLanguage.IsEmpty() || CurrentLocale.IsEmpty())
	{
		return 1;
	}

	FString NativeGameCulture = UKismetInternationalizationLibrary::GetNativeCulture(ELocalizedTextSourceCategory::Game);
	FString NativeEngineCulture = UKismetInternationalizationLibrary::GetNativeCulture(ELocalizedTextSourceCategory::Engine);
	if (NativeGameCulture.Contains("zz-ZZ") || NativeEngineCulture.Contains("zz-ZZ"))
	{
		return 2;
	}

	TArray<FString> LocalizedCultures = UKismetInternationalizationLibrary::GetLocalizedCultures(true, false, false, false);
	if (LocalizedCultures.Contains("zz-ZZ-InvalidCulture"))
	{
		return 3;
	}

	FString DisplayName = UKismetInternationalizationLibrary::GetCultureDisplayName("en", false);
	if (DisplayName.IsEmpty())
	{
		return 4;
	}

	return 0;
}
/** @end */
