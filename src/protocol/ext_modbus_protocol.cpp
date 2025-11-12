#include "ext_modbus_protocol.hpp"
#include "driver/protocol/ext_driver_protocol.hpp"
#include "driver/utils/ext_driver_utils.hpp"
#include <map>
#include <iomanip>
#include <iostream>

using namespace iodriver;


// ModbusData
bool ModbusData::isCorrectDevice(int slaveAddr) const {
  return (slaveAddr == slaveAddress);
}

bool ModbusData::isCorrectRegister(int registerType, int registerAddr) const {
  bool isCorrect = true;
  switch (registerType) {
    case 0x01: isCorrect &= (functionCode == enum2Int(ModbusFunctionCode::ReadCoils)); break;
    case 0x02: isCorrect &= (functionCode == enum2Int(ModbusFunctionCode::ReadDiscreteInputs)); break;
    case 0x03: isCorrect &= (functionCode == enum2Int(ModbusFunctionCode::ReadHoldingRegisters)); break;
    case 0x04: isCorrect &= (functionCode == enum2Int(ModbusFunctionCode::ReadInputRegisters)); break;
    default: return false; // just return if registerType mismatch
  }

  if(isCorrect){
    // correct register type, check address
    int startAddr = startAddress;
    int endAddr = startAddr + numOfRegs - 1;

    return (registerAddr >= startAddr && registerAddr <= endAddr);
  }

  return false;
}

bool ModbusData::isCorrectResponse(int reqSlaveAddr, int reqFunctionCode) const{
  int startAddr = this->startAddress;
  int endAddr = startAddr + this->numOfRegs - 1;

  int funcCode = this->functionCode & ~(enum2Int(ModbusFunctionCode::ExceptionOffset)); // remove the error bit for response matching
  return ((this->slaveAddress == reqSlaveAddr) && (funcCode && reqFunctionCode));
}

bool ModbusData::isException(){
  return isExceptionResponse;
}


// ----- value getter -----
bool ModbusData::getCoilStatus(int coilAddr) const{
  if (functionCode == static_cast<uint8_t>(ModbusFunctionCode::ReadCoils) ||
      functionCode == static_cast<uint8_t>(ModbusFunctionCode::ReadDiscreteInputs)) {
    // Calculate the byte offset and bit offset
    uint16_t relativeAddress = coilAddr - startAddress;
    uint16_t byteOffset = relativeAddress / 8;
    uint8_t bitOffset = relativeAddress % 8;

    if (byteOffset < respPayload.size()) {
      return (respPayload[byteOffset] >> bitOffset) & 0x01;
    }
  }
  return false; // Or throw an exception, or return std::optional<bool>

}

uint16_t ModbusData::getRegisterValue(int registerAddr) const{
  if (functionCode == static_cast<uint8_t>(ModbusFunctionCode::ReadHoldingRegisters) ||
      functionCode == static_cast<uint8_t>(ModbusFunctionCode::ReadInputRegisters)) {
    // Calculate the byte offset
    uint16_t relativeAddress = registerAddr - startAddress;
    uint16_t byteOffset = relativeAddress * 2; // Each register is 2 bytes

    if (byteOffset + 1 < respPayload.size()) {
      // Modbus registers are Big-Endian
      return (respPayload[byteOffset] << 8) | respPayload[byteOffset + 1];
    }
  }
  return 0; // Or throw an exception, or return std::optional<uint16_t>
}

uint16_t ModbusData::getUnsignedInt(int registerAddr) const{
  if (functionCode == static_cast<uint8_t>(ModbusFunctionCode::ReadHoldingRegisters)||
      functionCode == static_cast<uint8_t>(ModbusFunctionCode::ReadInputRegisters)) {
    return getRegisterValue(registerAddr);
  }
  return 0;
}

uint32_t ModbusData::getUnsignedLong(int registerAddr) const{
  if (functionCode == static_cast<uint8_t>(ModbusFunctionCode::ReadHoldingRegisters) ||
      functionCode == static_cast<uint8_t>(ModbusFunctionCode::ReadInputRegisters)) {
    uint16_t relativeAddress = registerAddr - startAddress;
    uint16_t byteOffset = relativeAddress * 2; // Each register is 2 bytes

    if (byteOffset + 3 < respPayload.size()) { // Need 4 bytes for unsigned long
      // Modbus registers are Big-Endian
      uint32_t val = (respPayload[byteOffset] << 24) |
                      (respPayload[byteOffset + 1] << 16) |
                      (respPayload[byteOffset + 2] << 8) |
                      respPayload[byteOffset + 3];
      return val;
    }
  }
  return 0;
}

