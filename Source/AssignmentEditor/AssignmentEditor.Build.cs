using UnrealBuildTool;
public class AssignmentEditor : ModuleRules
{
    public AssignmentEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "testik", "UnrealEd", "UMG", "UMGEditor",
            "BlueprintGraph", "KismetCompiler", "Kismet", "Slate", "SlateCore"
        });
    }
}
