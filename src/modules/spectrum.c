// Native add-on "spectrum" (docs/addons.md): the spectrum and the waterfall, the audio opened on a signal
// (app/spectrum_screen.c, services/spectrum.c)

#include "addon.h"
#include "icons.h"
#include "spectrum_screen.h"

void module_main(const void *arg)
{
    (void)arg;
    ui_push_titled(&spectrum_screen, NULL, ICONS_SIGNAL);
}