int16_t ModbusData::getSignedInt(int registerAddr) const{
  if (functionCode == static_cast<uint8_t>(ModbusFunctionCode::ReadHoldingRegisters) ||
      functionCode == static_cast<uint8_t>(ModbusFunctionCode::ReadInputRegisters)) {
    return static_cast<int16_t>(getRegisterValue(registerAddr));
  }
  return 0;
  
}

int32_t ModbusData::getSignedLong(int registerAddr) const{
  if (functionCode == static_cast<uint8_t>(ModbusFunctionCode::ReadHoldingRegisters) ||
      functionCode == static_cast<uint8_t>(ModbusFunctionCode::ReadInputRegisters)) {
    uint16_t relativeAddress = registerAddr - startAddress;
    uint16_t byteOffset = relativeAddress * 2; // Each register is 2 bytes

    if (byteOffset + 3 < respPayload.size()) { // Need 4 bytes for signed long
      // Modbus registers are Big-Endian
      int32_t val = (respPayload[byteOffset] << 24) |
                    (respPayload[byteOffset + 1] << 16) |
                    (respPayload[byteOffset + 2] << 8) |
                    respPayload[byteOffset + 3];
      return val;
    }
  }
  return 0;
  
}

float ModbusData::getFloat(int registerAddr) const{
  if (functionCode == static_cast<uint8_t>(ModbusFunctionCode::ReadHoldingRegisters) ||
      functionCode == static_cast<uint8_t>(ModbusFunctionCode::ReadInputRegisters)) {
    uint16_t relativeAddress = registerAddr - startAddress;
    uint16_t byteOffset = relativeAddress * 2; // Each register is 2 bytes

    if (byteOffset + 3 < respPayload.size()) { // Need 4 bytes for float
      // Modbus floats are typically 32-bit IEEE 754, often in Big-Endian order
      uint32_t floatBits = (respPayload[byteOffset] << 24) |
                           (respPayload[byteOffset + 1] << 16) |
                           (respPayload[byteOffset + 2] << 8) |
                           respPayload[byteOffset + 3];
      return *reinterpret_cast<float*>(&floatBits);
    }
  }
  return 0.0f;
}

uint64_t ModbusData::getUnsigned64Long(int registerAddr) const{
  if (functionCode == static_cast<uint8_t>(ModbusFunctionCode::ReadHoldingRegisters) ||
      functionCode == static_cast<uint8_t>(ModbusFunctionCode::ReadInputRegisters)) {
    uint16_t relativeAddress = registerAddr - startAddress;
    uint16_t byteOffset = relativeAddress * 2; // Each register is 2 bytes

    if (byteOffset + 7 < respPayload.size()) { // Need 8 bytes for unsigned long long
      // Modbus registers are Big-Endian
      uint64_t val = (static_cast<uint64_t>(respPayload[byteOffset]) << 56) |
                      (static_cast<uint64_t>(respPayload[byteOffset + 1]) << 48) |
                      (static_cast<uint64_t>(respPayload[byteOffset + 2]) << 40) |
                      (static_cast<uint64_t>(respPayload[byteOffset + 3]) << 32) |
                      (static_cast<uint64_t>(respPayload[byteOffset + 4]) << 24) |
                      (static_cast<uint64_t>(respPayload[byteOffset + 5]) << 16) |
                      (static_cast<uint64_t>(respPayload[byteOffset + 6]) << 8) |
                      static_cast<uint64_t>(respPayload[byteOffset + 7]);
      return val;
    }
  }
  return 0;
}

