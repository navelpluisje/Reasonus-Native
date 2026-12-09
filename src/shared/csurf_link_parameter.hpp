#pragma once

// The FX parameter the Link button points the encoder at.
//
// Two sources, in order:
//   1. The parameter under the mouse pointer, where the plug-in reports one.
//      REAPER exposes this as the "param_hovered" named config parameter, which
//      today only CLAP plug-ins implementing the hovered-parameter extension
//      answer. Nothing needs to be clicked.
//   2. The last touched parameter, for every other plug-in format. Hosts have no
//      way to ask a VST2/VST3/AU editor which control a pixel belongs to, so one
//      click on the control is what selects it.
//
// Either way the value is written through the FX parameter API, relative to its
// current value, so it works with any plug-in from any vendor and never depends
// on how an editor reacts to mouse events.
class ReaSonusLinkParameter {
public:
    // Moves the parameter by `detents` encoder steps; `fine` takes smaller ones.
    static void Nudge(int detents, bool fine);
};
