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

      # For the exact build: the compilers of zlib and of SmartHeap, and the C runtime that the linker ran on.
      sp3 = unpack "homm3-toolchain-vc6-sp3"
        "https://github.com/sushi-shi/homm3-decomp/releases/download/toolchain-vc6-sp3/homm3-toolchain-vc6-sp3.tar.xz"
        "9fd1b3b3df143b03a5f9f50184058b9d2edfc02d0520a71164e9d1866ed61bc9";
      vc5 = unpack "homm4-toolchain-vc5-rtm"
        "https://github.com/sushi-shi/homm4-decomp/releases/download/toolchain-vc6-sp5/homm4-toolchain-vc5-rtm.tar.xz"
        "4ba8f8f6e5ccccc9aa2367c314cc3451863a2307ec911090203b2d8f4c8206e7";
      msvcrt = pkgs.fetchurl {
        url = "https://github.com/sushi-shi/homm4-decomp/releases/download/toolchain-vc6-sp5/MSVCRT-6.00.8797.DLL";
        sha256 = "887eb5ce93edb7192ca3e9220f07f9ca0f94db02af5862ebcbdfcb852db99fd1";
      };

      tools = [
        pkgs.cmake
        pkgs.git              # the headers of Objective Toolkit (tools/editor_headers.py)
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

      # Your executables on the command line, each heroes4.exe or campaign_editor.exe -> exe[game], exe[editor].
      executables = name: ''
          declare -A exe=([game]="" [editor]="")
          for argument in "$@"; do
            if [ ! -f "$argument" ]; then
              echo "${name}: there is no file $argument" >&2
              exit 2
            fi
            key=$(python3 -B tools/retail_inputs.py --identify "$argument")
            if [ -n "''${exe[$key]}" ]; then
              echo "${name}: two files are the same program: ''${exe[$key]} and $argument" >&2
              exit 2
            fi
            exe[$key]=$(realpath "$argument")
          done
        '';

      # The programs whose executables you name, into build/: heroes4.exe with its pictures, campaign_editor.exe with its pictures and
      # Objective Toolkit. Without a name it is heroes4.exe with grey pictures.
      build = command "homm4-build" ''
          if [ "$#" -gt 2 ] || [ "''${1:-}" = --help ]; then
            echo "usage: nix run . -- [/path/to/heroes4.exe] [/path/to/campaign_editor.exe]" >&2
            exit 2
          fi
          ${executables "homm4-build"}
          targets=()
          built=()
          if [ -n "''${exe[game]}" ]; then
            targets+=(Heroes4)
            built+=("build/src/game/heroes4.exe")
          elif [ -z "''${exe[editor]}" ]; then
            targets+=(Heroes4)
            built+=("build/src/game/heroes4.exe (grey pictures)")
          fi
          if [ -n "''${exe[editor]}" ]; then
            targets+=(CampaignEditor)
            built+=("build/src/campaign_editor/campaign_editor.exe")
          fi
          cmake -S . -B build -G Ninja -DHOMM4_MSVC_DIR="$HOMM4_MSVC_DIR" -DHOMM4_DIRECTX_DIR="$HOMM4_DIRECTX_DIR" \
            -DHOMM4_GAME_EXE="''${exe[game]}" -DHOMM4_EDITOR_EXE="''${exe[editor]}"
          cmake --build build --target "''${targets[@]}"
          wineserver -k >/dev/null 2>&1 || true
          printf 'Built %s\n' "''${built[@]}"
        '';

      # The originals, byte for byte, into build/exact/. The build of each ends with the comparison (docs/exact-build.md), and one that
      # fails does not keep the other from being built.
      exact = command "homm4-exact" ''
          if [ "$#" -eq 0 ] || [ "$#" -gt 2 ] || [ "$1" = --help ]; then
            echo "homm4-exact: needs your heroes4.exe, campaign_editor.exe or both, for their pictures and to compare with them:" >&2
            echo "usage: nix run .#exact -- [/path/to/heroes4.exe] [/path/to/campaign_editor.exe]" >&2
            exit 2
          fi
          ${executables "homm4-exact"}
          cmake -S . -B build/exact -G Ninja -DHOMM4_EXACT=ON -DHOMM4_GAME_EXE="''${exe[game]}" -DHOMM4_EDITOR_EXE="''${exe[editor]}" \
            -DHOMM4_MSVC_DIR="$HOMM4_MSVC_DIR" -DHOMM4_DIRECTX_DIR="$HOMM4_DIRECTX_DIR" -DHOMM4_MSVC_SP3_DIR="${sp3}/msvc" \
            -DHOMM4_MSVC5_DIR="${vc5}/msvc" -DHOMM4_MSVCRT="${msvcrt}" -DHOMM4_FAKETIME_LIB="${pkgs.libfaketime}/lib/libfaketime.so.1"
          code=0
          same=()
          if [ -n "''${exe[game]}" ]; then
            if cmake --build build/exact --target heroes4_compared; then
              same+=(build/exact/src/game/heroes4.exe build/exact/src/game/heroes4-gog.exe)
            else
              code=1
            fi
          fi
          if [ -n "''${exe[editor]}" ]; then
            if cmake --build build/exact --target campaign_editor_compared; then
              same+=(build/exact/src/campaign_editor/campaign_editor.exe)
            else
              code=1
            fi
          fi
          WINEPREFIX="$PWD/build/exact/vc6-wine/prefix" wineserver -k >/dev/null 2>&1 || true
          if [ "''${#same[@]}" -gt 0 ]; then
            sha256sum "''${same[@]}"
          fi
          exit "$code"
        '';
    in {
      packages.${system} = {
        default = build;
        inherit exact;
      };

      apps.${system} = {
        default = { type = "app"; program = "${build}/bin/homm4-build"; };
        exact = { type = "app"; program = "${exact}/bin/homm4-exact"; };
      };

      devShells.${system}.default = pkgs.mkShell {
        name = "homm4-source";
        packages = tools;
        shellHook = environment;
      };
    };
}