int64_t ModbusData::getSigned64Long(int registerAddr) const{
  if (functionCode == static_cast<uint8_t>(ModbusFunctionCode::ReadHoldingRegisters) ||
      functionCode == static_cast<uint8_t>(ModbusFunctionCode::ReadInputRegisters)) {
    uint16_t relativeAddress = registerAddr - startAddress;
    uint16_t byteOffset = relativeAddress * 2; // Each register is 2 bytes

    if (byteOffset + 7 < respPayload.size()) { // Need 8 bytes for signed long long
      // Modbus registers are Big-Endian
      int64_t val = (static_cast<int64_t>(respPayload[byteOffset]) << 56) |
                    (static_cast<int64_t>(respPayload[byteOffset + 1]) << 48) |
                    (static_cast<int64_t>(respPayload[byteOffset + 2]) << 40) |
                    (static_cast<int64_t>(respPayload[byteOffset + 3]) << 32) |
                    (static_cast<int64_t>(respPayload[byteOffset + 4]) << 24) |
                    (static_cast<int64_t>(respPayload[byteOffset + 5]) << 16) |
                    (static_cast<int64_t>(respPayload[byteOffset + 6]) << 8) |
                    static_cast<int64_t>(respPayload[byteOffset + 7]);
      return val;
    }
  }
  return 0;
}

double ModbusData::getDouble(int registerAddr) const{
  if (functionCode == static_cast<uint8_t>(ModbusFunctionCode::ReadHoldingRegisters) ||
      functionCode == static_cast<uint8_t>(ModbusFunctionCode::ReadInputRegisters)) {
    uint16_t relativeAddress = registerAddr - startAddress;
    uint16_t byteOffset = relativeAddress * 2; // Each register is 2 bytes

    if (byteOffset + 7 < respPayload.size()) { // Need 8 bytes for double
      // Modbus doubles are typically 64-bit IEEE 754, often in Big-Endian order
      uint64_t doubleBits = (static_cast<uint64_t>(respPayload[byteOffset]) << 56) |
                            (static_cast<uint64_t>(respPayload[byteOffset + 1]) << 48) |
                            (static_cast<uint64_t>(respPayload[byteOffset + 2]) << 40) |
                            (static_cast<uint64_t>(respPayload[byteOffset + 3]) << 32) |
                            (static_cast<uint64_t>(respPayload[byteOffset + 4]) << 24) |
                            (static_cast<uint64_t>(respPayload[byteOffset + 5]) << 16) |
                            (static_cast<uint64_t>(respPayload[byteOffset + 6]) << 8) |
                            static_cast<uint64_t>(respPayload[byteOffset + 7]);
      return *reinterpret_cast<double*>(&doubleBits);
    }
  }
  return 0.0;
  
}

std::string ModbusData::toString() const{
  std::ostringstream oss;
  
  oss << "ModbusData {"
      << " slaveAddress: 0x" << std::hex << std::setw(2) << std::setfill('0') << (int)slaveAddress
      << ", functionCode: 0x" << std::hex << std::setw(2) << std::setfill('0') << (int)functionCode;

  if (functionCode <= 0x18 || (functionCode >= 0x81 && functionCode <= 0x98)) { // Standard function codes or exception responses
      oss << ", startAddress: " << std::dec << startAddress
          << ", numOfRegister: " << std::dec << numOfRegs;
  }

  if (!reqPayload.empty()) {
      oss << ", reqPayload: [";
      for (size_t i = 0; i < reqPayload.size(); ++i) {
          oss << "0x" << std::hex << std::setw(2) << std::setfill('0') << (int)reqPayload[i];
          if (i < reqPayload.size() - 1) {
              oss << ", ";
          }
      }
      oss << "]";
  }

  if (!respPayload.empty()) {
      oss << ", respPayload: [";
      for (size_t i = 0; i < respPayload.size(); ++i) {
          oss << "0x" << std::hex << std::setw(2) << std::setfill('0') << (int)respPayload[i];
          if (i < respPayload.size() - 1) {
              oss << ", ";
          }
      }
      oss << "]";
  }

  if (isExceptionResponse) {
      oss << ", isExceptionResponse: true"
          << ", exceptionCode: 0x" << std::hex << std::setw(2) << std::setfill('0') << (int)exceptionCode;
  }

  oss << ", crcChecksum: 0x" << std::hex << std::setw(4) << std::setfill('0') << crcChecksum
      << " }";


  return oss.str();
}

