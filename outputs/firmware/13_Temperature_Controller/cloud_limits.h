#pragma once

// Include before BlynkSimpleEsp32_SSL.h or any other Blynk header so the
// actual BlynkParam/virtualWrite buffers use these sizes.
#ifdef BlynkConfig_h
#error "Include cloud_limits.h before all Blynk headers."
#endif

#ifndef BLYNK_MAX_SENDBYTES
#define BLYNK_MAX_SENDBYTES 512
#elif BLYNK_MAX_SENDBYTES < 512
#error "BLYNK_MAX_SENDBYTES must be at least 512 for complete status and receipts."
#endif

#ifndef BLYNK_MAX_READBYTES
#define BLYNK_MAX_READBYTES 256
#elif BLYNK_MAX_READBYTES < 256
#error "BLYNK_MAX_READBYTES must be at least 256 for the request envelope."
#endif
