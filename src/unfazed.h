#pragma once

#ifndef UF_UNFAZED_H
#define UF_UNFAZED_H

#define UFPLUGIN_URI "http://dataforte.net/plugins/unfazed"

// Control ports in the order of the faust sliders in
// src/unfazed.dsp (dsp2cc binds them by this enum) and of the
// DPF Parameters enum in plugins/Unfazed/DistrhoPluginInfo.h.
typedef enum
{
  SPEED,
  DEPTH,
  REGEN,
  EFFECTS_OUTPUT,
  EFFECTS_INPUT,
} PortIndex;

#endif // UF_UNFAZED_H
