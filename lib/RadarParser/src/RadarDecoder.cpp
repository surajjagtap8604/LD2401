#include <RadarDecoder.h>
bool decodeRadarPayload(const uint8_t *payload,
                        uint16_t length,
                        RadarData &out)
{
    if (length < 10)
    {
        return false;
    }

    if (payload[0] != 0x02)
    {
        return false;
    }

    if (payload[1] != 0xAA)
        return false;

    uint8_t idx = 2;

    out.status = payload[idx++];

    // Motion distance (little-endian)
    out.motionDistance =
        static_cast<uint16_t>(payload[idx]) |
        (static_cast<uint16_t>(payload[idx + 1]) << 8);
    idx += 2;

    // Motion energy
    out.motionEnergy = payload[idx++];

    // Stationary distance
    out.stationaryDistance =
        static_cast<uint16_t>(payload[idx]) |
        (static_cast<uint16_t>(payload[idx + 1]) << 8);
    idx += 2;

    // Stationary energy
    out.stationaryEnergy = payload[idx++];

    // Detection distance
    out.detectionDistance =
        static_cast<uint16_t>(payload[idx]) |
        (static_cast<uint16_t>(payload[idx + 1]) << 8);

    return true;
}