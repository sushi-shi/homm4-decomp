{
  description = "Heroes IV Complete and its campaign editor for Linux and the browser";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/64c08a7ca051951c8eae34e3e3cb1e202fe36786";

  outputs = { self, nixpkgs }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs { inherit system; };
      llvm = pkgs.llvmPackages_21;

      # tools/standard_cxx.py is Python.
      tools = [ pkgs.cmake pkgs.ninja pkgs.pkg-config pkgs.python3 ];
      # The game's window, input, sound and films.
      libraries = [ pkgs.sdl3 pkgs.ffmpeg-headless ];
      # Same release as tools/mac/build.sh. Only the editor uses it.
      imgui = pkgs.fetchzip {
        url = "https://github.com/ocornut/imgui/archive/refs/tags/v1.93.1.tar.gz";
        hash = "sha256-CuEeHIhNvUYhIEgsRDHHt0e1scO8dcBkoWnP6sL4wdg=";
      };
      # nixpkgs' hardening without the overflow checks that the game was built without (cmake/heroes4.cmake).
      hardening = "bindnow format pic relro stackclashprotection strictoverflow";

      inTree = name: ''
        if [ ! -f CMakePresets.json ] || [ ! -d src/platform ] || [ ! -d src/game ]; then
          echo "${name}: run this in the root of the source tree" >&2
          exit 2
        fi
      '';

      # `nix run .`: the preset `linux` configured, built and tested in build/linux of this checkout. Arguments go to
      # the build step, for example -j4. HOMM4_DATA names an installed game for the tests that play; without it they
      # are skipped.
      build = pkgs.writeShellApplication {
        name = "homm4-build";
        runtimeInputs = tools ++ [ llvm.clang ];
        text = ''
          ${inTree "homm4-build"}
          export CC=${llvm.clang}/bin/clang CXX=${llvm.clang}/bin/clang++
          export NIX_HARDENING_ENABLE="${hardening}"
          export CMAKE_PREFIX_PATH="${pkgs.lib.concatMapStringsSep ":" pkgs.lib.getDev libraries}''${CMAKE_PREFIX_PATH:+:$CMAKE_PREFIX_PATH}"
          export PKG_CONFIG_PATH="${pkgs.lib.concatMapStringsSep ":" (library: "${pkgs.lib.getDev library}/lib/pkgconfig") libraries}''${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
          cmake --preset linux -DHOMM4_BUILD_EDITOR=ON -DHOMM4_IMGUI="${imgui}"
          cmake --build --preset linux "$@"
          ctest --preset linux
          echo "Built build/linux/heroes4 and build/linux/campaign_editor"
        '';
      };

      # The sources of the build.
      source = builtins.path {
        path = ./.;
        name = "homm4-source";
        filter = path: type:
          let relative = pkgs.lib.removePrefix (toString ./. + "/") (toString path); in
          pkgs.lib.any (kept: relative == kept || pkgs.lib.hasPrefix (kept + "/") relative)
            [ "CMakeLists.txt" "CMakePresets.json" "cmake" "include" "src" "tests" "vendor" "web" ];
      };

      # The game alone, built in the store. Its symbols stay, so that the backtrace of a crash names the game's
      # functions.
      heroes4 = llvm.stdenv.mkDerivation {
        pname = "heroes4";
        version = "new-world";
        src = source;
        nativeBuildInputs = tools;
        buildInputs = libraries;
        hardeningDisable = [ "fortify" "stackprotector" ];
        cmakeBuildType = "RelWithDebInfo";
        cmakeFlags = [ "-DHOMM4_DATA=" "-DHOMM4_BUILD_EDITOR=OFF" ];
        ninjaFlags = [ "Heroes4" ];
        dontStrip = true;
        installPhase = ''
          install -Dm755 heroes4 "$out/bin/heroes4"
        '';
      };

      campaignEditor = heroes4.overrideAttrs (_: {
        pname = "homm4-campaign-editor";
        cmakeFlags = [ "-DHOMM4_DATA=" "-DHOMM4_BUILD_EDITOR=ON" "-DHOMM4_IMGUI=${imgui}" ];
        ninjaFlags = [ "CampaignEditor" ];
        installPhase = ''
          install -Dm755 campaign_editor "$out/bin/campaign_editor"
          mkdir -p "$out/share/homm4"
          cp -r licences "$out/share/homm4/"
        '';
      });
      edit = pkgs.writeShellApplication {
        name = "homm4-campaign-editor";
        runtimeInputs = [ pkgs.coreutils ];
        text = ''
          if [[ -d "''${1:-}" ]]; then
            HOMM4_DATA="$(cd "$1" && pwd)"
            export HOMM4_DATA
            shift
          fi
          export HOMM4_INPUT_RECORD=off
          exec ${campaignEditor}/bin/campaign_editor "$@"
        '';
      };

      # `nix run .#play -- /path/to/heroes4`: the game in a window, on the installed game that the first argument,
      # HOMM4_DATA or the last start named.
      play = pkgs.writeShellApplication {
        name = "homm4-play";
        runtimeInputs = [ pkgs.coreutils pkgs.findutils pkgs.gzip ];
        text = ''
          config="''${XDG_CONFIG_HOME:-$HOME/.config}/homm4"
          remembered="$config/installed-game"
          user="''${HOMM4_USER_DATA:-''${XDG_DATA_HOME:-$HOME/.local/share}/homm4}"

          usage() {
            cat <<EOF
          Heroes of Might and Magic IV Complete on Linux.

            nix run .#play [-- /path/to/heroes4]    play; the folder is remembered
            nix run .#play -- --replay SESSION      watch a recorded session again
            nix run .#play -- --replay SESSION --fast

          The installed game is the folder with Data and Maps of the GOG release.
          Saved games, settings and the recorded sessions are in $user.
          EOF
          }

          # A file in the folder below, whatever the case of the names.
          found() {
            [ -n "$(find "$1" -mindepth 2 -maxdepth 2 -ipath "*/data/$2" -print -quit 2>/dev/null)" ]
          }

          # Why the folder is not an installed Heroes IV, or nothing.
          problem() {
            if [ ! -d "$1" ]; then
              echo "$1 is not a folder."
              return
            fi
            local missing=""
            for file in heroes4.h4r text.h4r music.h4r movies.h4r; do
              found "$1" "$file" || missing="$missing $file"
            done
            if [ -n "$missing" ]; then
              echo "$1 has no Data folder with these files of Heroes IV:$missing"
            fi
          }

          data=""
          replay=""
          fast=""
          while [ $# -gt 0 ]; do
            case "$1" in
              -h|--help) usage; exit 0 ;;
              --replay) replay="''${2:-}"; shift 2 || { usage >&2; exit 2; } ;;
              --fast) fast=1; shift ;;
              # A folder, or what looks like a path rather than an argument of the game (name=value).
              *) if [ -z "$data" ] && { [ -d "$1" ] || [[ "$1" == */* && "$1" != *=* ]]; }; then
                   data="$1"; shift
                 else
                   break
                 fi ;;
            esac
          done
          from="the command line"
          if [ -z "$data" ] && [ -n "''${HOMM4_DATA:-}" ]; then data="$HOMM4_DATA"; from="HOMM4_DATA"; fi
          if [ -z "$data" ] && [ -f "$remembered" ]; then data="$(cat "$remembered")"; from="$remembered"; fi
          # HOMM4_DATA may name the Data folder itself.
          case "''${data,,}" in */data|*/data/) data="$(dirname "$data")" ;; esac
          if [ -z "$data" ]; then
            echo "homm4-play: name the folder of the installed game." >&2
            echo >&2
            usage >&2
            exit 2
          fi
          why="$(problem "$data")"
          if [ -n "$why" ]; then
            echo "homm4-play: $why (from $from)" >&2
            echo >&2
            usage >&2
            exit 2
          fi
          data="$(cd "$data" && pwd)"
          mkdir -p "$config"
          printf '%s\n' "$data" > "$remembered"
          export HOMM4_DATA="$data"

          if [ -n "$replay" ]; then
            if [ ! -f "$replay/input.replay.gz" ] || [ ! -d "$replay/start" ]; then
              echo "homm4-play: $replay is not a session folder (input.replay.gz and start/)" >&2
              exit 2
            fi
            scratch="$(mktemp -d "''${TMPDIR:-/tmp}/homm4-replay.XXXXXX")"
            trap 'rm -rf "$scratch"' EXIT
            cp -r "$replay/start/." "$scratch/"
            echo "homm4-play: replaying $replay in $scratch"
            HOMM4_USER_DATA="$scratch" HOMM4_INPUT_REPLAY="$replay/input.replay.gz" \
              HOMM4_REPLAY_PACE="$([ -n "$fast" ] && echo 0 || echo 1)" \
              ${heroes4}/bin/heroes4 "$@"
            exit $?
          fi
          echo "homm4-play: $data; saves, settings and sessions in $user"
          exec ${heroes4}/bin/heroes4 "$@"
        '';
      };

      # --- The browser (docs/porting.md) ----------------------------------------------------------------------
      #
      # Emscripten keeps a cache of the system libraries it builds. A Nix build has no home for it; the app and
      # the shell keep it in the checkout's build folder.
      emscriptenHome = ''
        export HOME="$TMPDIR"
        export EM_CACHE="$TMPDIR/emscripten-cache"
      '';

      # SDL3 for the browser from nixpkgs' source, linked statically.
      sdl3Web = pkgs.stdenvNoCC.mkDerivation {
        pname = "sdl3-web";
        inherit (pkgs.sdl3) version src;
        nativeBuildInputs = [ pkgs.cmake pkgs.emscripten pkgs.ninja ];
        configurePhase = ''
          runHook preConfigure
          ${emscriptenHome}emcmake cmake -S . -B build -G Ninja \
            -DCMAKE_BUILD_TYPE=Release \
            -DCMAKE_INSTALL_PREFIX="$out" \
            -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_INSTALL=ON \
            -DSDL_TEST_LIBRARY=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF
          runHook postConfigure
        '';
        buildPhase = ''
          runHook preBuild
          cmake --build build -j"$NIX_BUILD_CORES"
          runHook postBuild
        '';
        installPhase = ''
          runHook preInstall
          cmake --install build
          runHook postInstall
        '';
      };

      # FFmpeg for the browser, from the source of the Linux build's FFmpeg, with only what the game plays: Bink
      # films with their sound, and MP3. Both MP3 decoders are kept so that the game gets the same one as on Linux,
      # the first of the list.
      ffmpegWeb = pkgs.stdenv.mkDerivation {
        pname = "ffmpeg-web-homm4";
        inherit (pkgs.ffmpeg-headless) version src;
        nativeBuildInputs = [ pkgs.emscripten pkgs.gnumake pkgs.perl pkgs.pkg-config ];
        configurePhase = ''
          runHook preConfigure
          ${emscriptenHome}./configure \
            --prefix="$out" \
            --cc=emcc --cxx=em++ --ar=emar --ranlib=emranlib \
            --nm=${pkgs.emscripten.llvmEnv}/bin/llvm-nm \
            --host-cc="$CC" \
            --target-os=none --arch=wasm32 --enable-cross-compile \
            --disable-everything --disable-programs --disable-doc --disable-debug \
            --disable-network --disable-autodetect --disable-asm \
            --disable-avdevice --disable-avfilter --disable-swscale \
            --disable-pthreads --disable-w32threads --disable-os2threads \
            --disable-iconv --disable-runtime-cpudetect \
            --enable-static --disable-shared \
            --enable-avcodec --enable-avformat --enable-avutil --disable-swresample \
            --enable-demuxer=bink,mp3 \
            --enable-decoder=bink,binkaudio_dct,binkaudio_rdft,mp3float,mp3 \
            --enable-parser=mpegaudio \
            --enable-protocol=file \
            --extra-cflags=-O2
          runHook postConfigure
        '';
        enableParallelBuilding = true;
        dontStrip = true;
      };

      webTools = [ pkgs.cmake pkgs.ninja pkgs.emscripten pkgs.nodejs pkgs.python3 ];
      webEnvironment = ''
        export HOMM4_IMGUI=${imgui}
        export HOMM4_WEB_SDL3=${sdl3Web}
        export HOMM4_WEB_FFMPEG=${ffmpegWeb}
        export HOMM4_CHROMIUM="''${HOMM4_CHROMIUM:-${pkgs.chromium}/bin/chromium}"
        export EM_CACHE="''${EM_CACHE:-$PWD/build/emscripten-cache}"
      '';
      # `nix run .#web`: the preset `web` configured through emcmake, built and tested in build/web of this checkout.
      web = pkgs.writeShellApplication {
        name = "homm4-web";
        runtimeInputs = webTools;
        text = ''
          ${inTree "homm4-web"}
          ${webEnvironment}
          emcmake cmake --preset web -DHOMM4_BUILD_EDITOR=ON -DHOMM4_IMGUI="$HOMM4_IMGUI"
          cmake --build --preset web "$@"
          ctest --preset web
          echo "Built heroes4.html and campaign_editor.html. Run node web/serve.mjs build/web"
        '';
      };
    in {
      packages.${system} = {
        default = build;
        inherit build heroes4 play web;
        campaign-editor = campaignEditor;
        sdl3-web = sdl3Web;
        ffmpeg-web = ffmpegWeb;
      };

      apps.${system} = {
        default = { type = "app"; program = "${build}/bin/homm4-build"; };
        campaign-editor = { type = "app"; program = "${edit}/bin/homm4-campaign-editor"; };
        play = { type = "app"; program = "${play}/bin/homm4-play"; };
        web = { type = "app"; program = "${web}/bin/homm4-web"; };
      };

      devShells.${system} = {
        # `cmake --preset linux` with Clang.
        default = (pkgs.mkShell.override { stdenv = llvm.stdenv; }) {
          name = "homm4";
          nativeBuildInputs = tools ++ [ pkgs.gdb ];
          buildInputs = libraries;
          HOMM4_IMGUI = imgui;
          hardeningDisable = [ "fortify" "stackprotector" ];
        };
        # `emcmake cmake --preset web`, with the browser for the test.
        web = pkgs.mkShell {
          name = "homm4-web";
          packages = webTools ++ [ pkgs.chromium ];
          shellHook = webEnvironment;
        };
      };
    };
}
