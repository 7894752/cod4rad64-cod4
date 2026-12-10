"""Locations of the external inputs of the build (nothing here is shipped with the sources).

Each location can be overridden with an environment variable:
  COD4RAD64_VC_DIR       Visual C++ 2005 "Vc7" folder (contains include/)
  COD4RAD64_PSDK_DIR     Platform SDK for Windows Server 2003 R2 (March 2006) folder (contains Include/, Lib/AMD64/)
  COD4RAD64_SP1_CAB      Visual Studio 2005 SP1 compiler cabinet used by setup_toolchain.py
  COD4RAD64_7Z           7-Zip command line (setup_toolchain.py only)
  COD4RAD64_REFERENCE    original cod4rad64.exe (final comparison only)
"""
import os
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

VC_DIR = Path(os.environ.get("COD4RAD64_VC_DIR", ROOT / "external" / "vc7"))
PSDK_DIR = Path(os.environ.get("COD4RAD64_PSDK_DIR", ROOT / "external" / "platformsdk"))
SP1_CAB = Path(os.environ.get("COD4RAD64_SP1_CAB", ROOT / "external" / "vs2005sp1" / "PCW_CAB_VS_10260"))
SEVENZ = Path(os.environ.get("COD4RAD64_7Z") or shutil.which("7z") or "7z.exe")
REF_EXE = Path(os.environ.get("COD4RAD64_REFERENCE", ROOT.parent / "reference" / "original" / "bin" / "cod4rad64.exe"))
