# Potreby — ChatGPT Motion Prompt Pack

## Main video prompt

> Create a cinematic gameplay explainer for Potreby, a tactical fighting game. Use only the supplied current game captures and character/arena reference assets. Explain the exact round flow: select fighter and arena → each side prepares exactly eight ordered Hand/Foot/Guard cells → both plans lock → the deterministic simulation resolves the exchange. Do not invent controls, move classes, fighter abilities or UI states. Keep Potreby separate from its reusable HopeYouRise engine.

## GIF prompt

> Create a seamless idle or short-move GIF for this exact Potreby fighter: [fighter ID]. Match the supplied sprite/pose atlas exactly: same face, body proportions, clothing, colors and weapon/prop (if present). Show only [supported move]. Keep the loop readable and do not add new attacks or UI elements.

## Review prompt

> Compare the Potreby clip with the supplied fighter asset and gameplay state. Flag identity drift, unsupported moves, incorrect eight-cell planning, accidental manual input during resolution, visual clipping, frame jitter or invented mechanics.

## Do not generate

- new unsupported moves
- altered fighter identity/costume
- fake roster or arena claims
- extra plan cells
- misrepresented real-time control
- unimplemented UI

Use the supplied source as the authority. Separate positive visual direction from negative constraints. Do not invent source facts to make the animation look more impressive.
