#include "RadarParser.h"
#include "RadarData.h"

RadarParser::RadarParser(
    HardwareSerial &serial,
    const ProtocolConfig &protocol,
    uint8_t rxpin,
    uint8_t txpin,
    uint32_t baudRate)
    : m_serial(serial),
      m_protocol(protocol),
      m_rxpin(rxpin),
      m_txpin(txpin),
      m_baudRate(baudRate),
      m_frameCallback(nullptr)
{
  resetFSM();
}

void RadarParser::begin()
{
  m_serial.begin(m_baudRate, SERIAL_8N1, m_rxpin, m_txpin);
  resetFSM();
}
void RadarParser::process()
{
  while (m_serial.available())
  {
    uint8_t byte = static_cast<uint8_t>(m_serial.read());
    switch (m_state)
    {
    case ParseState::WAIT_FOR_HEADER:
      if (byte == m_protocol.header[m_headerIndex])
      {
        m_headerIndex++;
        if (m_headerIndex == m_protocol.headerSize)
        {
          m_state = ParseState::READ_LENGTH;
          m_lengthIndex = 0;
        }
      }
      else
      {
        m_headerIndex = 0;
      }
      break;
    case ParseState::READ_LENGTH:
      m_lengthBuf[m_lengthIndex] = byte;
      m_lengthIndex++;

      if (m_lengthIndex == LENGTH_SIZE)
      {
        m_expectedPayLoadLength =
            m_lengthBuf[0] | (m_lengthBuf[1] << 8);

        if (m_expectedPayLoadLength > m_protocol.maxPayloadSize)
        {
          resetFSM();
          break;
        }
        else
        {
          m_state = ParseState::READ_PAYLOAD;
          m_payloadIndex = 0;
        }
      }

      break;
    case ParseState::READ_PAYLOAD:
      if (m_payloadIndex >= m_protocol.maxPayloadSize || m_payloadIndex >= PAYLOAD_SIZE)
      {
        resetFSM();
        break;
      }
      m_payloadBuf[m_payloadIndex] = byte;
      m_payloadIndex++;

      if (m_payloadIndex == m_expectedPayLoadLength)
      {
        m_state = ParseState::READ_TAIL;
        m_tailIndex = 0;
      }

      break;
    case ParseState::READ_TAIL:
      if (byte == m_protocol.tail[m_tailIndex])
      {
        m_tailIndex++;

        if (m_tailIndex == m_protocol.tailSize)
        {
          RadarData data;
          bool ok = false;

          if (m_protocol.decodePayLoad)
          {
            ok = m_protocol.decodePayLoad(
                m_payloadBuf,
                m_expectedPayLoadLength,
                data);
          }

          if (ok && m_frameCallback)
          {
            m_frameCallback(data);
          }

          resetFSM();
        }
      }
      else
      {
        resetFSM();
      }
      break;
    default:
      resetFSM();
      break;
    }
  }
}
void RadarParser::onFrame(FrameCallback cb)
{
  m_frameCallback = cb;
}

void RadarParser::resetFSM()
{
  m_state = ParseState::WAIT_FOR_HEADER,
  m_headerIndex = 0;
  m_lengthIndex = 0;
  m_payloadIndex = 0;
  m_tailIndex = 0;
  m_expectedPayLoadLength = 0;

  m_stateStartTimeMs = millis();
}
