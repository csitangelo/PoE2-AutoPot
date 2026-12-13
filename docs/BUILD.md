# Build on Windows

The repository contains the native v0.36-gui-preview source snapshot, not the v0.29 visual-editor binary. Use a trusted, properly licensed native x64 ViGEmClient DLL from an official SDK build or build the client from its [upstream source](https://github.com/nefarius/ViGEmClient). Do not use a managed .NET assembly in its place. Verify its license and authenticity yourself.

1. Install Visual Studio 2022 Build Tools with Desktop development with C++, the Windows SDK, LLVM Clang/LLD, and Python 3.
2. Open an x64 Native Tools Command Prompt, change directory to the repository, and generate the local byte array:

```cmd
python prepare-client.py "C:\path\to\ViGEmClient.dll"
```

3. Compile and link using Clang and the Windows SDK import libraries. The following Windows SDK build command has not been tested on Windows; the private v0.31 EXE was cross-compiled and linked successfully with Clang/LLD using generated Windows API import libraries. The code provides its own `mainCRTStartup` entry and needs the compiler's C runtime support for memory intrinsics and stack probes.

```cmd
clang --target=x86_64-pc-windows-msvc -std=c11 -O2 -ffreestanding -fno-stack-protector -fuse-ld=lld src\PoE2-AutoPotion.c -o PoE2-AutoPotion.exe -Xlinker /entry:mainCRTStartup -Xlinker /subsystem:windows -lkernel32 -luser32 -lgdi32 -lcomdlg32 -lshell32 -lxinput1_4 -ladvapi32
```

4. Check the resulting file's architecture, imports and signature before use. Test keyboard and controller modes independently. The generated include, binaries and local dependencies are ignored by Git.

The source uses custom Win32 declarations and Clang atomics; substituting MSVC cl.exe is not supported.

## Bundle the private GUI preview

With the matching native build and the exact user-supplied PoeRedux 1.2.3 EXE:

```cmd
python pack-gui.py PoE2-AutoPotion.exe PoeRedux-v1.2.3-win-x64.exe release\PoE2-AutoPotion.exe
```

The packer verifies the input SHA-256 and appends a ZIP containing the unchanged editor. The frontend was cross-compiled and linked; payload integrity was checked. Windows runtime and game tests are pending. Do not publish until embedded dependency licensing is verified. Do not sign the file before or after packing using a process that moves the overlay footer. The previous backend CI and source adapter are not used by this branch.