bool ModbusData::equals(const ProtoData* other) const{
  const ModbusData* modbusData = dynamic_cast<const ModbusData*>(other);
  if (!modbusData) {
    return false;
  }
  return (
    modbusData->slaveAddress == slaveAddress &&
    modbusData->functionCode == functionCode &&
    modbusData->startAddress == startAddress &&
    modbusData->numOfRegs == numOfRegs &&
    modbusData->reqPayload == reqPayload
  );

}




// ModbusProtocol
void ModbusProtocol::onConnected(){}

void ModbusProtocol::onDisconnected(){}

std::unique_ptr<ProtoData> ModbusProtocol::decodeMsg(asio::const_buffer buffer){
  // TODO: added data length validation here
  if (buffer.size() < 4) { // Minimum size for Modbus RTU: SlaveID (1) + FunctionCode (1) + Data (>=0) + CRC (2)
    throw std::runtime_error("Modbus RTU frame too short.");
  }

  const unsigned char* data = asio::buffer_cast<const unsigned char*>(buffer);

  // Validate CRC16
  if (buffer.size() < 2) { // Need at least 2 bytes for CRC
    throw std::runtime_error("Modbus RTU frame too short for CRC.");
  }

  // modbus crc bytes in reverse order
  // XX | XX | low byte | high byte
  uint16_t receivedCrc = (data[buffer.size() - 1] << 8) | data[buffer.size() - 2];
  
  // Calculate CRC on the received data excluding the CRC bytes themselves
  std::vector<char> data_without_crc(data, data + buffer.size() - 2);
  uint16_t calculatedCrc = calculateCRC16(data_without_crc);

  std::cout << "Received CRC: 0x" << std::hex << std::setw(4) << std::setfill('0') << receivedCrc << std::endl;
  std::cout << "Calculated CRC: 0x" << std::hex << std::setw(4) << std::setfill('0') << calculatedCrc << std::endl;


  if (receivedCrc != calculatedCrc) {
    throw std::runtime_error("Modbus RTU CRC check failed.");
  }

  // it's a valid packet upon reaching this line
  std::unique_ptr<ModbusData> decoded = std::make_unique<ModbusData>();
  size_t offset = 0;

  // Slave Address (1 byte)
  decoded->slaveAddress = data[offset++];

  // Function Code (1 byte)
  decoded->functionCode = data[offset++];

  // Check for exception response
  if (decoded->functionCode & static_cast<uint8_t>(ModbusFunctionCode::ExceptionOffset)) {
    decoded->isExceptionResponse = true;
    decoded->exceptionCode = data[offset++];
  } else {
    // Handle different function codes for requests/responses
    switch (static_cast<ModbusFunctionCode>(decoded->functionCode)) {
      case ModbusFunctionCode::ReadCoils:
      case ModbusFunctionCode::ReadDiscreteInputs:
      case ModbusFunctionCode::ReadHoldingRegisters:
      case ModbusFunctionCode::ReadInputRegisters: {
        // For read responses, the next byte is the byte count, followed by data
        uint8_t byteCount = data[offset++];
        decoded->respPayload.assign(data + offset, data + offset + byteCount);
        offset += byteCount;
        break;
      }
      case ModbusFunctionCode::WriteSingleCoil:
      case ModbusFunctionCode::WriteSingleRegister:
      case ModbusFunctionCode::WriteMultipleCoils:
      case ModbusFunctionCode::WriteMultipleRegisters:
      // case ModbusFunctionCode::ReadWriteMultipleRegisters: 
      {
        // For these function codes, the structure might vary.
        // Assuming for now that startAddress and numOfRegister are present
        // in both request and response for simplicity, or payload for response.
        // This part needs to be refined based on actual Modbus ADU structure for each FC.

        // For responses to write commands, often echoes address and quantity
        // For requests, it contains address and quantity/value
        if (buffer.size() - offset >= 4) { // Check if enough bytes for address and quantity
          decoded->startAddress = (data[offset] << 8) | data[offset + 1];
          offset += 2;
          decoded->numOfRegs = (data[offset] << 8) | data[offset + 1];
          offset += 2;
        }
        break;
      }
    }
  }

  // CRC16 (2 bytes)
  if (buffer.size() - offset >= 2) {
    decoded->crcChecksum = (data[offset] << 8) | data[offset + 1];
    offset += 2;
  }
  
  
  return decoded;
}

