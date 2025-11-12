#ifndef EXT_MODBUS_PROTOCOL_HANDLER_H
#define EXT_MODBUS_PROTOCOL_HANDLER_H

#include "driver/ext_driver.hpp"
#include "ext_modbus_protocol.hpp"

namespace modbushandler {
  // inline std::unique_ptr<iodriver::ProtoData> getDiscoverPacket(int slaveAddr){
  //   return (getPingPacket(slaveAddr));
  // }

/////////////////////////////////////////////////
//////////////////////Ping Handlers//////////////
/////////////////////////////////////////////////
  inline std::unique_ptr<iodriver::ProtoData> getPingPacket(int slaveAddr){
    auto reqData = std::make_unique<ModbusData>(); // Use std::make_unique
    reqData->slaveAddress = slaveAddr;
    reqData->functionCode = static_cast<uint8_t>(ModbusFunctionCode::ReadHoldingRegisters);
    reqData->startAddress = 0x0000; // Register address 0
    reqData->numOfRegs = 1; // Reading 1 coil for a simple ping

    return reqData;
  }


/////////////////////////////////////////////////
//////////////Read Register Handlers/////////////
/////////////////////////////////////////////////
  // A common function to get read register packets
  inline std::unique_ptr<iodriver::ProtoData> getReadPacket(int slaveAddr, ModbusFunctionCode functionCode , uint16_t startAddress, uint16_t numOfPoints){
    auto reqData = std::make_unique<ModbusData>(); // Use std::make_unique
    reqData->slaveAddress = slaveAddr;
    reqData->functionCode = static_cast<uint8_t>(functionCode);
    reqData->startAddress = startAddress;
    reqData->numOfRegs = numOfPoints;

    return reqData;
  }

  inline std::unique_ptr<iodriver::ProtoData> getReadCoilPacket(int slaveAddr, uint16_t startAddress, uint16_t numOfPoints){
    return getReadPacket(slaveAddr, ModbusFunctionCode::ReadCoils, startAddress, numOfPoints);
  }

  inline std::unique_ptr<iodriver::ProtoData> getReadHoldingPacket(int slaveAddr, uint16_t startAddress, uint16_t numOfPoints){
    return getReadPacket(slaveAddr, ModbusFunctionCode::ReadHoldingRegisters, startAddress, numOfPoints);
  }

  inline std::unique_ptr<iodriver::ProtoData> getReadInputPacket(int slaveAddr, uint16_t startAddress, uint16_t numOfPoints){
    return getReadPacket(slaveAddr, ModbusFunctionCode::ReadInputRegisters, startAddress, numOfPoints);
  }

  inline std::unique_ptr<iodriver::ProtoData> getReadDiscreteInputPacket(int slaveAddr, uint16_t startAddress, uint16_t numOfPoints){
    return getReadPacket(slaveAddr, ModbusFunctionCode::ReadDiscreteInputs, startAddress, numOfPoints);
  }

/////////////////////////////////////////////////
//////////////Write Register Handlers////////////
/////////////////////////////////////////////////
  // A common function to get write register packets
  inline std::unique_ptr<iodriver::ProtoData> getWriteSinglePacket(int slaveAddr, ModbusFunctionCode functionCode , uint16_t startAddress, uint16_t value){
    auto reqData = std::make_unique<ModbusData>(); // Use std::make_unique
    reqData->slaveAddress = slaveAddr;
    reqData->functionCode = static_cast<uint8_t>(functionCode);
    reqData->startAddress = startAddress; // For single writes, this is the address
    reqData->reqPayload.push_back(static_cast<uint8_t>((value >> 8) & 0xFF)); // High byte of value
    reqData->reqPayload.push_back(static_cast<uint8_t>(value & 0xFF)); // Low byte of value

    return reqData;
  }

  inline std::unique_ptr<iodriver::ProtoData> getWriteSingleCoilPacket(int slaveAddr, uint16_t address, bool value){
    return getWriteSinglePacket(slaveAddr, ModbusFunctionCode::WriteSingleCoil, address, value ? 0xFF00 : 0x0000);
  }

  inline std::unique_ptr<iodriver::ProtoData> getWriteSingleRegisterPacket(int slaveAddr, uint16_t address, uint16_t value){
    return getWriteSinglePacket(slaveAddr, ModbusFunctionCode::WriteSingleRegister, address, value);
  }

  inline std::unique_ptr<iodriver::ProtoData> getWriteMultipleCoilsPacket(int slaveAddr, uint16_t startAddress, uint16_t numOfCoils, const std::vector<uint8_t>& values){
    auto reqData = std::make_unique<ModbusData>(); // Use std::make_unique
    reqData->slaveAddress = slaveAddr;
    reqData->functionCode = static_cast<uint8_t>(ModbusFunctionCode::WriteMultipleCoils);
    reqData->startAddress = startAddress;
    reqData->numOfRegs = numOfCoils;
    reqData->reqPayload.insert(reqData->reqPayload.end(), values.begin(), values.end());

    return reqData;
  }

  inline std::unique_ptr<iodriver::ProtoData> getWriteMultipleRegistersPacket(int slaveAddr, uint16_t startAddress, uint16_t numOfRegisters, const std::vector<uint16_t>& values){
    auto reqData = std::make_unique<ModbusData>(); // Use std::make_unique
    reqData->slaveAddress = slaveAddr;
    reqData->functionCode = static_cast<uint8_t>(ModbusFunctionCode::WriteMultipleRegisters);
    reqData->startAddress = startAddress;
    reqData->numOfRegs = numOfRegisters;
    for (uint16_t value : values) {
        reqData->reqPayload.push_back(static_cast<uint8_t>((value >> 8) & 0xFF)); // High byte
        reqData->reqPayload.push_back(static_cast<uint8_t>(value & 0xFF)); // Low byte
    }
    return reqData;
  }

  // Standard error callback
  inline void errorCb(const ProtoData* reqData, const std::error_code& ec){
    std::cerr << "Request Error: " << ec.message() << "\nRequest Data: " << reqData->toString();
  }

  // standard write callback
  inline void writeCb(const std::error_code& ec, std::size_t bytes_transferred) {
    if (ec) {
      std::cerr << "Write error: " << ec.message() << std::endl;
      // Handle write error, potentially disconnect and report
    } else {
      // Write successful
      // std::cout << "Wrote " << bytes_transferred << " bytes successfully." << std::endl;
    }
  }
}
#endif // EXT_MODBUS_PROTOCOL_HANDLER_H