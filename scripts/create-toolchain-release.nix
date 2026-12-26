# The original tools, from the archives that config/project.toml [toolchain.media] pins:
#
#   $out/<compiler>/{bin,include,lib,mfc}   one tree for each compiler
#   $out/directx-8.0/{include,lib}          the DirectX SDK
#   $out/runtime/MSVCRT.DLL                 the C runtime LINK.EXE runs on
#
#   nix build .#toolchains
#
# A compiler with `env` in config/project.toml is a tree of its own: vc5-toolchain, an archive of our release as it is. As long as
# that archive has no checksum in config/project.toml there is no such tree, and HOMM4_MSVC5 has to be set by hand.
#
# The archives of our release are made from the original media, which have to be in the store:
#
#   nix-store --add-fixed sha256 vs6sp5.exe dx8sdk.exe C1.DLL C1XX.DLL C2.DLL
#   nix build .#toolchain-release
{ pkgs, pins, second }:
let
  media = builtins.mapAttrs (_: medium: pkgs.fetchurl {
    name = medium.file;
    inherit (medium) url sha256;
  }) pins.media;
  alone = pkgs.lib.filterAttrs (_: compiler: compiler ? env) pins.compilers;
  archives = map (compiler: compiler.media) (builtins.attrValues alone);
  # What the trees of the others are made from.
  together = pins // {
    compilers = removeAttrs pins.compilers (builtins.attrNames alone);
    media = removeAttrs pins.media archives;
  };
  original = name: sha256: pkgs.requireFile {
    inherit name sha256;
    message = "${name} is a part of the original media: nix-store --add-fixed sha256 ${name}";
  };
  tools = [ pkgs.python3 pkgs.xz ];
in {
  toolchains = pkgs.runCommand "homm4-toolchains" {
    nativeBuildInputs = tools;
    # Only the [toolchain] table: another edit of project.toml rebuilds nothing.
    request = builtins.toJSON { pins = together; media = removeAttrs media archives; };
    passAsFile = [ "request" ];
  } ''
    python3 ${./create-toolchain-release.py} unpack "$requestPath" "$out"
  '';

  vc5-toolchain = if pins.media.vc5-rtm.sha256 == "" then null else pkgs.runCommand "homm4-toolchain-vc5-rtm" {
    src = media.vc5-rtm;
    nativeBuildInputs = [ pkgs.gnutar pkgs.xz ];
  } ''
    mkdir -p "$out"
    tar xf "$src" -C "$out" --strip-components=1
  '';

  toolchain-release = pkgs.runCommand "homm4-toolchain-release" {
    nativeBuildInputs = tools ++ [ pkgs.p7zip pkgs.cabextract ];
    request = builtins.toJSON {
      media = {
        inherit (media) vc6-sp3;
        original-sp5 = original pins.original.vc6-sp5.file pins.original.vc6-sp5.sha256;
        original-directx = original pins.original.directx.file pins.original.directx.sha256;
        original-rtm = builtins.mapAttrs original second.files;
      };
    };
    passAsFile = [ "request" ];
  } ''
    python3 ${./create-toolchain-release.py} release "$requestPath" "$out"
  '';
}
