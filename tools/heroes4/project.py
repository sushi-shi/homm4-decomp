"""heroes4.project - where the source tree is, and the original that the campaign editor's build cuts a library out of."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
#: campaign_editor.exe of the English Complete 3.0 of GOG.
#: `headers` are those of others that the editor's sources read, and where they are public ({PACKAGE}.fetched).
SPEC = {'inputs': {
    'editor': {'size': 4513792, 'sha256': '5deed9f176cc039c2465bceb4f6b84fa3d023848831834987d545284a2ced56f', 'headers': {'name': 'headers of Objective Toolkit Pro 7.0 and of ATL 3.0', 'path': 'build/orig/editor-3.0/headers', 'env': 'HOMM4_EDITOR_HEADERS', 'option': '--headers', 'sha256': '3c271ea78c56af4b234f54770a6a0bb28e8d4970686e09bd495ae24fe5ab6301', 'without': [['stingray/Toolkit/tbarcust.h', 'm_nMaxBtnHeight;'], ['stingray/Toolkit/slstcore.h', 'virtual void OnSpaceKeyPressed('], ['stingray/Toolkit/lstbxedt.h', 'afx_msg void OnEnable( BOOL bEnable );']], 'drive': {'Program Files/Microsoft Visual Studio/VC98/ATL/Include': 'atl', 'Program Files/Stingray': 'stingray'}, 'parts': [{'into': 'stingray', 'url': 'https://github.com/MECTsrl/ATCMcontrol_Engineering', 'commit': '98a74f8791a1c95213de35d470fe9a9e4be32308', 'folder': 'src/COM/softing/fc/CE/inc/STINGRAY', 'names': ['Foundation', 'Toolkit']}, {'into': 'stingray/Toolkit', 'url': 'https://github.com/jmfrank63/STINGRAY-STUDIO-2003', 'commit': '0040e999e3598d5fe1a913b79e7543452028e352', 'folder': 'Include/Toolkit', 'names': ['BWDef.h', 'secres_pro.h', 'smsgfilt.h'], 'blocks': {'name': 'OTPRO', 'names': ['secopt.h', 'swinmdi.h']}}, {'into': 'atl', 'url': 'https://github.com/itsmattkc/MSVC600', 'commit': '001c4bafdcf2ef4b474d693acccd35a91e848f40', 'folder': 'VC98/ATL/Include', 'names': ['ATLCONV.H', 'ATLDEF.H']}]}},
}}
