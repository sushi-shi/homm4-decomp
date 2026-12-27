{
  description = "Heroes of Might and Magic IV Complete for Win32 with Visual C++ 6.0 or C++17";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/64c08a7ca051951c8eae34e3e3cb1e202fe36786";

  outputs = { self, nixpkgs }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs { inherit system; };

      # A release archive with one top directory, unpacked into the store.
      unpack = name: url: sha256: pkgs.runCommand name {
        src = pkgs.fetchurl { inherit url sha256; };
      } ''
        mkdir -p "$out"
        tar xf "$src" -C "$out" --strip-components=1
      '';

      # The game's compiler, and the SDK in front of its headers and libraries.
      sp5 = unpack "homm4-toolchain-vc6-sp5" "https://github.com/sushi-shi/homm4-decomp/releases/download/toolchain-vc6-sp5/homm4-toolchain-vc6-sp5.tar.xz"
        "d68dbdcfb4d57a67ae58e192c56b46524f76fa972be3bc1550048b640e204e4c";
      directx = unpack "homm4-toolchain-directx-8.0" "https://github.com/sushi-shi/homm4-decomp/releases/download/toolchain-vc6-sp5/homm4-toolchain-directx-8.0.tar.xz"
        "81179a65b486280e64227ab80f683b97baea3d76d32e31a85a6729989613d56d";

      tools = [ pkgs.cmake pkgs.ninja pkgs.python3 ];
      wine = pkgs.wineWow64Packages.staging;
      llvmTools = with pkgs.llvmPackages_21; [ clang-unwrapped llvm lld ];

      # What the CMake build reads from the environment.
      sdk = ''
        export HOMM4_MSVC_DIR="${sp5}/msvc"
        export HOMM4_DIRECTX_DIR="${directx}/directx"
      '';
      # Wine keeps its prefix in the build directory, so the build does not touch ~/.wine, and stays quiet about Mono and Gecko.
      wineEnv = ''
        export WINEPREFIX="''${WINEPREFIX:-$PWD/build/wineprefix}"
        export WINEDEBUG="''${WINEDEBUG:--all}"
        export WINEDLLOVERRIDES="''${WINEDLLOVERRIDES:-mscoree,mshtml=}"
      '';

      # heroes4.exe with the pictures of your executable or with grey ones: Visual C++ 6.0 into build/, C++17 with Clang
      # into build/cxx17/. The two keep separate CMake caches.
      build = cxx17: pkgs.writeShellApplication {
        name = "homm4-build";
        runtimeInputs = tools ++ (if cxx17 then llvmTools else [ wine ]);
        text = ''
          if [ ! -f CMakeLists.txt ] || [ ! -f tools/retail_inputs.py ] || [ ! -d src/game ]; then
            echo "homm4-build: run this in the root of the source tree" >&2
            exit 2
          fi
          if [ "$#" -gt 1 ] || [ "''${1:-}" = --help ] || { [ "$#" -eq 1 ] && [ ! -f "$1" ]; }; then
            echo "usage: nix run .${pkgs.lib.optionalString cxx17 "#cxx17"} -- [/path/to/heroes4.exe]" >&2
            exit 2
          fi
          dir=${if cxx17 then "build/cxx17" else "build"}
          mkdir -p "$dir"
          ${sdk}
          ${pkgs.lib.optionalString (!cxx17) wineEnv}
          exe=""
          if [ "$#" -eq 1 ]; then
            exe=$(realpath "$1")
          fi
          cmake -S . -B "$dir" -G Ninja -DHOMM4_CXX17=${if cxx17 then "ON" else "OFF"} \
            -DHOMM4_MSVC_DIR="$HOMM4_MSVC_DIR" -DHOMM4_DIRECTX_DIR="$HOMM4_DIRECTX_DIR" -DHOMM4_GAME_EXE="$exe"
          cmake --build "$dir"
          ${pkgs.lib.optionalString (!cxx17) "wineserver -k >/dev/null 2>&1 || true"}
          if [ -z "$exe" ]; then
            echo "Built $dir/src/game/heroes4.exe (grey pictures)"
          else
            echo "Built $dir/src/game/heroes4.exe"
          fi
        '';
      };

      vc6 = build false;
      cxx17 = build true;
      app = package: { type = "app"; program = "${package}/bin/homm4-build"; };
    in {
      packages.${system} = {
        default = vc6;
        inherit vc6 cxx17;
      };

      apps.${system} = {
        default = app vc6;
        vc6 = app vc6;
        cxx17 = app cxx17;
      };

      devShells.${system}.default = pkgs.mkShell {
        name = "homm4-engine";
        packages = tools ++ llvmTools ++ [ wine ];
        shellHook = sdk + wineEnv;
      };
    };
}
