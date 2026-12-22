# Back to Saturn X sky exceptions

Back to Saturn X Episodes 1 and 2 supply three composed 1024 x 128 skies each. Their painted bright detail could pass the enhanced sky's generic lit-window detector, producing false city towers, smoke and replacement sky layers.

The engine now recognizes these six artworks by a fingerprint of their composed palette indices and dimensions, and keeps the original sky texture instead of generating layers. The early city/weather classification uses the same exception. The sky's name, map slot, WAD filename and installation path do not trigger it. Other WADs retain their existing enhancement behavior, including Doom II's actual city sky.

The fingerprints were checked against BTSX E1 1.1.6 and E2 1.0.1, with both WAD parts loaded for each episode. No BTSX assets are bundled or changed. A different replacement sky that changes the artwork will follow the normal classification until separately supported.

Regression fixtures cycle all six BTSX skies, verify unchanged source pixels and disabled generated layers/city classification, and check all three stock Doom II skies as a control, including its enhanced city. The stock Doom I sky check also passes.
