# Potreby material library

The versioned material profiles in \`material-library.v1.json\` are active native 2D shading parameters. The map slots are deliberately \`null\` until authored, reviewed texture assets are supplied. Do not mark a map as present by creating a placeholder filename.

Pixel-art fighter atlases retain nearest-neighbour sampling and palette-index integrity. PBR map metadata is for the material system and future GPU backends; it does not authorize filtering indexed palette bytes as RGB.

Validate with the \`potreby.material-library\` CTest entry.
