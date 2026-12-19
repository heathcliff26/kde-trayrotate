#ifndef KDE_TRAYROTATE_API_WRAPPER_H
#define KDE_TRAYROTATE_API_WRAPPER_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
	size_t output_index;
	int auto_rotate_policy;
} KDETrayRotateAutoRotateState;

typedef struct {
	KDETrayRotateAutoRotateState *outputs;
	size_t output_count;
	char *error;
} KDETrayRotateStatus;

int kde_trayrotate_get_status(KDETrayRotateStatus *status);
int kde_trayrotate_set_auto_rotate_policy(size_t output_index,
										  int policy,
										  char **error);
void kde_trayrotate_free_status(KDETrayRotateStatus *status);
void kde_trayrotate_free_error(char *error);

#ifdef __cplusplus
}
#endif

#endif
