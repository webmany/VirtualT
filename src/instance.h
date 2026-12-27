/* instance.h */

/*
 * Lets several copies of VirtualT run at the same time.  See instance.cpp.
 */

#ifndef _INSTANCE_H_
#define _INSTANCE_H_

#ifdef __cplusplus
extern "C" {
#endif

#define	INSTANCE_MAX	99

extern int	gInstance;				/* Number of this copy, from 1 */
extern int	gInstanceRequested;		/* -instance option, or 0 for any */
extern char	gBasePath[512];			/* Emulation folder of the first copy */

int		select_instance(void);		/* Returns FALSE if VirtualT must exit */

#ifdef __cplusplus
}
#endif

#endif	/* _INSTANCE_H_ */
