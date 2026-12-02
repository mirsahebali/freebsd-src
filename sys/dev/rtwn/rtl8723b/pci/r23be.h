#ifndef RTL8723BE_H
#define RTL8723BE_H

#include <dev/rtwn/rtl8723b/r23b.h>

/*
 * Global definitions
 */

/*
 * Function declarations.
 */

/* r23be_init.c */
int	r23be_power_on(struct rtwn_softc *);
void	r23be_power_off(struct rtwn_softc *);
int	r23be_classify_intr(struct rtwn_softc *sc, void *, int);

/* r23be_rom.c */
void	r23be_parse_rom(struct rtwn_softc *, uint8_t *);

/* r23be_tx.c */
void	r23be_dump_tx_desc(struct rtwn_softc *, const void *);

#endif // !RTL8723BE_H
