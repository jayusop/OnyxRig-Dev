#!/usr/bin/env python3
"""Creates one Xcode scheme per CPU for the main Onyx Rig targets.

    OnyxRig_All - Apple Silicon      OnyxRig_All - Intel      OnyxRig_All - Universal
    OnyxRig_Standalone - ...         OnyxRig_VST3 - ...       OnyxRig_AU - ...

Every action of a scheme uses that scheme's CPU:
    Run / Test / Analyze (Cmd-B, Cmd-R)   -> Debug_<CPU>
    Profile / Archive                     -> Release_<CPU>

Called by xcode.sh after CMake has generated the project, and by CMake itself on every
re-configure (so the schemes survive Xcode's automatic project regeneration).
Usage: make_schemes.py <xcode build dir> [debug host app]
"""
import os, re, sys
from xml.sax.saxutils import escape

CPUS = [("Apple Silicon", "AppleSilicon"), ("Intel", "Intel"), ("Universal", "Universal")]

# target -> (product name shown in the scheme, how Run launches it)
TARGETS = {
    "OnyxRig_All":        ("OnyxRig_All",        "none"),
    "OnyxRig_Standalone": ("Onyx Rig.app",       "product"),
    "OnyxRig_VST3":       ("Onyx Rig.vst3",      "host"),
    "OnyxRig_AU":         ("Onyx Rig.component", "host"),
}

HOST_CANDIDATES = ["/Applications/Logic Pro.app", "/Applications/Logic Pro Creator Studio.app",
                   "/Applications/REAPER.app", "/Applications/GarageBand.app"]


def target_ids(pbxproj):
    text = open(pbxproj, encoding="utf-8").read()
    ids = {}
    for m in re.finditer(r"([0-9A-F]{24}) /\* ([^*]+?) \*/ = \{\s*isa = (?:PBXNativeTarget|PBXAggregateTarget);", text):
        ids[m.group(2)] = m.group(1)
    return ids


def buildable(tid, product, target, container, indent):
    pad = " " * indent
    return (f'{pad}<BuildableReference\n'
            f'{pad}   BuildableIdentifier = "primary"\n'
            f'{pad}   BlueprintIdentifier = "{tid}"\n'
            f'{pad}   BuildableName = "{escape(product)}"\n'
            f'{pad}   BlueprintName = "{target}"\n'
            f'{pad}   ReferencedContainer = "container:{container}">\n'
            f'{pad}</BuildableReference>\n')


def shell_action(title, script, env_ref):
    return ('         <ExecutionAction\n'
            '            ActionType = "Xcode.IDEStandardExecutionActionsCore.ExecutionActionType.ShellScriptAction">\n'
            f'            <ActionContent\n               title = "{escape(title)}"\n'
            f'               scriptText = "{escape(script, {chr(34): "&quot;", chr(10): "&#10;"})}"\n'
            '               shellToInvoke = "/bin/sh">\n'
            '               <EnvironmentBuildable>\n' + env_ref +
            '               </EnvironmentBuildable>\n'
            '            </ActionContent>\n'
            '         </ExecutionAction>\n')


