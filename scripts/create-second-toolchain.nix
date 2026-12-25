# The compiler of the second target, pinned in config/project.toml [second_toolchain]: the tree of another compiler of
# create-toolchain-release.nix with these files in place of its own.
#
#   nix build .#second-toolchain -o build/second-target/toolchain
{ pkgs, toolchains, pins }:
let
  archive = pkgs.fetchurl {
    name = pins.file;
    inherit (pins) url sha256;
  };
in
pkgs.runCommand "homm4-second-toolchain" { nativeBuildInputs = [ pkgs.xz ]; } (''
  cp -r --no-preserve=mode ${toolchains}/${pins.headers} $out
  tar xJf ${archive}
'' + pkgs.lib.concatStrings (pkgs.lib.mapAttrsToList (name: sha256: ''
  test -f $out/bin/${name}
  cp --no-preserve=mode */msvc/bin/${name} $out/bin/${name}
  echo "${sha256}  $out/bin/${name}" | sha256sum -c
'') pins.files))
