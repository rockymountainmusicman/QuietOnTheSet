# Notes
DSP: Source/dsp/QuietDsp.h (JUCE-free), tested by tests/DspTest.cpp.
The same files (minus createPluginFilter) are in TheWorkshop/Source/effects/quiet: keep them in step.
The noise print is stored in the plugin state as a PRINT child (nyquist + base64 floats on a 2048-point frequency grid),
so sessions, Workshop rigs and user presets all carry it.
