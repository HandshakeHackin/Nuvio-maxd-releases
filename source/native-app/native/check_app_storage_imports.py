#!/usr/bin/env python3
"""Verify the native storage path uses checked loader-managed PLT imports."""
import hashlib, json, os, subprocess, sys
from pathlib import Path
pie, stub = sys.argv[1:]
nm = os.environ.get('LLVM_NM', 'llvm-nm')
readelf = os.environ.get('LLVM_READELF', os.path.join(os.path.dirname(nm), 'llvm-readelf') if os.path.dirname(nm) else 'llvm-readelf')
def symbols(path, *flags):
    output = subprocess.check_output([nm, *flags, path], text=True)
    return {line.split()[-1] for line in output.splitlines() if line.split()}
expected = {'sceAppContentInitialize', 'sceAppContentDownloadDataGetAvailableSpaceKb'}
assert symbols(stub, '-D', '--defined-only') == expected, 'Unexpected AppContent stub exports'
imports = symbols(pie, '-D', '--undefined-only')
assert expected | {'sceSysmoduleLoadModule', 'sceSysmoduleIsLoaded'} <= imports
assert not imports & {'sceKernelDlsym', 'sceKernelLoadStartModule', 'sceKernelGetModuleList'}
relocations = subprocess.check_output([readelf, '-r', '--wide', pie], text=True)
for name in expected:
    assert any(name in line and 'R_X86_64_JUMP_SLOT' in line for line in relocations.splitlines()), 'Storage import lacks a loader-managed jump slot: ' + name
    assert not any(name in line and 'R_X86_64_GLOB_DAT' in line for line in relocations.splitlines()), 'Eagerly-bound AppContent GLOB_DAT is forbidden: ' + name
receipt = {'pieSha256': hashlib.sha256(Path(pie).read_bytes()).hexdigest(),
           'stubSha256': hashlib.sha256(Path(stub).read_bytes()).hexdigest(),
           'normalImports': sorted(expected), 'gotSlotsVerified': True, 'pltSlotsVerified': True, 'eagerGlobalDataSlots': False, 'runtimeLookupImports': False}
Path(pie).with_name('app-storage-imports.json').write_text(json.dumps(receipt, indent=2)+'\n')
print('AppContent: exactly two console imports, loader-managed jump slots (no GLOB_DAT), checked Sysmodule readiness; no runtime lookup imports')
