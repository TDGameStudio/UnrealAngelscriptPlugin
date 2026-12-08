/**
 * @version v1
 * @summary Validates CoreRedirects PackageRedirects and PropertyRedirects targets against AssetRegistry packages and UClass FProperty definitions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:FPropertyBridge
 *
 * validate-core-redirects-package-and-property-targets
 */
/**
 * @begin validate-core-redirects-package-and-property-targets
 * @summary Checks that every PackageRedirect resolves to an existing package or script module and every PropertyRedirect target exists on its class.
 * @topic CodeMode
 */
TArray<FCoreRedirectEntry> Entries;
CoreRedirects::GetAllRedirectEntries(Entries);

FJsonArray BrokenPackageRedirects;
FJsonArray BrokenPropertyRedirects;
int32 PackageCount = 0;
int32 PropertyCount = 0;

for (int32 i = 0; i < Entries.Num(); ++i)
{
	FCoreRedirectEntry Entry = Entries[i];
	if (Entry.RedirectType == "Package")
	{
		PackageCount += 1;
		bool bValid = Entry.NewName.StartsWith("/Script/") || UEditorAssetSubsystem::Get().DoesAssetExist(Entry.NewName);
		if (!bValid)
		{
			FJsonObject Item;
			Item.SetStringField("oldPackage", Entry.OldName);
			Item.SetStringField("newPackage", Entry.NewName);
			BrokenPackageRedirects.AddObject(Item);
		}
	}
	else if (Entry.RedirectType == "Property")
	{
		PropertyCount += 1;
		int32 DotIdx = Entry.NewName.Find(".");
		if (DotIdx > 0)
		{
			FString OwnerClass = Entry.NewName.Left(DotIdx);
			FString PropName = Entry.NewName.RightChop(DotIdx + 1);
			if (!Reflection::HasPropertyOnClass(OwnerClass, PropName))
			{
				FJsonObject Item;
				Item.SetStringField("oldProperty", Entry.OldName);
				Item.SetStringField("ownerClass", OwnerClass);
				Item.SetStringField("targetProperty", PropName);
				BrokenPropertyRedirects.AddObject(Item);
			}
		}
	}
}

FJsonObject Report;
Report.SetBoolField("passed", BrokenPackageRedirects.Num() == 0 && BrokenPropertyRedirects.Num() == 0);
Report.SetNumberField("checkedPackageRedirects", PackageCount);
Report.SetNumberField("checkedPropertyRedirects", PropertyCount);
Report.SetArrayField("brokenPackageRedirects", BrokenPackageRedirects);
Report.SetArrayField("brokenPropertyRedirects", BrokenPropertyRedirects);

UE_LOGFMT(LogAngelscript, Log, "Validated {} PackageRedirects and {} PropertyRedirects: {} broken.", PackageCount, PropertyCount, BrokenPackageRedirects.Num() + BrokenPropertyRedirects.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
