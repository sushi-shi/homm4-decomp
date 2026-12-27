{
  description = "Heroes of Might and Magic IV Complete: build with Visual C++ 6.0 SP5 under Wine";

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

      tools = [
        pkgs.cmake
        pkgs.ninja
        pkgs.python3
        pkgs.wineWow64Packages.staging
      ];

      # What the CMake build reads from the environment. Wine keeps its prefix in the build directory, so the build does not
      # touch ~/.wine, and stays quiet about Mono and Gecko.
      environment = ''
        export HOMM4_MSVC_DIR="${sp5}/msvc"
        export HOMM4_DIRECTX_DIR="${directx}/directx"
        export WINEPREFIX="''${WINEPREFIX:-$PWD/build/wineprefix}"
        export WINEDEBUG="''${WINEDEBUG:--all}"
        export WINEDLLOVERRIDES="''${WINEDLLOVERRIDES:-mscoree,mshtml=}"
      '';

      # A command for the root of the source tree.
      command = name: text: pkgs.writeShellApplication {
        inherit name;
        runtimeInputs = tools;
        text = ''
          if [ ! -f CMakeLists.txt ] || [ ! -f tools/retail_inputs.py ] || [ ! -d src/game ]; then
            echo "${name}: run this in the root of the source tree" >&2
            exit 2
          fi
          mkdir -p build
          ${environment}
          ${text}
        '';
      };

      # heroes4.exe into build/, with the pictures of your executable or with grey ones.
      build = command "homm4-build" ''
          if [ "$#" -gt 1 ] || [ "''${1:-}" = --help ] || { [ "$#" -eq 1 ] && [ ! -f "$1" ]; }; then
            echo "usage: nix run . -- [/path/to/heroes4.exe]" >&2
            exit 2
          fi
          exe=""
          if [ "$#" -eq 1 ]; then
            exe=$(realpath "$1")
          fi
          cmake -S . -B build -G Ninja -DHOMM4_MSVC_DIR="$HOMM4_MSVC_DIR" -DHOMM4_DIRECTX_DIR="$HOMM4_DIRECTX_DIR" \
            -DHOMM4_GAME_EXE="$exe"
          cmake --build build
          wineserver -k >/dev/null 2>&1 || true
          if [ -z "$exe" ]; then
            echo "Built build/src/game/heroes4.exe (grey pictures)"
          else
            echo "Built build/src/game/heroes4.exe"
          fi
        '';
    in {
      packages.${system} = {
        default = build;
      };

      apps.${system} = {
        default = { type = "app"; program = "${build}/bin/homm4-build"; };
      };

      devShells.${system}.default = pkgs.mkShell {
        name = "homm4-engine";
        packages = tools;
        shellHook = environment;
      };
    };
}
