#pragma once

// The tactical world and the UI as two layers composed on the GPU
// (docs/viewport-upgrade-plan.md). The video manager asks this module on
// every screen refresh whether the layers are active: game.json
// "viewport_layers", the tactical screen with a loaded world, not the editor
// and not the overhead map. Stage 1: the UI layer is the whole, opaque
// picture -- it must look exactly like the old path.
void InitViewportLayers();

// The layers are used right now (see above).
bool ViewportLayersActive();