// convert PJBusData into const_buffer to be prepared for sending
std::vector<char> ModbusProtocol::encodeMsg(ProtoData* protoData){
  ModbusData* modbusdata = dynamic_cast<ModbusData*>(protoData);

  std::vector<char> buffer;

  buffer.reserve(8);

  // insert header
  insertBytes(buffer, &modbusdata->slaveAddress,sizeof(modbusdata->slaveAddress));
  
  insertBytes(buffer, &modbusdata->functionCode,sizeof(modbusdata->functionCode));

  // Add request-specific fields based on function code
  switch (static_cast<ModbusFunctionCode>(modbusdata->functionCode)) {
    case ModbusFunctionCode::ReadCoils:
    case ModbusFunctionCode::ReadDiscreteInputs:
    case ModbusFunctionCode::ReadHoldingRegisters:
    case ModbusFunctionCode::ReadInputRegisters: {
      // For read requests, add startAddress and numOfRegs
      uint16_t startAddr = htons(modbusdata->startAddress); // Convert to network byte order (Big-Endian)
      uint16_t numOfRegs = htons(modbusdata->numOfRegs);   // Convert to network byte order (Big-Endian)
      insertBytes(buffer, &startAddr, sizeof(startAddr));

      std::cout << "EncodeMsg StartAddress: 0x" << std::hex << std::setw(4) << std::setfill('0') << startAddr << std::endl;
      std::cout << "EncodeMsg numOfRegs: 0x" << std::hex << std::setw(4) << std::setfill('0') << numOfRegs << std::endl;
      std::cout << "EncodeMsg numOfRegs: byte 0 " << std::hex << std::setw(4) << std::setfill('0') << (numOfRegs & 0xFF) << std::endl;
      std::cout << "EncodeMsg numOfRegs: byte 1 " << std::hex << std::setw(4) << std::setfill('0') << ((numOfRegs >> 8) & 0xFF) << std::endl;


      insertBytes(buffer, &numOfRegs, sizeof(numOfRegs));
      break;
    }
    case ModbusFunctionCode::WriteSingleCoil:
    case ModbusFunctionCode::WriteSingleRegister: {
      // For single write requests, add startAddress and reqPayload (value)
      uint16_t startAddr = htons(modbusdata->startAddress);
      insertBytes(buffer, &startAddr, sizeof(startAddr));
      // The reqPayload for single writes contains the 2-byte value
      insertBytes(buffer, modbusdata->reqPayload.data(), modbusdata->reqPayload.size());
      break;
    }
    case ModbusFunctionCode::WriteMultipleCoils:
    case ModbusFunctionCode::WriteMultipleRegisters: {
      // For multiple write requests, add startAddress, numOfRegs, byte count, and reqPayload
      uint16_t startAddr = htons(modbusdata->startAddress);
      uint16_t numOfRegs = htons(modbusdata->numOfRegs);
      uint8_t byteCount = modbusdata->reqPayload.size();

      insertBytes(buffer, &startAddr, sizeof(startAddr));
      insertBytes(buffer, &numOfRegs, sizeof(numOfRegs));
      insertBytes(buffer, &byteCount, sizeof(byteCount));
      insertBytes(buffer, modbusdata->reqPayload.data(), modbusdata->reqPayload.size());
      break;
    }
    default:
      // Handle unknown or unsupported function codes
      break;
  }
  


  // crc
  uint16_t crc = calculateCRC16(buffer);

  std::cout << "EncodeMsg CRC: 0x" << std::hex << std::setw(4) << std::setfill('0') << crc << std::endl;

  insertBytes(buffer, &crc,sizeof(crc));

  print_vector_char_in_hex("EncodeMsg buffer: ", buffer);

  return buffer;
}

void ModbusProtocol::insertBytes(std::vector<char>& buffer, const void* data, size_t size) {
  buffer.insert(buffer.end(), static_cast<const char*>(data), static_cast<const char*>(data) + size);
}

uint16_t ModbusProtocol::calculateCRC16(const std::vector<char>& data) {
  uint16_t crc = 0xFFFF;
  for (char byte : data) {
    crc ^= static_cast<uint8_t>(byte);
    for (int i = 0; i < 8; ++i) {
      if (crc & 0x0001) {
        crc >>= 1;
        crc ^= 0xA001;
      } else {
        crc >>= 1;
      }
    }
  }
  return crc;
}
