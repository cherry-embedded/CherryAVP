/* SPDX-License-Identifier: Apache-2.0 */
#ifndef AVP_SPEEX_OS_SUPPORT_CUSTOM_H
#define AVP_SPEEX_OS_SUPPORT_CUSTOM_H

#include "avp_config.h"
#include "avp_alloc.h"

#define OVERRIDE_SPEEX_ALLOC
#define OVERRIDE_SPEEX_REALLOC
#define OVERRIDE_SPEEX_FREE

#define speex_alloc(size) avp_calloc(1, (size))
#define speex_realloc avp_realloc
#define speex_free avp_free

#endif
