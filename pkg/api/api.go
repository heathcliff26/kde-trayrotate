package api

/*
#cgo pkg-config: KF6Screen
#cgo CXXFLAGS: -std=c++20

#include <stdlib.h>
#include "wrapper.h"
*/
import "C"

import (
	"errors"
	"fmt"
	"log/slog"
	"strconv"
	"unsafe"
)

const (
	PolicyNever        = "never"
	PolicyInTabledMode = "inTabletMode"
	PolicyAlways       = "always"
)

type API struct{}

func NewAPI() *API {
	return &API{}
}

func (api *API) GetStatus() (map[string]string, error) {
	var status C.KDETrayRotateStatus
	if C.kde_trayrotate_get_status(&status) == 0 {
		message := "unknown error"
		if status.error != nil {
			message = C.GoString(status.error)
		}
		C.kde_trayrotate_free_status(&status)
		return nil, fmt.Errorf("failed to get settings from libKF6Screen: %s", message)
	}
	defer C.kde_trayrotate_free_status(&status)

	statusMap := make(map[string]string)
	outputs := unsafe.Slice(status.outputs, int(status.output_count))
	for i, output := range outputs {
		policy := ""
		switch int(output.auto_rotate_policy) {
		case 0:
			policy = PolicyNever
		case 1:
			policy = PolicyInTabledMode
		case 2:
			policy = PolicyAlways
		default:
			slog.Debug("Unknown auto-rotation state",
				slog.Int("output", i),
				slog.Int("state", int(output.auto_rotate_policy)))
			continue
		}

		statusMap[strconv.FormatUint(uint64(output.output_index), 10)] = policy
	}

	return statusMap, nil
}

func (api *API) SetAutoRotatePolicies(outputs map[string]string, policy string) error {
	for output, state := range outputs {
		if state == policy {
			continue
		}

		outputIndex, err := strconv.Atoi(output)
		if err != nil || outputIndex < 1 {
			return fmt.Errorf("invalid output %q", output)
		}

		policyValue, err := policyValue(policy)
		if err != nil {
			return err
		}

		var cError *C.char
		if C.kde_trayrotate_set_auto_rotate_policy(
			C.size_t(outputIndex-1),
			C.int(policyValue),
			&cError,
		) == 0 {
			return fmt.Errorf(
				"failed to set auto-rotation policy for output %s: %w",
				output,
				cErrorMessage(cError),
			)
		}
	}

	return nil
}

func policyValue(policy string) (int, error) {
	switch policy {
	case PolicyNever:
		return 0, nil
	case PolicyInTabledMode:
		return 1, nil
	case PolicyAlways:
		return 2, nil
	default:
		return 0, fmt.Errorf("invalid auto-rotation policy %q", policy)
	}
}

func cErrorMessage(error *C.char) error {
	if error == nil {
		return errors.New("unknown error")
	}

	message := C.GoString(error)
	C.kde_trayrotate_free_error(error)
	return errors.New(message)
}
