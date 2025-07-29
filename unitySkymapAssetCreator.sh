#!/bin/bash

for dir in */; do
  # Ensure pathname file exists
  [ -f "${dir}pathname" ] || continue

  path=$(<"${dir}pathname")
  assetPath="${dir}asset"

  # Skip if asset file doesn't exist
  [ -f "$assetPath" ] || continue

  # Create target directory (quote paths!)
  mkdir -p "../out/$(dirname "$path")"

  # Copy asset with original name
  cp "$assetPath" "../out/$path"
done
