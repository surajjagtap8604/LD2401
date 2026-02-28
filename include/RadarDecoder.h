// RadarDecoder.h

#ifndef RADAR_DECODER_H
#define RADAR_DECODER_H

#include <stdint.h>
#include "RadarData.h"

// Decode normal radar payload (datasheet-defined format)

bool decodeRadarPayload(const uint8_t* payload,
                        uint16_t length,
                        RadarData& out);

#endif
