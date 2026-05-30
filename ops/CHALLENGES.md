# Materials Challenge Battery (pilot)
For each: the artist wants the result; the question is whether the TOOL lets them build
it through composable operations with visual feedback, or blocks/forces ugly workarounds.
Mark status: not-started | attempted-blocked | passed. "passed" = tool did it cleanly.
1. [attempted-blocked] Two-layer blended material: two distinct surface looks combined through a
   mask the artist controls. (Tests composition, not parameter-setting.)
2. [attempted-blocked] Procedural pattern from a node network: e.g. tiling bricks/hex via math +
   coordinate nodes, no imported texture. (Tests arbitrary graph authoring.)
3. [attempted-blocked] A Custom/HLSL expression node feeding a real input. (Tests low-level
   expression authoring beyond the fixed parameter set.)
4. [attempted-blocked] Triplanar / world-space projection driven by vertex or world data.
   (Tests advanced inputs the parametric command does not cover.)
5. [not-started] A reusable material function used by two different materials. (Tests
   reuse/composition across assets.)
6. [not-started] Iterative look-dev: starting from a base material, reach a target look
   ("wet asphalt") through a SEQUENCE of small edits, each verified by a render. (Tests
   the see->act->refine loop, not one-shot authoring.)
Convergence = all six status:passed.
