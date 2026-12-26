{
  description = "Heroes IV matching-decompilation environment";

  # The same pins as homm3-decomp: every tool below is then the same store path.
  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/64c08a7ca051951c8eae34e3e3cb1e202fe36786";
    rust-overlay = {
      url = "github:oxalica/rust-overlay/6cddd512fa2bf7231f098d3a2f92f6e4cff71e0a";
      inputs.nixpkgs.follows = "nixpkgs";
    };
    vostok-delinker-src = {
      url = "github:srp-survarium/vostok-delinker/1393e24b4804cb357fdac147c68013f0aa5a9d95";
      flake = false;
    };
    objdiff-src = {
      url = "github:encounter/objdiff/v3.7.3";
      flake = false;
    };
  };

  outputs = { nixpkgs, rust-overlay, vostok-delinker-src, objdiff-src, ... }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs {
        inherit system;
        overlays = [ rust-overlay.overlays.default ];
      };
      project = builtins.fromTOML (builtins.readFile ./config/project.toml);

      # The original compilers, linker and libraries, one directory for each
      # compiler name of config/units.toml.
      inherit (import ./scripts/create-toolchain-release.nix {
        inherit pkgs;
        pins = project.toolchain;
        second = project.second_toolchain;
      }) toolchains vc5-toolchain toolchain-release;

      # The compiler of the second target. No shell depends on it: only who runs `homm4 second-target` builds it.
      second-toolchain = import ./scripts/create-second-toolchain.nix {
        inherit pkgs toolchains;
        pins = project.second_toolchain;
      };

      rust = pkgs.rust-bin.nightly.latest.default.override {
        extensions = [ "rust-src" "rustfmt" "clippy" ];
      };
      nightly-rustPlatform = pkgs.makeRustPlatform {
        cargo = rust;
        rustc = rust;
      };

      vostok-delinker = nightly-rustPlatform.buildRustPackage {
        pname = "vostok-delinker";
        version = "0.1.0";
        src = vostok-delinker-src;
        patches = [ ./nix/patches/vostok-gruntz-manifests.patch ];
        cargoHash = "sha256-ZwFdbqUyh4b0S+fUYKGMN1fWaxRu1zU2ozKpe7CbcYs=";
      };

      objdiffVersion = "3.7.3";
      objdiffPatches = [
        ./nix/patches/objdiff-bss-inferred-extent.patch
        ./nix/patches/objdiff-score-reloc-addend.patch
      ];
      objdiffGuiLibs = with pkgs; [
        libGL
        libxkbcommon
        wayland
        fontconfig
        freetype
        libx11
        libxcursor
        libxi
        libxrandr
        libxcb
      ];

      objdiff-cli = nightly-rustPlatform.buildRustPackage {
        pname = "objdiff-cli";
        version = objdiffVersion;
        src = objdiff-src;
        patches = objdiffPatches;
        cargoHash = "sha256-Z9vyUj35nrHuUoOYM54RLCn7CzcQ6k3A6FsDYKCVqVM=";
        cargoBuildFlags = [ "-p" "objdiff-cli" ];
        cargoTestFlags = [ "-p" "objdiff-core" "-p" "objdiff-cli" ];
        cargoInstallFlags = [ "-p" "objdiff-cli" ];
        nativeBuildInputs = [ pkgs.protobuf ];
        OBJDIFF_REGENERATE_PROTO = "1";
      };

      # Build the GUI from the same patched core as the score-producing CLI.
      objdiff = nightly-rustPlatform.buildRustPackage {
        pname = "objdiff";
        version = objdiffVersion;
        src = objdiff-src;
        patches = objdiffPatches;
        cargoHash = "sha256-Z9vyUj35nrHuUoOYM54RLCn7CzcQ6k3A6FsDYKCVqVM=";
        cargoBuildFlags = [ "-p" "objdiff-gui" ];
        cargoTestFlags = [ "-p" "objdiff-gui" ];
        cargoInstallFlags = [ "-p" "objdiff-gui" ];
        nativeBuildInputs = [ pkgs.pkg-config pkgs.protobuf pkgs.makeWrapper ];
        buildInputs = objdiffGuiLibs;
        postInstall = ''
          wrapProgram $out/bin/objdiff \
            --prefix LD_LIBRARY_PATH : "${pkgs.lib.makeLibraryPath objdiffGuiLibs}"
        '';
      };

      # The readers of tools/ with their tests and documentation: `nix flake check` builds them. They need nothing of the game.
      homm4-rust-tools = nightly-rustPlatform.buildRustPackage {
        pname = "homm4-rust-tools";
        version = "0.1.0";
        src = ./tools;
        cargoLock.lockFile = ./tools/Cargo.lock;
        cargoBuildFlags = [ "--workspace" "--all-targets" ];
        cargoTestFlags = [ "--workspace" "--all-targets" ];
        postCheck = ''
          RUSTDOCFLAGS="-D warnings" cargo doc --workspace --no-deps --offline
        '';
      };

      # The current directory's checkout wins over an inherited HOMM4_DIR.
      homm4-cli = pkgs.writeShellScriptBin "homm4" ''
        HOMM4_DIR="$(${pkgs.runtimeShell} ${./scripts/project-root.sh} --select)" || exit 1
        export HOMM4_DIR
        export PYTHONDONTWRITEBYTECODE=1
        export PYTHONPATH="$HOMM4_DIR/scripts"
        exec python3 -m homm4 "$@"
      '';

      # `objdiff` alone opens the current checkout's build/objdiff.
      objdiff-here = pkgs.writeShellScriptBin "objdiff" ''
        for arg in "$@"; do
          case "$arg" in -p|--project-dir) exec ${objdiff}/bin/objdiff "$@" ;; esac
        done
        root="$(${pkgs.runtimeShell} ${./scripts/project-root.sh} --select)" || exit 1
        exec ${objdiff}/bin/objdiff -p "$root/build/objdiff" "$@"
      '';

      commonTools = [
        homm4-cli
        objdiff-here
        objdiff-cli
        vostok-delinker
      ] ++ (with pkgs; [
        (python3.withPackages (ps: [ ps.libclang ps.capstone ]))
        cmake           # homm4 clean --verify builds the source branch
        ninja
        llvm
        llvmPackages.clang-unwrapped
        clang-tools
        ripgrep
        ruff
        file
        xxd
        jq
        binutils
      ]);

      commonShellHook = ''
        HOMM4_DIR="$(${pkgs.runtimeShell} ${./scripts/project-root.sh} "$PWD")" || exit 1
        export HOMM4_DIR
        . ${./scripts/project-env.sh}
        export HOMM4_TOOLCHAINS="${toolchains}"
        ${pkgs.lib.optionalString (vc5-toolchain != null) ''export HOMM4_MSVC5="${vc5-toolchain}/msvc"''}
        export HOMM4_CLANG="${pkgs.llvmPackages.clang-unwrapped}/bin/clang"
        export LIBCLANG_PATH="${pkgs.llvmPackages.libclang.lib}/lib"
      '';
    in {
      packages.${system} = {
        inherit toolchains second-toolchain toolchain-release vostok-delinker objdiff objdiff-cli homm4-rust-tools;
        default = toolchains;
      } // pkgs.lib.optionalAttrs (vc5-toolchain != null) { inherit vc5-toolchain; };

      checks.${system}.rust-tools = homm4-rust-tools;

      devShells.${system} = {
        # Reading, disassembly, scores: no Wine.
        default = pkgs.mkShell {
          name = "homm4-decomp";
          packages = commonTools;
          shellHook = commonShellHook;
        };

        # Everything, with Wine for the compiler and the linker.
        build = pkgs.mkShell {
          name = "homm4-build";
          packages = commonTools ++ [ pkgs.wineWow64Packages.staging ];
          shellHook = commonShellHook + ''
            export WINEPREFIX="$HOMM4_DIR/build/wineprefix"
            export HOMM4_FAKETIME_LIB="${pkgs.libfaketime}/lib/libfaketime.so.1"
          '';
        };
      };
    };
}
