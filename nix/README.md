# NixOS

> [!IMPORTANT]
> We provide a binary cache through [**Cachix**](https://app.cachix.org/cache/materialminecraftlauncher#pull).
> Additional information is available in the official
> [Cachix getting started guide](https://docs.cachix.org/getting-started#using-binaries-with-nix).

<div align="center">

# Running and installing on NixOS

This guide explains how to run and install **MaterialMinecraftLauncher** on NixOS.

</div>

## Running without installation

```fish
nix run github:Shouko-Nishimiya-X/MaterialMinecraftLauncher#materialminecraftlauncher
```

## Installation

Add the flake input to your `flake.nix`:

```nix
{
  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

    materialminecraftlauncher = {
      url = "github:Shouko-Nishimiya-X/MaterialMinecraftLauncher";
      inputs.nixpkgs.follows = "nixpkgs";
    };
  };

  outputs = { self, nixpkgs, materialminecraftlauncher, ... }: {
    # your outputs
  };
}
```

### NixOS configuration

```nix
{ pkgs, system, materialminecraftlauncher, ... }:

{
  environment.systemPackages = [
    materialminecraftlauncher.packages.${system}.materialminecraftlauncher
  ];
}
```

### Home Manager configuration

```nix
{ pkgs, system, materialminecraftlauncher, ... }:

{
  home.packages = [
    materialminecraftlauncher.packages.${system}.materialminecraftlauncher
  ];
}
```

## Updating

To update the flake input:

```fish
nix flake update materialminecraftlauncher
```

Or update all inputs:

```fish
nix flake update
```
