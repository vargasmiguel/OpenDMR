# The native add-ons (docs/addons.md): <id>_SRCS besides modules/<id>.c, its name and version, and where it runs: area
# (its own RAM, the receivers go on) or overlay (instead of the vocoder or another receiver)
MODULES := freqcopy spectrum satellites aprsqr acars hotspot tetra sstv

freqcopy_SRCS := app/freq_copy_screen.c
freqcopy_NAME := Frequency copy
spectrum_SRCS := app/spectrum_screen.c services/spectrum.c
spectrum_NAME := Spectrum
spectrum_VERSION := 0.1
satellites_SRCS := app/satellite_screen.c services/satellite.c
satellites_NAME := Satellites
aprsqr_SRCS := app/aprs_station.c app/qr_screen.c services/qr.c
aprsqr_NAME := APRS QR
acars_SRCS := app/acars_screen.c services/acars_store.c services/acars_radio.c services/acars_demod.c
acars_NAME := ACARS
hotspot_SRCS := app/hotspot_screen.c services/hotspot.c
hotspot_NAME := Hotspot
# The code of the hot loops runs from the RAM here; -O2 as in the firmware
tetra_SRCS := services/tetra_receiver.c services/tetra_phy.c services/tetra_mac.c services/tetra_codec.c \
              services/tetra_codebooks.c
tetra_NAME := TETRA
tetra_AREA := overlay
sstv_SRCS := app/sstv_screen.c services/sstv_demod.c services/sstv_modes.c services/sstv_rx.c services/sstv_store.c \
             services/sstv_tx.c services/sstv_txgen.c services/sstv_view.c
sstv_NAME := SSTV
sstv_AREA := fm

$(foreach m,$(MODULES),$(eval $(m)_AREA ?= area) $(eval $(m)_VERSION ?= 1.1) \
  $(eval $(m)_SRCS += modules/icons/$(m).c))

MODULE_SMALL := services/satellite.c services/qr.c services/acars_store.c services/hotspot.c
