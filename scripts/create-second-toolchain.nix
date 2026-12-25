# The compiler of the second target, pinned in config/project.toml [second_toolchain]: the tree of another compiler of
# create-toolchain-release.nix with these files in place of its own.
#
#   nix build .#second-toolchain -o build/second-target/toolchain
#
# A file that is on the machine already needs no download:
#   nix-store --add-fixed sha256 C2.DLL
{ pkgs, toolchains, pins }:
let
  files = builtins.mapAttrs (name: sha256: pkgs.fetchurl {
    inherit name sha256;
    url = pins.folder + name;
  }) pins.files;
in
pkgs.runCommand "homm4-second-toolchain" { } (''
  cp -r --no-preserve=mode ${toolchains}/${pins.headers} $out
'' + pkgs.lib.concatStrings (pkgs.lib.mapAttrsToList (name: file: ''
  test -f $out/bin/${name}
  cp --no-preserve=mode ${file} $out/bin/${name}
'') files))
