// RadarData.h
#ifndef RADAR_DATA_H
#define RADAR_DATA_H

#include <stdint.h>

struct RadarData
{
   uint8_t  status;              // 0: none, 1: moving, 2: stationary, 3: both
    uint16_t motionDistance;       // cm
    uint8_t  motionEnergy;

    uint16_t stationaryDistance;   // cm
    uint8_t  stationaryEnergy;

    uint16_t detectionDistance;    // cm
};

#endif
