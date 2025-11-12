#ifndef EXT_MODBUS_PROTOCOL_H
#define EXT_MODBUS_PROTOCOL_H

#include "asio.hpp"
#include "driver/protocol/ext_driver_protocol.hpp"
#include "protocol/ext_modbus_protocol_const.hpp"
#include "protocol/ext_modbus_protocol_enum.hpp"
#include <vector>
#include <optional>
#include <map>

using namespace iodriver;


struct ModbusData : public ProtoData {
  // ----- Request fields -----

  /// @brief The slave address of the Modbus device.
  uint8_t slaveAddress;

  /// @brief The function code of the Modbus operation (e.g., 0x03 for Read Holding Registers).
  uint8_t functionCode;

  // ---- Request-specific fields ----

  /// @brief The starting address of the registers or coils to read from/write to.
  /// This is relevant for requests and may be unused in responses.
  uint16_t startAddress;

  /// @brief The number of registers or coils to read or write.
  /// This is relevant for requests and may be unused in responses.
  uint16_t numOfRegs;

  /// @brief A dynamic container for the main data payload of the frame.
  /// For a write request (e.g., FC 16), this would store the data to be written.
  /// For a read response (e.g., FC 03), this would store the data that was read.
  std::vector<uint8_t> reqPayload;


  // ----- Response fields -----

  /// @brief The number of BYTES or coils to read or write.
  /// This is relevant for requests and may be unused in responses.
  uint16_t respBytesCount;

  /// @brief A dynamic container for the main data payload of the frame.
  /// For a write request (e.g., FC 16), this would store the data to be written.
  /// For a read response (e.g., FC 03), this would store the data that was read.
  std::vector<uint8_t> respPayload;
  

  // Exception response fields ----

  /// @brief A flag to indicate if this is an exception response frame.
  /// The function_code will have its highest bit set (e.g., 0x83).
  bool isExceptionResponse = false;

  /// @brief The exception code returned by the slave device.
  /// This is only valid when is_exception_response is true.
  uint8_t exceptionCode;


  // ---- Checksum/Error Checking ----

  /// @brief The 16-bit Cyclic Redundancy Check (CRC) checksum.
  /// This is used for error detection in Modbus RTU frames.
  uint16_t crcChecksum;


  // ----- Functions & Handlers -----
  bool isCorrectResponse(int slaveAddr, int functionCode) const; // mobdus response only has slave address and function codes
  bool isCorrectDevice(int slaveAddr) const;
  bool isCorrectRegister(int registerType, int registerAddr) const;
  bool isException();


  // ----- value getter -----
  bool getCoilStatus(int coilAddr) const;
  uint16_t getRegisterValue(int registerAddr) const;
  uint16_t getUnsignedInt(int registerAddr) const;
  uint32_t getUnsignedLong(int registerAddr) const;
  int16_t getSignedInt(int registerAddr) const;
  int32_t getSignedLong(int registerAddr) const;
  float getFloat(int registerAddr) const;
  uint64_t getUnsigned64Long(int registerAddr) const;
  int64_t getSigned64Long(int registerAddr) const;
  double getDouble(int registerAddr) const;

  std::string toString() const override;
  bool equals(const ProtoData* other) const override;
};


class ModbusProtocol : public iodriver::IProtocol {
public:
  ModbusProtocol() = default;
  
  void onConnected() override;

  void onDisconnected() override;

  std::unique_ptr<ProtoData> decodeMsg(asio::const_buffer buffer) override;

  std::vector<char> encodeMsg(ProtoData* protoData) override;

  uint16_t calculateCRC16(const std::vector<char>& data);

private:
  void insertBytes(std::vector<char>& buffer, const void* data, size_t size);
};

#endif // EXT_MODBUS_PROTOCOL_H