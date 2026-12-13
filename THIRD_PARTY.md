# Third-party components

- ViGEmClient and ViGEmBus: obtain from trusted upstream sources and review licence obligations. The private test build uses the earlier locally extracted native x64 client; redistribution rights have not been verified.
- PoeRedux: https://github.com/Gineticus/PoeRedux. The private v0.34 GUI preview embeds the user-supplied PoeRedux-v1.2.3-win-x64.exe unchanged. SHA-256: `323f7f76d226f27b255f5ff12e8c7651abe0cb4772656fc447c0ba0243f803a4`. Its .NET bundle manifest includes PoeRedux.Core.dll and oo2core.dll. The upstream project licence does not by itself establish redistribution permission for all bundled components. The exact input's origin and licence notices remain unverified. Do not publish the private EXE until these are verified and notices supplied. The source ZIP excludes this binary, native client DLL, Assistant archive, authentication data and game files.
- No project-wide licence selected.