def scheme_xml(target, tid, product, kind, container, cpu, host, fix_script, artefacts):
    dbg, rel = f"Debug_{cpu}", f"Release_{cpu}"
    ref = lambda n: buildable(tid, product, target, container, n)
    # before every build: drop dangling links left behind by a previous Archive
    pre_build = shell_action("Clean dangling artefact links",
                             f'/bin/sh "{fix_script}" clean "{artefacts}"', ref(18))
    # after Archive: put real bundles back into the artefacts folder of that configuration
    post_archive = shell_action("Restore artefacts from archive",
                                f'/bin/sh "{fix_script}" restore "{artefacts}" "$CONFIGURATION" "$ARCHIVE_PATH"', ref(18))
    if kind == "product":
        launch = '      <BuildableProductRunnable\n         runnableDebuggingMode = "0">\n' + ref(9) + '      </BuildableProductRunnable>\n'
        profile = launch
    elif kind == "host" and host:
        launch = (f'      <PathRunnable\n         runnableDebuggingMode = "0"\n         FilePath = "{escape(host)}">\n'
                  f'      </PathRunnable>\n      <MacroExpansion>\n' + ref(9) + '      </MacroExpansion>\n')
        profile = '      <MacroExpansion>\n' + ref(9) + '      </MacroExpansion>\n'
    else:
        launch = profile = '      <MacroExpansion>\n' + ref(9) + '      </MacroExpansion>\n'

    return f'''<?xml version="1.0" encoding="UTF-8"?>
<Scheme
   LastUpgradeVersion = "2720"
   version = "1.3">
   <BuildAction
      parallelizeBuildables = "YES"
      buildImplicitDependencies = "YES">
      <PreActions>
{pre_build}      </PreActions>
      <BuildActionEntries>
         <BuildActionEntry
            buildForTesting = "YES"
            buildForRunning = "YES"
            buildForProfiling = "YES"
            buildForArchiving = "YES"
            buildForAnalyzing = "YES">
{ref(12)}         </BuildActionEntry>
      </BuildActionEntries>
   </BuildAction>
   <TestAction
      buildConfiguration = "{dbg}"
      selectedDebuggerIdentifier = "Xcode.DebuggerFoundation.Debugger.LLDB"
      selectedLauncherIdentifier = "Xcode.DebuggerFoundation.Launcher.LLDB"
      shouldUseLaunchSchemeArgsEnv = "YES">
      <Testables>
      </Testables>
   </TestAction>
   <LaunchAction
      buildConfiguration = "{dbg}"
      selectedDebuggerIdentifier = "Xcode.DebuggerFoundation.Debugger.LLDB"
      selectedLauncherIdentifier = "Xcode.DebuggerFoundation.Launcher.LLDB"
      launchStyle = "0"
      useCustomWorkingDirectory = "NO"
      ignoresPersistentStateOnLaunch = "NO"
      debugDocumentVersioning = "YES"
      debugServiceExtension = "internal"
      allowLocationSimulation = "YES">
{launch}   </LaunchAction>
   <ProfileAction
      buildConfiguration = "{rel}"
      shouldUseLaunchSchemeArgsEnv = "YES"
      savedToolIdentifier = ""
      useCustomWorkingDirectory = "NO"
      debugDocumentVersioning = "YES">
{profile}   </ProfileAction>
   <AnalyzeAction
      buildConfiguration = "{dbg}">
   </AnalyzeAction>
   <ArchiveAction
      buildConfiguration = "{rel}"
      revealArchiveInOrganizer = "YES">
      <PostActions>
{post_archive}      </PostActions>
   </ArchiveAction>
</Scheme>
'''


def main():
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    build_dir = os.path.abspath(sys.argv[1])
    host = sys.argv[2] if len(sys.argv) > 2 and sys.argv[2] else next((h for h in HOST_CANDIDATES if os.path.exists(h)), "")
    proj = os.path.join(build_dir, "OnyxRig.xcodeproj")
    pbx = os.path.join(proj, "project.pbxproj")
    if not os.path.exists(pbx):
        print("make_schemes: no Xcode project yet, skipped")
        return
    source_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
    container = os.path.relpath(proj, source_dir)      # same form CMake uses
    ids = target_ids(pbx)
    fix_script = os.path.join(source_dir, "Tools", "fix_artefacts.sh")
    artefacts = os.path.join(build_dir, "OnyxRig_artefacts")
    out = os.path.join(proj, "xcshareddata", "xcschemes")
    os.makedirs(out, exist_ok=True)

    written = 0
    for target, (product, kind) in TARGETS.items():
        if target not in ids:
            print(f"make_schemes: target {target} not found, skipped")
            continue
        # CMake's own single scheme for this target always uses Debug_AppleSilicon: replace it
        base = os.path.join(out, f"{target}.xcscheme")
        if os.path.exists(base):
            os.remove(base)
        for label, cpu in CPUS:
            path = os.path.join(out, f"{target} - {label}.xcscheme")
            xml = scheme_xml(target, ids[target], product, kind, container, cpu, host, fix_script, artefacts)
            if not os.path.exists(path) or open(path, encoding="utf-8").read() != xml:
                with open(path, "w", encoding="utf-8") as f:
                    f.write(xml)
            written += 1
    print(f"make_schemes: {written} CPU-specific schemes in {os.path.relpath(out, source_dir)}")


if __name__ == "__main__":
    main()
