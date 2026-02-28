#ifndef RADAR_PARSER_H
#define RADAR_PARSER_H
#include <Arduino.h>
struct RadarData;

struct ProtocolConfig
{
  const uint8_t *header;
  uint8_t headerSize;

  const uint8_t *tail;
  uint8_t tailSize;

  uint16_t maxPayloadSize;

  bool (*decodePayLoad)(const uint8_t *payload,
                        uint16_t length,
                        RadarData &out);
};
class RadarParser
{
public:
  using FrameCallback = void (*)(const RadarData &data);
  RadarParser(HardwareSerial &serial,
              const ProtocolConfig &protocol,
              uint8_t rxpin,
              uint8_t txpin,
              uint32_t baudRate = 256000);

  void begin();
  void process();
  void onFrame(FrameCallback cb);

private:
  // FSM STATES
  enum class ParseState
  {
    WAIT_FOR_HEADER,
    READ_LENGTH,
    READ_PAYLOAD,
    READ_TAIL
  };

  // HARDWARE BINDING
  HardwareSerial &m_serial;
  const uint8_t m_rxpin;
  const uint8_t m_txpin;
  const uint32_t m_baudRate;

  // Protocol (Policy)

  const ProtocolConfig &m_protocol;

  // FSM control

  ParseState m_state;

  // Header Matching

  uint8_t m_headerIndex;

  // Length parsing

  static constexpr uint8_t LENGTH_SIZE = 2;
  uint8_t m_lengthBuf[LENGTH_SIZE];
  uint8_t m_lengthIndex;
  uint8_t m_expectedPayLoadLength;

  // Payload collection
  static constexpr uint16_t PAYLOAD_SIZE = 256;
  uint8_t m_payloadBuf[PAYLOAD_SIZE];
  uint8_t m_payloadIndex;

  uint8_t m_tailIndex;

  // Timing

  uint32_t m_stateStartTimeMs;
  uint32_t m_timeoutMs;

  // Frame delivery

  FrameCallback m_frameCallback;

  void resetFSM();
};

#endif