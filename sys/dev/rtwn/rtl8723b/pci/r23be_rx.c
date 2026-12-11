#include <sys/cdefs.h>
#include "opt_wlan.h"

#include <sys/param.h>
#include <sys/lock.h>
#include <sys/mutex.h>
#include <sys/mbuf.h>
#include <sys/kernel.h>
#include <sys/socket.h>
#include <sys/systm.h>
#include <sys/malloc.h>
#include <sys/queue.h>
#include <sys/taskqueue.h>
#include <sys/bus.h>
#include <sys/endian.h>
#include <sys/linker.h>

#include <machine/bus.h>
#include <machine/resource.h>
#include <sys/rman.h>

#include <net/if.h>
#include <net/ethernet.h>
#include <net/if_media.h>

#include <net80211/ieee80211_var.h>
#include <net80211/ieee80211_radiotap.h>

#include <dev/rtwn/if_rtwnvar.h>
#include <dev/rtwn/if_rtwn_debug.h>

#include <dev/rtwn/pci/rtwn_pci_var.h>

#include <dev/rtwn/rtl8812a/r12a.h>

#include <dev/rtwn/rtl8188e/pci/r88ee.h>
#include <dev/rtwn/rtl8188e/pci/r88ee_reg.h>
#include <dev/rtwn/rtl8188e/r88e_rx_desc.h>

#include <dev/rtwn/rtl8723b/pci/r23be.h>

#define	R23BE_INT_ENABLE	\
	(R88E_HIMR_PSTIMEOUT | R88E_HIMR_HSISR | R88E_HIMR_C2HCMD | \
	R88E_HIMR_HIGHDOK | R88E_HIMR_MGNTDOK |  R88E_HIMR_BKDOK | \
	R88E_HIMR_BEDOK | R88E_HIMR_VIDOK | R88E_HIMR_VODOK | R88E_HIMR_RDU | \
	R88E_HIMR_ROK)

#define	R23BE_INT_ENABLE_EX	R88E_HIMRE_RXFOVW

void
r23be_start_xfers(struct rtwn_softc *sc)
{
	/* Clear pending interrupts. */
	rtwn_write_4(sc, R88E_HISR, 0xffffffff);
	rtwn_write_4(sc, R88E_HISRE, 0xffffffff);

	/* Enable interrupts. */
	rtwn_write_4(sc, R88E_HIMR, R23BE_INT_ENABLE);
	rtwn_write_4(sc, R88E_HIMRE, R23BE_INT_ENABLE_EX);
}

void
r23be_enable_intr(struct rtwn_pci_softc *pc)
{
	struct rtwn_softc *sc = &pc->pc_sc;

	/* Enable interrupts */
	rtwn_write_4(sc, R88E_HIMR, R23BE_INT_ENABLE);
	rtwn_write_4(sc, R88E_HIMRE, R23BE_INT_ENABLE_EX);
}

void
r23be_init_intr(struct rtwn_softc *sc)
{
	rtwn_write_4(sc, R88E_HIMR, 0);
	rtwn_write_4(sc, R88E_HIMRE, 0);
}

void
r23be_get_rx_stats(struct rtwn_softc *sc, struct ieee80211_rx_stats *rxs,
    const void *desc, const void *physt_ptr)
{
	const struct r88e_rx_phystat *physt = physt_ptr;

	/* First 40bytes layout are similar to 8812A. */
	r12a_get_rx_stats(sc, rxs, desc, physt_ptr);

	/*
	 * Force 2.4ghz types.
	 * this is basically override for r12a's is5ghz guess magic.
	 */
	if (rxs->c_pktflags & IEEE80211_RX_F_CCK)
		rxs->c_phytype = IEEE80211_RX_FP_11B;
	else if (rxs->c_pktflags & IEEE80211_RX_F_OFDM)
		rxs->c_phytype = IEEE80211_RX_FP_11G;
	else if (rxs->c_pktflags & IEEE80211_RX_F_HT)
		rxs->c_phytype = IEEE80211_RX_FP_11NG;

	if (!sc->sc_ht40) {	/* XXX center channel */
		rxs->r_flags |= IEEE80211_R_IEEE | IEEE80211_R_FREQ;
		rxs->r_flags |= IEEE80211_R_BAND;
		rxs->c_ieee = physt->chan;
		rxs->c_freq = ieee80211_ieee2mhz(rxs->c_ieee,
		    IEEE80211_CHAN_2GHZ);
		rxs->c_band = IEEE80211_CHAN_2GHZ;
	}
}

#undef R23BE_INT_ENABLE
#undef R23BE_INT_ENABLE_EX
