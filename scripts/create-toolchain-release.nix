# The original tools, assembled from the pinned media of config/project.toml
# [toolchain.media] by create-toolchain-release.py:
#
#   $out/<compiler>/{bin,include,lib,mfc}   one tree for each compiler
#   $out/runtime/MSVCRT.DLL                 the C runtime LINK.EXE runs on
#
#   nix build .#toolchains
#
# A file that is on the machine already needs no download:
#   nix-store --add-fixed sha256 vs6sp5.exe
{ pkgs, pins }:
let
  media = builtins.mapAttrs (_: medium: pkgs.fetchurl {
    name = medium.file;
    inherit (medium) url sha256;
  }) pins.media;
in
pkgs.runCommand "homm4-toolchains" {
  nativeBuildInputs = [ pkgs.python3 pkgs.p7zip pkgs.cabextract ];
  # Only the [toolchain] table: another edit of project.toml rebuilds nothing.
  request = builtins.toJSON { inherit pins media; };
  passAsFile = [ "request" ];
} ''
  python3 ${./create-toolchain-release.py} "$requestPath" "$out"
''
